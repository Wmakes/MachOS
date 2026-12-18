#include <mlibc/all-sysdeps.hpp>
#include <mlibc/tcb.hpp>
#include <mlibc/thread.hpp>
#include <mlibc/threads.hpp>
#include <mlibc/thread-types.hpp>
#include <string.h>
#include <machos/syscall.hpp>
#include <machos/scheduling.hpp>
#include <errno.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include <sys/mman.h>

namespace {
int native_error(uintptr_t result) {
    if (!machos::failed(result)) return 0;
    switch (0 - result) {
#include <machos/errors.inc>
        default: return EIO;
    }
}
extern "C" [[noreturn]] void machos_pthread_entry(void **start) {
    void *entry = start[0], *argument = start[1];
    auto tcb = mlibc::get_current_tcb();
    while (!__atomic_load_n(&tcb->tid, __ATOMIC_ACQUIRE))
        mlibc::sysdep<FutexWait>(&tcb->tid, 0, nullptr);
    __atomic_fetch_or(&tcb->cancelBits, tcbCancelEnableBit, __ATOMIC_RELAXED);
    tcb->invokeThreadFunc(entry, argument);
    mlibc::thread_exit(tcb->returnValue);
}
}
namespace mlibc {
int Sysdeps<PrepareStack>::operator()(void **stack, void *entry, void *arg, void *, size_t *size, size_t *guard, void **base) {
    if (!*size) *size = 2 * 1024 * 1024;
    if (*size < 16384 || *size > SIZE_MAX - 8192 || *guard > SIZE_MAX - *size - 4095) return EINVAL;
    *guard = (*guard + 4095) & ~size_t(4095);
    void *map = *stack;
    if (map) {
        *guard = 0;
    } else {
        *size = (*size + 4095) & ~size_t(4095);
        if (int e = sysdep<VmMap>(nullptr, *size + *guard, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0, &map)) return e;
        if (int e = sysdep<VmProtect>(static_cast<char *>(map) + *guard, *size, PROT_READ | PROT_WRITE)) {
            sysdep<VmUnmap>(map, *size + *guard);
            return e;
        }
    }
    *base = static_cast<char *>(map) + *guard;
    auto top = (reinterpret_cast<uintptr_t>(*base) + *size) & ~uintptr_t(15);
    auto sp = reinterpret_cast<void **>(top) - 3;
    sp[0] = nullptr;
    sp[1] = entry;
    sp[2] = arg;
    *stack = sp;
    return 0;
}
int Sysdeps<Clone>::operator()(void *tcb, pid_t *tid, void *stack) {
    auto r = machos::call(MC_THREAD_SPAWN, reinterpret_cast<uintptr_t>(machos_pthread_entry),
        reinterpret_cast<uintptr_t>(stack), reinterpret_cast<uintptr_t>(static_cast<void **>(stack) + 1),
        reinterpret_cast<uintptr_t>(tcb), 0);
    if (int e = native_error(r)) return e;
    *tid = r;
    return 0;
}
[[noreturn]] void Sysdeps<ThreadExit>::operator()() {
    auto tcb = get_current_tcb();
    uintptr_t base = 0;
    size_t size = 0;
    if (tcb->ownsStack) {
        base = reinterpret_cast<uintptr_t>(tcb->stackAddr) - tcb->guardSize;
        size = tcb->stackSize + tcb->guardSize;
    }
    if (machos::call(MC_THREAD_EXIT, 1, base, size, reinterpret_cast<uintptr_t>(&tcb->kernelExitWord)) == 1) exit(0);
    __builtin_trap();
}
void Sysdeps<Yield>::operator()() { machos::call(MC_SLEEP, 0); }
}
extern "C" int pthread_getattr_np(pthread_t thread, pthread_attr_t *attr) {
    if (!thread || !attr) return EINVAL;
    auto tcb = reinterpret_cast<Tcb *>(thread);
    void *low = tcb->stackAddr;
    size_t size = tcb->stackSize;
    if (!low || !size) {
        if (tcb != mlibc::get_current_tcb()) return ESRCH;
        uintptr_t bottom = 0, top = 0;
        int e = native_error(machos::call(MC_STACK_BOUNDS, reinterpret_cast<uintptr_t>(&bottom), reinterpret_cast<uintptr_t>(&top)));
        if (e) return e;
        low = reinterpret_cast<void *>(bottom);
        size = top - bottom;
    }
    int e = pthread_attr_init(attr);
    if (!e) e = pthread_attr_setstack(attr, low, size);
    if (!e) e = pthread_attr_setguardsize(attr, tcb->guardSize);
    if (!e) e = pthread_attr_setdetachstate(attr, tcb->isJoinable ? PTHREAD_CREATE_JOINABLE : PTHREAD_CREATE_DETACHED);
    if (!e) e = pthread_attr_setscope(attr, tcb->processScope ? PTHREAD_SCOPE_PROCESS : PTHREAD_SCOPE_SYSTEM);
    return e;
}

namespace mlibc {
int machos_clone_attributes(void *tcb,pid_t *tid,void *stack,const __mlibc_threadattr *attr) {
    uint64_t args[13]={reinterpret_cast<uintptr_t>(machos_pthread_entry),reinterpret_cast<uintptr_t>(stack),
        reinterpret_cast<uintptr_t>(static_cast<void **>(stack)+1),reinterpret_cast<uintptr_t>(tcb)};
    if (attr->__scope) args[4] |= 16;
    if (attr->__inheritsched == PTHREAD_EXPLICIT_SCHED) {
        uint64_t parameters[6];
        if (int e = machos::encode_scheduling(attr->__schedpolicy, &attr->__schedparam, parameters)) return e;
        args[4] |= 1 | 8;
        args[5] = parameters[0];
        args[6] = parameters[1];
        for (size_t i = 0; i < 4; ++i) args[9 + i] = parameters[2 + i];
    }
    if(attr->__sigmaskset){uint64_t mask=0;memcpy(&mask,&attr->__sigmask,8);args[4]|=2;args[7]=(mask<<1)|(mask>>63);}
    if(attr->__cpuset){
        args[4]|=4;
        auto bytes=reinterpret_cast<const unsigned char *>(attr->__cpuset);
        for(size_t i=0;i<attr->__cpusetsize;i++){
            if(i<8)args[8]|=uint64_t(bytes[i])<<(8*i);
            else if(bytes[i])return EINVAL;
        }
    }
    auto result=machos::call(MC_THREAD_SPAWN_ATTR,reinterpret_cast<uintptr_t>(args));
    if(int e=native_error(result))return e;
    *tid=result;return 0;
}
}
