#include <mlibc/all-sysdeps.hpp>
#include <mlibc/tcb.hpp>
#include <mlibc/threads.hpp>
#include <mlibc/lock.hpp>
#include <errno.h>
#include <new>
#include <stdlib.h>

namespace {
using Handler=Tcb::AtforkHandler;
FutexLock registration_lock;
Handler *first=nullptr,*last=nullptr;
}
extern "C" int __machos_atfork(void (*prepare)(),void (*parent)(),void (*child)()){
    auto handler=static_cast<Handler *>(malloc(sizeof(Handler)));
    if(!handler)return ENOMEM;
    handler->prepare=prepare;handler->parent=parent;handler->child=child;handler->next=nullptr;
    registration_lock.lock();
    auto previous=__atomic_load_n(&last,__ATOMIC_RELAXED);
    handler->prev=previous;
    if(previous)previous->next=handler;
    else __atomic_store_n(&first,handler,__ATOMIC_RELAXED);
    __atomic_store_n(&last,handler,__ATOMIC_RELEASE);
    registration_lock.unlock();return 0;
}
extern "C" pid_t __machos_fork(){
    // Nodes are permanent. A published tail snapshots an immutable prefix,
    // so callbacks can run without holding the registration lock.
    auto tail=__atomic_load_n(&last,__ATOMIC_ACQUIRE);
    auto head=tail?__atomic_load_n(&first,__ATOMIC_RELAXED):nullptr;
    for(auto h=tail;h;h=h->prev)if(h->prepare)h->prepare();
    pid_t child=-1;int failure=mlibc::sysdep<Fork>(&child);
    if(!failure && !child){
        auto tcb = mlibc::get_current_tcb();
        __atomic_store_n(&tcb->tid,mlibc::refetch_tid(),__ATOMIC_RELAXED);
        tcb->processScope = false;
        // Registrations in other threads may have held this lock at fork.
        new(&registration_lock) FutexLock{};
    }
    for(auto h=head;h;){
        if(!failure && !child){if(h->child)h->child();}
        else if(h->parent)h->parent();
        if(h==tail)break;
        h=h->next;
    }
    // Failed fork still runs parent callbacks to release prepare locks.
    if(failure){errno=failure;return -1;}
    return child;
}
