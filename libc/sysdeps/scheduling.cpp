#include <mlibc/all-sysdeps.hpp>
#include <mlibc/tcb.hpp>
#include <machos/syscall.hpp>
#include <machos/scheduling.hpp>
#include <errno.h>
#include <sched.h>
#include <pthread.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <sys/times.h>
namespace {
int error(uintptr_t r) {
    if(!machos::failed(r)) return 0;
    switch(0-r) {
#include <machos/errors.inc>
        default:return EIO;
    }
}
int scheduling(int op, pid_t tid, uint64_t *words) {
    return error(machos::call(MC_POSIX_SCHED, op, tid, 0, 0, reinterpret_cast<uintptr_t>(words)));
}
bool supported_policy(int policy) {
    return policy == SCHED_OTHER || policy == SCHED_FIFO || policy == SCHED_RR || policy == SCHED_SPORADIC;
}
int get_parameters(pid_t tid, int *policy, sched_param *params, bool process = false) {
    uint64_t words[6];
    if (int e = scheduling(process ? 8 : 4, tid, words)) return e;
    if (policy) *policy = words[0];
    if (params) machos::decode_scheduling(words, *params);
    return 0;
}
int set_parameters(int op, pid_t tid, int policy, const sched_param *params) {
    uint64_t words[6];
    if (int e = machos::encode_scheduling(policy, params, words)) return e;
    return scheduling(op, tid, words);
}
}
extern "C" int __machos_validate_schedparam(int policy, const sched_param *params) {
    uint64_t words[6];
    return machos::encode_scheduling(policy, params, words);
}
namespace mlibc {
int Sysdeps<GetScheduler>::operator()(pid_t pid, int *policy) {
    return get_parameters(pid, policy, nullptr, true);
}
int Sysdeps<SetScheduler>::operator()(pid_t pid, int policy, const sched_param *p) {
    return set_parameters(7, pid, policy, p);
}
int Sysdeps<GetParam>::operator()(pid_t pid, sched_param *p) {
    if (!p) return EINVAL;
    return get_parameters(pid, nullptr, p, true);
}
int Sysdeps<SetParam>::operator()(pid_t pid, const sched_param *p) {
    if (!p) return EINVAL;
    int policy;
    if (int e = get_parameters(pid, &policy, nullptr, true)) return e;
    return set_parameters(5, pid, policy, p);
}
int Sysdeps<GetSchedparam>::operator()(void *tcb, int *policy, sched_param *p) {
    if (!tcb || !p || !policy) return EINVAL;
    return get_parameters(reinterpret_cast<Tcb *>(tcb)->tid, policy, p);
}
int Sysdeps<SetSchedparam>::operator()(void *tcb, int policy, const sched_param *p) {
    if (!tcb || !p) return EINVAL;
    return set_parameters(6, reinterpret_cast<Tcb *>(tcb)->tid, policy, p);
}
int Sysdeps<GetMaxPriority>::operator()(int policy, int *p) {
    if (!supported_policy(policy)) return EINVAL;
    *p = policy == SCHED_OTHER ? 0 : 99;
    return 0;
}
int Sysdeps<GetMinPriority>::operator()(int policy, int *p) {
    if (!supported_policy(policy)) return EINVAL;
    *p = policy == SCHED_OTHER ? 0 : 1;
    return 0;
}
int Sysdeps<ClockGetres>::operator()(int clock,time_t *sec,long *ns) {time_t value;long nanos;if(int e=sysdep<ClockGet>(clock,&value,&nanos))return e;*sec=0;*ns=10000000;return 0;}
}
extern "C" int sched_rr_get_interval(pid_t pid,struct timespec *interval) {
    if(!interval){errno=EFAULT;return -1;}
    int policy;
    if(int e=mlibc::sysdep<GetScheduler>(pid,&policy)){errno=e;return -1;}
    interval->tv_sec=0;interval->tv_nsec=10000000;return 0;
}

namespace mlibc {
int Sysdeps<ClockSet>::operator()(int clock,time_t sec,long ns){timespec t{sec,ns};return error(machos::call(MC_POSIX_SIGNAL,10,clock,reinterpret_cast<uintptr_t>(&t)));}
}
extern "C" int __machos_clock_nanosleep(clockid_t clock,int flags,const timespec *request,timespec *remaining){return error(machos::call(MC_POSIX_SIGNAL,11,clock,flags,reinterpret_cast<uintptr_t>(request),reinterpret_cast<uintptr_t>(remaining)));}
extern "C" int __machos_getcpuclockid(pid_t pid,clockid_t *clock){
    if(!clock)return EFAULT;if(pid<0)return ESRCH;
    uint64_t value[2];if(int e=error(machos::call(MC_CLOCK,2,reinterpret_cast<uintptr_t>(value),pid)))return e;
    if(pid>(INT32_MAX-5)/2)return EINVAL;
    *clock=pid?-pid*2-4:CLOCK_PROCESS_CPUTIME_ID;return 0;
}

extern "C" int __machos_pthread_getcpuclockid(pthread_t thread,clockid_t *clock){
    if(!thread || !clock)return EINVAL;
    int tid=reinterpret_cast<Tcb *>(thread)->tid;
    if(tid<=0 || tid>(INT32_MAX-5)/2)return ESRCH;
    uint64_t value[2];if(int e=error(machos::call(MC_CLOCK,3,reinterpret_cast<uintptr_t>(value),tid)))return e;
    *clock=-tid*2-5;return 0;
}

namespace mlibc {
int Sysdeps<Times>::operator()(struct tms *times,clock_t *out) {
    uint64_t ticks[4];auto r=machos::call(MC_POSIX_SIGNAL,12,reinterpret_cast<uintptr_t>(ticks));
    if(int e=error(r))return e;
    if(times){times->tms_utime=ticks[0];times->tms_stime=ticks[1];times->tms_cutime=ticks[2];times->tms_cstime=ticks[3];}
    *out=r;return 0;
}
}

extern "C" long __machos_nprocessors(){auto r=machos::call(MC_POSIX_SCHED,3);if(int e=error(r)){errno=e;return -1;}return r;}

extern "C" int __machos_sched_setscheduler(pid_t pid, int policy, const sched_param *params) {
    uint64_t words[6];
    if (int e = machos::encode_scheduling(policy, params, words)) { errno = e; return -1; }
    auto result = machos::call(MC_POSIX_SCHED, 7, pid, 0, 0, reinterpret_cast<uintptr_t>(words));
    if (int e = error(result)) { errno = e; return -1; }
    return static_cast<int>(result);
}

extern "C" int pthread_setschedprio(pthread_t thread, int priority) {
    if (!thread) return ESRCH;
    auto tcb = reinterpret_cast<Tcb *>(thread);
    return error(machos::call(MC_POSIX_SCHED, 9, tcb->tid, 0, static_cast<uint32_t>(priority)));
}
