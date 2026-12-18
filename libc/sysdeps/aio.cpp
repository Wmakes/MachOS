#include <mlibc/all-sysdeps.hpp>
#include <mlibc/thread.hpp>
#include <machos/syscall.hpp>
#include <machos/notification.hpp>
#include <aio.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
namespace {
constexpr int maximum=128;
struct Group {int remaining,refs,error,notified;sigevent event;};
struct Request {
    aiocb *cb;int state,fd,original,op,error,priority;bool append,sequential;ssize_t result;
    void *buffer;size_t length;off_t offset;uint64_t order,device,inode;sigevent event;Group *group;
};
Request requests[maximum]{};
pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t work=PTHREAD_COND_INITIALIZER;
pthread_once_t atfork_once=PTHREAD_ONCE_INIT;
int workers=0,generation=0;uint64_t order=0;
uintptr_t ptr(const void *p){return reinterpret_cast<uintptr_t>(p);}
int error(uintptr_t r){if(!machos::failed(r))return 0;switch(0-r){
#include <machos/errors.inc>
 default:return EIO;}}
struct Callback {sigevent event;};
void *callback(void *arg){auto c=static_cast<Callback *>(arg);auto e=c->event;free(c);e.sigev_notify_function(e.sigev_value);return nullptr;}
void notify(sigevent event){
    if(event.sigev_notify==SIGEV_SIGNAL && event.sigev_signo>0)machos::call(MC_POSIX_SIGNAL,9,event.sigev_signo,ptr(event.sigev_value.sival_ptr),uintptr_t(-4));
    else if(event.sigev_notify==SIGEV_THREAD && event.sigev_notify_function){
        auto c=static_cast<Callback *>(malloc(sizeof(Callback)));if(!c){machos::destroy_notification(&event);return;}c->event=event;
        pthread_t thread;int e=pthread_create(&thread,event.sigev_notify_attributes,callback,c);
        if(e)free(c);else pthread_detach(thread);
    }
    machos::destroy_notification(&event);
}
void complete(Request *r,ssize_t value,int failure){
    auto cb=r->cb;cb->__res=value;cb->__err=failure;
    r->state=0;r->cb=nullptr;
    __atomic_store_n(&cb->__state,2,__ATOMIC_RELEASE);
}
void changed(){__atomic_add_fetch(&generation,1,__ATOMIC_RELEASE);mlibc::sysdep<FutexWake>(&generation,true);}
Request *find(const aiocb *cb){for(auto &r:requests)if(r.state && r.cb==cb)return &r;return nullptr;}
void prepare_fork(){pthread_mutex_lock(&mutex);}
void after_fork(){pthread_mutex_unlock(&mutex);}
void child_fork(){
    for(auto &r:requests)if(r.state){if(r.fd>=0)close(r.fd);r={};}
    workers=0;generation=0;mutex=PTHREAD_MUTEX_INITIALIZER;
    work=PTHREAD_COND_INITIALIZER;
}
void register_atfork(){pthread_atfork(prepare_fork,after_fork,child_fork);}
void *worker(void *){
    // Completion signals are delivered to application threads, not the pool.
    sigset_t mask;sigfillset(&mask);pthread_sigmask(SIG_BLOCK,&mask,nullptr);
    for(;;){
        pthread_mutex_lock(&mutex);
        Request *r=nullptr;
        for(;;){
            for(auto &candidate:requests)if(candidate.state==1){
                bool blocked=false;
                if(candidate.op==2 || candidate.append || candidate.sequential)for(auto &older:requests)if((older.state==1 || older.state==2) && older.order<candidate.order && older.device==candidate.device && older.inode==candidate.inode && (!candidate.sequential || older.op==candidate.op || candidate.op==2 || candidate.append)){blocked=true;break;}
                if(!blocked && (!r || candidate.priority>r->priority || (candidate.priority==r->priority && candidate.order<r->order)))r=&candidate;
            }
            if(r)break;
            pthread_cond_wait(&work,&mutex);
        }
        r->state=2;pthread_mutex_unlock(&mutex);
        ssize_t result=-1;int e=0;
        if(r->error){e=r->error;errno=e;}
        else if(r->op==0){result=pread(r->fd,r->buffer,r->length,r->offset);if(result<0 && errno==ESPIPE)result=read(r->fd,r->buffer,r->length);}
        else if(r->op==1){result=r->append?write(r->fd,r->buffer,r->length):pwrite(r->fd,r->buffer,r->length,r->offset);if(result<0 && errno==ESPIPE)result=write(r->fd,r->buffer,r->length);}
        else result=fsync(r->fd);
        if(result<0)e=errno;
        close(r->fd);
        pthread_mutex_lock(&mutex);
        r->fd=-1;r->result=result;r->error=e;
        sigevent event=r->event,group_event{};r->event.sigev_notify_attributes=nullptr;group_event.sigev_notify=SIGEV_NONE;
        if(auto g=r->group){
            if(e)g->error=EIO;
            if(__atomic_sub_fetch(&g->remaining,1,__ATOMIC_RELEASE)==0){group_event=g->event;g->event.sigev_notify_attributes=nullptr;g->notified=1;}
            if(!--g->refs){machos::destroy_notification(&g->event);free(g);}
            r->group=nullptr;
        }
        complete(r,result,e);
        changed();pthread_cond_broadcast(&work);pthread_mutex_unlock(&mutex);
        notify(event);notify(group_event);
    }
}
int start_workers(){
    if(workers)return 0;
    for(int i=0;i<4;i++){pthread_t t;if(!pthread_create(&t,nullptr,worker,nullptr)){pthread_detach(t);workers++;}}
    return workers?0:EAGAIN;
}
int validate(aiocb *cb,int op){
    if(!cb || (op<2 && (cb->aio_reqprio<0 || cb->aio_reqprio>AIO_PRIO_DELTA_MAX)))return EINVAL;
    if(op<2 && cb->aio_offset<0)return EINVAL;
    if(cb->aio_sigevent.sigev_notify!=SIGEV_NONE && cb->aio_sigevent.sigev_notify!=SIGEV_SIGNAL && cb->aio_sigevent.sigev_notify!=SIGEV_THREAD)return EINVAL;
    if(cb->aio_sigevent.sigev_notify==SIGEV_SIGNAL && (cb->aio_sigevent.sigev_signo<0 || cb->aio_sigevent.sigev_signo>=MC_NSIG))return EINVAL;
    return 0;
}
int add(aiocb *cb,int op,Group *group){
    // The registry holds only outstanding I/O; completed results live in the
    // caller's control block, including when aio_return is never requested.
    if(find(cb))return EINVAL;
    Request *slot=nullptr;
    for(auto &r:requests)if(!r.state){slot=&r;break;}
    if(!slot)return EAGAIN;
    struct sched_param caller{};
    int policy;
    if (int e = mlibc::sysdep<GetSchedparam>(mlibc::get_current_tcb(), &policy, &caller)) return e;
    struct stat identity{};int failure=0;
    if(fstat(cb->aio_fildes,&identity))failure=errno;
    int flags=fcntl(cb->aio_fildes,F_GETFL);
    if(flags<0)failure=errno;
    else if((op==0 && (flags&O_ACCMODE)==O_WRONLY)||(op==1 && (flags&O_ACCMODE)==O_RDONLY))failure=EBADF;
    if(op==3)failure=EINVAL;
    int fd=failure?-1:dup(cb->aio_fildes);
    if (fd < 0 && !failure) {
        int e = errno;
        // AIO's private reference is an implementation resource, rather
        // than a descriptor allocated by the calling application.
        if (e == EMFILE || e == ENFILE || e == ENOMEM) return EAGAIN;
        return e;
    }
    if(fd>=0 && fcntl(fd,F_SETFD,FD_CLOEXEC)<0){int e=errno;close(fd);return e;}
    sigevent notification=cb->aio_sigevent;
    if(int e=machos::clone_notification(&notification)){if(fd>=0)close(fd);return e==ENOMEM?EAGAIN:e;}
    *slot={};slot->cb=cb;slot->state=1;slot->fd=fd;slot->original=cb->aio_fildes;slot->op=op;slot->error=failure;slot->append=op==1 && (flags&O_APPEND);
    slot->buffer=const_cast<void *>(cb->aio_buf);slot->length=cb->aio_nbytes;slot->offset=cb->aio_offset;
    slot->sequential=!S_ISREG(identity.st_mode) && !S_ISBLK(identity.st_mode);
    slot->device=identity.st_dev;slot->inode=identity.st_ino;slot->priority=caller.sched_priority-(op<2?cb->aio_reqprio:0);slot->order=++order;slot->event=notification;slot->group=group;
    __atomic_store_n(&cb->__state,1,__ATOMIC_RELEASE);
    if(group){__atomic_add_fetch(&group->remaining,1,__ATOMIC_RELAXED);group->refs++;}
    return 0;
}
int submit(aiocb *cb,int op){
    if(int e=validate(cb,op))return e;
    pthread_once(&atfork_once,register_atfork);pthread_mutex_lock(&mutex);
    int e=start_workers();if(!e)e=add(cb,op,nullptr);
    pthread_cond_broadcast(&work);pthread_mutex_unlock(&mutex);return e;
}
}
namespace mlibc {
int Sysdeps<Fsync>::operator()(int fd){struct stat st;if(fstat(fd,&st))return errno;if(!S_ISREG(st.st_mode) && !S_ISDIR(st.st_mode) && !S_ISBLK(st.st_mode))return EINVAL;return error(machos::call(MC_SYNC));}
int Sysdeps<Fdatasync>::operator()(int fd){return sysdep<Fsync>(fd);}
int Sysdeps<AioRead>::operator()(aiocb *cb){return submit(cb,0);}
int Sysdeps<AioWrite>::operator()(aiocb *cb){return submit(cb,1);}
int Sysdeps<AioFsync>::operator()(int op,aiocb *cb){if(op!=O_SYNC && op!=O_DSYNC)return EINVAL;if(!cb)return EINVAL;if(fcntl(cb->aio_fildes,F_GETFD)<0)return errno;return submit(cb,2);}
// POSIX permits these completion queries from a signal handler. They must
// not acquire the submission mutex or touch a reusable pool slot.
int Sysdeps<AioError>::operator()(const aiocb *cb,int *out){
    if(!cb)return EINVAL;
    int state=__atomic_load_n(&cb->__state,__ATOMIC_ACQUIRE);
    if(state!=1 && state!=2)return EINVAL;
    *out=state==1?EINPROGRESS:cb->__err;return 0;
}
int Sysdeps<AioReturn>::operator()(aiocb *cb,ssize_t *out){
    if(!cb)return EINVAL;
    int expected=2;
    if(!__atomic_compare_exchange_n(&cb->__state,&expected,3,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return expected==1?EINPROGRESS:EINVAL;
    *out=cb->__res;return cb->__err;
}
int Sysdeps<AioSuspend>::operator()(const aiocb *const list[],int n,const timespec *timeout){
    if(n<0 || (n && !list))return EINVAL;
    int64_t end=-1;
    if(timeout){
        if(timeout->tv_sec<0 || timeout->tv_nsec<0 || timeout->tv_nsec>=1000000000 || timeout->tv_sec>INT64_MAX/1000000000-1)return EINVAL;
        timespec now;clock_gettime(CLOCK_MONOTONIC,&now);end=int64_t(now.tv_sec)*1000000000+now.tv_nsec+int64_t(timeout->tv_sec)*1000000000+timeout->tv_nsec;
        if(end<0)return EINVAL;
    }
    for(;;){
        int seq=__atomic_load_n(&generation,__ATOMIC_ACQUIRE);
        bool present=false;
        for(int i=0;i<n;i++)if(list[i]){
            int state=__atomic_load_n(&list[i]->__state,__ATOMIC_ACQUIRE);
            if(state==2)return 0;
            if(state==1)present=true;
        }
        if(!present)return 0;
        timespec remaining,*wait=nullptr;
        if(end>=0){timespec now;clock_gettime(CLOCK_MONOTONIC,&now);int64_t left=end-int64_t(now.tv_sec)*1000000000-now.tv_nsec;if(left<=0)return EAGAIN;remaining={left/1000000000,left%1000000000};wait=&remaining;}
        int e=sysdep<FutexWait>(&generation,seq,wait);
        if(e==EINTR){
            for(int i=0;i<n;i++)if(list[i] && __atomic_load_n(&list[i]->__state,__ATOMIC_ACQUIRE)==2)return 0;
            return EINTR;
        }
        if(e==ETIMEDOUT)return EAGAIN;
    }
}
int Sysdeps<AioCancel>::operator()(int fd,aiocb *cb,int *out){
    if(fcntl(fd,F_GETFD)<0)return errno;
    sigevent events[maximum*2];int notifications=0;bool pending=false,cancelled=false;
    pthread_mutex_lock(&mutex);
    for(auto &r:requests)if(r.state && r.original==fd && (!cb || r.cb==cb)){
        if(r.state==2)pending=true;
        if(r.state==1){
            close(r.fd);r.fd=-1;r.result=-1;r.error=ECANCELED;cancelled=true;events[notifications++]=r.event;r.event.sigev_notify_attributes=nullptr;
            if(auto g=r.group){g->error=EIO;if(__atomic_sub_fetch(&g->remaining,1,__ATOMIC_RELEASE)==0){events[notifications++]=g->event;g->event.sigev_notify_attributes=nullptr;g->notified=1;}if(!--g->refs){machos::destroy_notification(&g->event);free(g);}r.group=nullptr;}
            complete(&r,-1,ECANCELED);
        }
    }
    changed();pthread_cond_broadcast(&work);pthread_mutex_unlock(&mutex);
    for(int i=0;i<notifications;i++)notify(events[i]);
    *out=pending?AIO_NOTCANCELED:cancelled?AIO_CANCELED:AIO_ALLDONE;return 0;
}
int Sysdeps<AioListio>::operator()(int mode,aiocb *const *list,int n,sigevent *event){
    if(n<0 || n>maximum || (n && !list))return EINVAL;
    for(int i=0;i<n;i++)if(list[i] && list[i]->aio_lio_opcode!=LIO_NOP){
        int op=list[i]->aio_lio_opcode;
        if(int e=validate(list[i],op==LIO_READ?0:op==LIO_WRITE?1:3))return e;
    }
    auto group=static_cast<Group *>(calloc(1,sizeof(Group)));if(!group)return EAGAIN;
    group->refs=1;group->event.sigev_notify=SIGEV_NONE;
    if(mode==LIO_NOWAIT && event){group->event=*event;if(int e=machos::clone_notification(&group->event)){free(group);return e;}}
    pthread_once(&atfork_once,register_atfork);pthread_mutex_lock(&mutex);
    int e=start_workers();
    for(int i=0;i<n && !e;i++)if(list[i] && list[i]->aio_lio_opcode!=LIO_NOP)e=add(list[i],list[i]->aio_lio_opcode==LIO_READ?0:list[i]->aio_lio_opcode==LIO_WRITE?1:3,group);
    pthread_cond_broadcast(&work);pthread_mutex_unlock(&mutex);
    if(mode==LIO_WAIT && !e){
        while(__atomic_load_n(&group->remaining,__ATOMIC_ACQUIRE)){
            int seq=__atomic_load_n(&generation,__ATOMIC_ACQUIRE);
            if(!__atomic_load_n(&group->remaining,__ATOMIC_ACQUIRE))break;
            if(sysdep<FutexWait>(&generation,seq,nullptr)==EINTR){e=EINTR;break;}
        }
    }
    pthread_mutex_lock(&mutex);
    if(!e && mode==LIO_WAIT)e=group->error;
    bool empty=__atomic_load_n(&group->remaining,__ATOMIC_ACQUIRE)==0 && !group->notified;
    if(empty)group->notified=1;
    auto notification=group->event;
    if(empty)group->event.sigev_notify_attributes=nullptr;
    if(!--group->refs){machos::destroy_notification(&group->event);free(group);}
    pthread_mutex_unlock(&mutex);
    if(empty) {if(mode==LIO_NOWAIT && !e)notify(notification);else machos::destroy_notification(&notification);}
    return e;
}
}
