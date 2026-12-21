#include <mlibc/all-sysdeps.hpp>
#include <machos/syscall.hpp>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <ucontext.h>
#include <sys/time.h>

namespace {
uintptr_t ptr(const void *p) { return reinterpret_cast<uintptr_t>(p); }
int native_error(uintptr_t r) {
    if (!machos::failed(r)) return 0;
    switch (0-r) {
#include <machos/errors.inc>
        default: return EIO;
    }
}
uint64_t native_mask(const sigset_t *set) { uint64_t bits=0; memcpy(&bits,set,8);return (bits<<1)|(bits>>63); }
void posix_mask(uint64_t native,sigset_t *set) { memset(set,0,sizeof(*set));uint64_t bits=(native>>1)|(native<<63);memcpy(set,&bits,8); }
struct Frame { uint64_t r15,r14,r13,r12,r11,r10,r9,r8,rbp,rdi,rsi,rdx,rcx,rbx,rax,vector,error,rip,cs,rflags,rsp,ss; };
static_assert(MC_SIGRETURN==41);
extern "C" __attribute__((naked)) void machos_sigreturn() {
    asm("mov $41, %rax\n\tsyscall\n\tud2");
}
extern "C" void machos_signal_dispatch(int sig,const uint64_t *native) {
    auto frame=reinterpret_cast<Frame *>(native[6]);
    siginfo_t info{}; info.si_signo=sig; info.si_pid=native[2]; info.si_uid=native[3];
    info.si_value.sival_ptr=reinterpret_cast<void *>(native[4]); info.si_code=int(native[5]);
    if (sig == SIGCHLD) info.si_status = int(native[4]);
    ucontext_t context{};
    constexpr int indices[]={REG_R15,REG_R14,REG_R13,REG_R12,REG_R11,REG_R10,REG_R9,REG_R8,REG_RBP,REG_RDI,REG_RSI,REG_RDX,REG_RCX,REG_RBX,REG_RAX};
    auto registers=reinterpret_cast<uint64_t *>(frame);
    for(size_t i=0;i<15;i++) context.uc_mcontext.gregs[indices[i]]=registers[i];
    context.uc_mcontext.gregs[REG_RIP]=frame->rip;
    context.uc_mcontext.gregs[REG_RSP]=frame->rsp;
    context.uc_mcontext.gregs[REG_EFL]=frame->rflags;
    uint64_t *saved_mask=reinterpret_cast<uint64_t *>(reinterpret_cast<char *>(frame)+176);
    posix_mask(*saved_mask,&context.uc_sigmask);
    context.uc_mcontext.fpregs=reinterpret_cast<decltype(context.uc_mcontext.fpregs)>(reinterpret_cast<char *>(frame)-512);
    if(native[1]&SA_SIGINFO) reinterpret_cast<void(*)(int,siginfo_t *,void *)>(native[0])(sig,&info,&context);
    else reinterpret_cast<void(*)(int)>(native[0])(sig);
    for(size_t i=0;i<15;i++) registers[i]=context.uc_mcontext.gregs[indices[i]];
    frame->rip=context.uc_mcontext.gregs[REG_RIP]; frame->rsp=context.uc_mcontext.gregs[REG_RSP]; frame->rflags=context.uc_mcontext.gregs[REG_EFL];
    *saved_mask=native_mask(&context.uc_sigmask);
}
}
namespace mlibc {
int Sysdeps<Sigprocmask>::operator()(int how,const sigset_t *set,sigset_t *old) {
    if(set && how!=SIG_BLOCK && how!=SIG_UNBLOCK && how!=SIG_SETMASK) return EINVAL;
    auto r=machos::call(MC_SIGPROCMASK,set?how:SIG_BLOCK,set?native_mask(set):0);
    if(int e=native_error(r)) return e;
    if(old) posix_mask(r,old);
    return 0;
}
int Sysdeps<ThreadSigmask>::operator()(int how,const sigset_t *set,sigset_t *old) { return sysdep<Sigprocmask>(how,set,old); }
int Sysdeps<Sigaction>::operator()(int sig,const struct sigaction *action,struct sigaction *old) {
    uint64_t input[5]{},output[5]{};
    if(action) {
        input[0]=ptr(reinterpret_cast<void *>(action->sa_handler));
        input[1]=native_mask(&action->sa_mask); input[2]=uint32_t(action->sa_flags);
        input[3]=ptr(reinterpret_cast<void *>(machos_sigreturn));
        input[4]=input[0]>1?ptr(reinterpret_cast<void *>(machos_signal_dispatch)):0;
    }
    auto r=machos::call(MC_POSIX_SIGNAL,0,sig,action?ptr(input):0,old?ptr(output):0);
    if(int e=native_error(r)) return e;
    if(old) {
        memset(old,0,sizeof(*old)); old->sa_handler=reinterpret_cast<__sighandler>(output[0]);
        posix_mask(output[1],&old->sa_mask);old->sa_flags=output[2];old->sa_restorer=reinterpret_cast<void(*)()>(output[3]);
    }
    return 0;
}
int Sysdeps<Sigpending>::operator()(sigset_t *set) {
    if(!set) return EFAULT;
    auto r=machos::call(MC_POSIX_SIGNAL,1);
    if(int e=native_error(r)) return e;
    posix_mask(r,set);return 0;
}
int Sysdeps<Sigsuspend>::operator()(const sigset_t *set) {
    if(!set) return EFAULT;
    return native_error(machos::call(MC_POSIX_SIGNAL,3,native_mask(set)));
}
int Sysdeps<Sigtimedwait>::operator()(const sigset_t *set,siginfo_t *info,const timespec *timeout,int *sig) {
    if(!set) return EFAULT;
    uint64_t data[5]{};
    auto r=machos::call(MC_POSIX_SIGNAL,2,native_mask(set),ptr(timeout),ptr(data));
    if(int e=native_error(r)) return e;
    *sig=r;
    if(info) { memset(info,0,sizeof(*info));info->si_signo=data[0];info->si_pid=data[1];info->si_uid=data[2];info->si_value.sival_ptr=reinterpret_cast<void *>(data[3]);info->si_code=int(data[4]); if (data[0] == SIGCHLD) info->si_status = int(data[3]); }
    return 0;
}
extern "C" int __machos_raise(int group, int tid, int sig) {
    return native_error(machos::call(MC_POSIX_SIGNAL, 4, group, tid, sig, 1));
}
int Sysdeps<Tgkill>::operator()(int group,int tid,int sig) { return native_error(machos::call(MC_POSIX_SIGNAL,4,group,tid,sig)); }
int Sysdeps<Sigqueue>::operator()(pid_t pid,int sig,const union sigval value) { return native_error(machos::call(MC_POSIX_SIGNAL,5,pid,sig,ptr(value.sival_ptr))); }
int Sysdeps<Sigaltstack>::operator()(const stack_t *input,stack_t *old) {
    uint64_t data[3]{},previous[3]{};
    if(input) {data[0]=ptr(input->ss_sp);data[1]=input->ss_size;data[2]=input->ss_flags;}
    auto r=machos::call(MC_POSIX_SIGNAL,6,input?ptr(data):0,old?ptr(previous):0);
    if(int e=native_error(r)) return e;
    if(old) {old->ss_sp=reinterpret_cast<void *>(previous[0]);old->ss_size=previous[1];old->ss_flags=previous[2];}
    return 0;
}
}

namespace mlibc {
int Sysdeps<GetItimer>::operator()(int which, struct itimerval *old) { return native_error(machos::call(MC_POSIX_SIGNAL,7,which,0,ptr(old))); }
int Sysdeps<SetItimer>::operator()(int which,const struct itimerval *value,struct itimerval *old) { if(!value)return EFAULT;return native_error(machos::call(MC_POSIX_SIGNAL,7,which,ptr(value),ptr(old))); }
int Sysdeps<Pause>::operator()() { sigset_t mask;int e=sysdep<Sigprocmask>(SIG_BLOCK,nullptr,&mask);if(e)return e;return sysdep<Sigsuspend>(&mask); }
int Sysdeps<SetPgid>::operator()(pid_t pid,pid_t group) { return native_error(machos::call(MC_SETPGID,pid,group)); }
int Sysdeps<GetPgid>::operator()(pid_t pid,pid_t *group) { auto r=machos::call(MC_GETPGID,pid);if(int e=native_error(r))return e;*group=r;return 0; }
int Sysdeps<GetSid>::operator()(pid_t pid,pid_t *sid) { auto r=machos::call(MC_GETSID,pid);if(int e=native_error(r))return e;*sid=r;return 0; }
int Sysdeps<SetSid>::operator()(pid_t *sid) { auto r=machos::call(MC_SETSID);if(int e=native_error(r))return e;*sid=r;return 0; }
int Sysdeps<SetUid>::operator()(uid_t uid) {return native_error(machos::call(MC_SETUID,uid));}
int Sysdeps<SetEuid>::operator()(uid_t uid) {return native_error(machos::call(MC_POSIX_SIGNAL,8,0,uid));}
int Sysdeps<SetGid>::operator()(gid_t gid) {return native_error(machos::call(MC_SETGID,gid));}
int Sysdeps<SetEgid>::operator()(gid_t gid) {return native_error(machos::call(MC_POSIX_SIGNAL,8,1,gid));}
int Sysdeps<Umask>::operator()(mode_t mode,mode_t *old) {auto r=machos::call(MC_UMASK,mode);if(int e=native_error(r))return e;*old=r;return 0;}
}
