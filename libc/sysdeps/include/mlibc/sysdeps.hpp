#pragma once
#include <mlibc/sysdep-signatures.hpp>

namespace mlibc {
struct MachosSysdepTags :
    Exit, LibcPanic, LibcLog, FutexTid, FutexWait, FutexWake,
    AnonAllocate, AnonFree, VmMap, VmUnmap, VmProtect, TcbSet,
    Open, Read, Write, Pread, Pwrite, Seek, Close, Stat, Isatty,
    ClockGet, Sleep, GetPid, GetTid, GetPpid, GetUid, GetEuid, GetGid, GetEgid,
    Fork, Waitpid, Execve, Kill, Access, Chdir, GetCwd, Mkdir, Unlinkat, Rmdir, Rename,
    Dup, Dup2, Fcntl, Pipe, Fchmod, Chmod, GetEntropy
{};
template<typename Tag> using Sysdeps = SysdepOf<MachosSysdepTags, Tag>;
struct SysdepTraits { static constexpr bool usesRtNetlink = false; };
}
