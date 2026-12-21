#pragma once
#include <mlibc/sysdep-signatures.hpp>

namespace mlibc {
struct MachosSysdepTags :
    Exit, LibcPanic, LibcLog, FutexTid, FutexWait, FutexWake,
    Shmget, Shmat, Shmdt, Shmctl, Uname, Times, TimerCreate, TimerSettime, TimerGettime, TimerDelete, TimerGetoverrun,
    PrepareStack, Clone, ThreadExit, Yield,
    MqOpen, MqUnlink, MqGetAttr, MqSetAttr,
    AioRead, AioWrite, AioFsync, AioError, AioReturn, AioSuspend, AioCancel, AioListio, Fsync, Fdatasync,
    Sigprocmask, ThreadSigmask, Sigaction, Sigpending, Sigsuspend, Sigtimedwait, Tgkill, Sigqueue, Sigaltstack,
    GetScheduler, SetScheduler, GetParam, SetParam, GetSchedparam, SetSchedparam, GetMaxPriority, GetMinPriority, ClockGetres, ClockSet,
    GetItimer, SetItimer, Pause, SetPgid, GetPgid, GetSid, SetSid, SetUid, SetEuid, SetGid, SetEgid, Umask,
    AnonAllocate, AnonFree, VmMap, VmUnmap, VmProtect, Mlock, Munlock, Mlockall, Munlockall, TcbSet,
    GetRlimit, SetRlimit, Msync, Ftruncate, Truncate, Open, OpenDir, ReadEntries, Read, Write, Pread, Pwrite, Seek, Close, Stat, Isatty,
    ClockGet, Sleep, GetPid, GetTid, GetPpid, GetUid, GetEuid, GetGid, GetEgid,
    Fork, Waitpid, Execve, Kill, Access, Chdir, GetCwd, Mkdir, Unlinkat, Rmdir, Rename,
    Socketpair, GetSockopt, Shutdown, Poll, Ppoll, Pselect,
    Dup, Dup2, Fcntl, Pipe, Fchmod, Chmod, GetEntropy
{};
template<typename Tag> using Sysdeps = SysdepOf<MachosSysdepTags, Tag>;
struct SysdepTraits { static constexpr bool usesRtNetlink = false; };
}
