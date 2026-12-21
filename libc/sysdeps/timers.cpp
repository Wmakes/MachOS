#include <mlibc/all-sysdeps.hpp>
#include <mlibc/thread-types.hpp>
#include <machos/syscall.hpp>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

namespace {
uintptr_t ptr(const void *p) { return reinterpret_cast<uintptr_t>(p); }
uintptr_t id(timer_t timer) { return reinterpret_cast<uintptr_t>(timer); }
int error(uintptr_t r) {
    if (!machos::failed(r)) return 0;
    switch (0-r) {
#include <machos/errors.inc>
        default: return EIO;
    }
}
struct Callback { void (*function)(sigval); sigval value; };
struct Worker { uintptr_t timer; Callback callback; pthread_attr_t attributes; };
void *callback(void *argument) {
    Callback value=*static_cast<Callback *>(argument);
    free(argument); value.function(value.value); return nullptr;
}
void *worker(void *argument) {
    auto state=static_cast<Worker *>(argument);
    uintptr_t sequence=0;
    for (;;) {
        auto r=machos::call(MC_POSIX_TIMER,5,state->timer,sequence);
        int e=error(r);
        if(e==EINTR) continue;
        if(e) break;
        sequence=r;
        auto call=static_cast<Callback *>(malloc(sizeof(Callback)));
        if(!call) continue;
        *call=state->callback;
        pthread_t thread;
        e=pthread_create(&thread,&state->attributes,callback,call);
        if(e) free(call);
        // attributes specify detached notification threads.
    }
    pthread_attr_destroy(&state->attributes);free(state);return nullptr;
}
}
namespace mlibc {
int Sysdeps<TimerCreate>::operator()(clockid_t clock,sigevent *event,timer_t *out) {
    if(!out) return EFAULT;
    uint64_t native[3]={3,0,0};
    if(event) {
        if(event->sigev_notify!=SIGEV_SIGNAL && event->sigev_notify!=SIGEV_NONE && event->sigev_notify!=SIGEV_THREAD) return EINVAL;
        native[0]=event->sigev_notify;native[1]=event->sigev_signo;native[2]=ptr(event->sigev_value.sival_ptr);
        if(event->sigev_notify==SIGEV_THREAD && !event->sigev_notify_function) return EINVAL;
    }
    Worker *context=nullptr;
    if(event && event->sigev_notify==SIGEV_THREAD) {
        context=static_cast<Worker *>(malloc(sizeof(Worker)));
        if(!context) return ENOMEM;
        context->callback={event->sigev_notify_function,event->sigev_value};
        int e=pthread_attr_init(&context->attributes);
        if(e) {free(context);return e;}
        if(event->sigev_notify_attributes)
            *__mlibc_threadattr::from(&context->attributes)=*__mlibc_threadattr::from(event->sigev_notify_attributes);
        e=pthread_attr_setdetachstate(&context->attributes,PTHREAD_CREATE_DETACHED);
        if(e) {pthread_attr_destroy(&context->attributes);free(context);return e;}
    }
    auto r=machos::call(MC_POSIX_TIMER,0,clock,ptr(native));
    if(int e=error(r)) {if(context){pthread_attr_destroy(&context->attributes);free(context);}return e;}
    if(context) {
        context->timer=r;
        // The helper inherits a blocked signal mask; notifications target the
        // process, while user callbacks use their own detached pthreads.
        sigset_t all,old;sigfillset(&all);pthread_sigmask(SIG_BLOCK,&all,&old);
        pthread_attr_t attr;pthread_attr_init(&attr);pthread_attr_setdetachstate(&attr,PTHREAD_CREATE_DETACHED);
        pthread_t thread;int e=pthread_create(&thread,&attr,worker,context);
        pthread_attr_destroy(&attr);pthread_sigmask(SIG_SETMASK,&old,nullptr);
        if(e) {machos::call(MC_POSIX_TIMER,3,r);pthread_attr_destroy(&context->attributes);free(context);return e;}
    }
    *out=reinterpret_cast<timer_t>(r);return 0;
}
int Sysdeps<TimerSettime>::operator()(timer_t timer,int flags,const itimerspec *value,itimerspec *old) {
    return error(machos::call(MC_POSIX_TIMER,1,id(timer),ptr(value),ptr(old),flags));
}
int Sysdeps<TimerGettime>::operator()(timer_t timer,itimerspec *value) {return error(machos::call(MC_POSIX_TIMER,2,id(timer),ptr(value)));}
int Sysdeps<TimerDelete>::operator()(timer_t timer) {return error(machos::call(MC_POSIX_TIMER,3,id(timer)));}
int Sysdeps<TimerGetoverrun>::operator()(timer_t timer,int *value) {auto r=machos::call(MC_POSIX_TIMER,4,id(timer));if(int e=error(r))return e;*value=r;return 0;}
}
