#include <mlibc/all-sysdeps.hpp>
#include <mlibc/threads.hpp>
#include <machos/syscall.hpp>
#include <errno.h>
#include <dirent.h>
#include <stddef.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/socket.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <unistd.h>

namespace {
using machos::call;
uintptr_t ptr(const void *p) { return reinterpret_cast<uintptr_t>(p); }
// Generated from sdk/src/abi.mach: native error numbers are NOT POSIX errno.
int error(uintptr_t result) {
    if (!machos::failed(result)) return 0;
    switch (0 - result) {
#include <machos/errors.inc>
        default: return EIO;
    }
}
int open_flags(int flags, uintptr_t *native) {
    constexpr int supported = O_ACCMODE | O_CREAT | O_TRUNC | O_APPEND | O_CLOEXEC |
        O_EXCL | O_DIRECTORY | O_NOFOLLOW | O_NONBLOCK | O_NOCTTY | O_LARGEFILE | O_SYNC | O_DSYNC;
    if (flags & ~supported) return EINVAL;
    uintptr_t out;
    switch (flags & O_ACCMODE) {
        case O_RDONLY: out = MC_O_READ; break;
        case O_WRONLY: out = MC_O_WRITE; break;
        case O_RDWR: out = MC_O_READ | MC_O_WRITE; break;
        default: return EINVAL;
    }
    if (flags & O_CREAT) out |= MC_O_CREATE;
    if (flags & O_TRUNC) out |= MC_O_TRUNC;
    if (flags & O_APPEND) out |= MC_O_APPEND;
    if (flags & O_CLOEXEC) out |= MC_O_CLOEXEC;
    if (flags & O_EXCL) out |= MC_O_EXCL;
    if (flags & O_DIRECTORY) out |= MC_O_DIRECTORY;
    if (flags & O_NOFOLLOW) out |= MC_O_NOFOLLOW;
    if (flags & O_NONBLOCK) out |= MC_O_NONBLOCK;
    if ((flags & O_SYNC)==O_SYNC) out |= MC_O_SYNC;
    else if(flags & O_DSYNC) out |= MC_O_DSYNC;
    *native = out;
    return 0;
}
int io(uintptr_t number, int fd, void *buffer, size_t size, ssize_t *done, off_t off = 0) {
    auto r = call(number, fd, ptr(buffer), size, off);
    if (int e = error(r)) return e;
    *done = r;
    return 0;
}
}

namespace mlibc {
void Sysdeps<LibcLog>::operator()(const char *s) {
    call(MC_WRITE, 2, ptr(s), strlen(s));
    call(MC_WRITE, 2, ptr("\n"), 1);
}
void Sysdeps<LibcPanic>::operator()() {
    sysdep<LibcLog>("mlibc: fatal runtime error");
    sysdep<Exit>(127);
}
void Sysdeps<Exit>::operator()(int status) { call(MC_EXIT, status); __builtin_trap(); }
pid_t Sysdeps<FutexTid>::operator()() { return call(MC_GETTID); }
int Sysdeps<TcbSet>::operator()(void *tcb) { return error(call(MC_SET_FSBASE, ptr(tcb))); }
int Sysdeps<VmMap>::operator()(void *hint, size_t size, int prot, int flags, int fd, off_t offset, void **out) {
    if (offset < 0) return EINVAL;
    if ((flags & ~(MAP_PRIVATE | MAP_SHARED | MAP_FIXED | MAP_ANONYMOUS)) ||
        (prot & ~(PROT_READ | PROT_WRITE | PROT_EXEC))) return EINVAL;
    // These public ABI values are verified here instead of assumed in callers.
    static_assert(PROT_READ == MC_PROT_READ && PROT_WRITE == MC_PROT_WRITE && PROT_EXEC == MC_PROT_EXEC);
    static_assert(MAP_PRIVATE == MC_MAP_PRIVATE && MAP_SHARED == MC_MAP_SHARED &&
                  MAP_FIXED == MC_MAP_FIXED && MAP_ANONYMOUS == MC_MAP_ANONYMOUS);
    auto r = call(MC_MMAP, ptr(hint), size, prot | (uintptr_t(flags) << 8), fd, offset);
    if (int e = error(r)) return e;
    *out = reinterpret_cast<void *>(r);
    return 0;
}
int Sysdeps<VmUnmap>::operator()(void *p, size_t n) { return error(call(MC_MUNMAP, ptr(p), n)); }
int Sysdeps<VmProtect>::operator()(void *p, size_t n, int prot) { return error(call(MC_MPROTECT, ptr(p), n, prot)); }
int Sysdeps<Mlock>::operator()(const void *address, size_t length) {
    return error(call(MC_POSIX_SIGNAL, 17, ptr(address), length, 1));
}
int Sysdeps<Munlock>::operator()(const void *address, size_t length) {
    return error(call(MC_POSIX_SIGNAL, 17, ptr(address), length, 0));
}
int Sysdeps<Mlockall>::operator()(int flags) {
    return error(call(MC_POSIX_SIGNAL, 18, flags));
}
int Sysdeps<Munlockall>::operator()() {
    return error(call(MC_POSIX_SIGNAL, 18, 0, 1));
}
int Sysdeps<AnonAllocate>::operator()(size_t n, void **p) {
    return sysdep<VmMap>(nullptr, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0, p);
}
int Sysdeps<AnonFree>::operator()(void *p, size_t n) { return sysdep<VmUnmap>(p, n); }
int Sysdeps<FutexWait>::operator()(int *p, int expected, const timespec *timeout) {
    uintptr_t ms = 0;
    if (timeout) {
        if (timeout->tv_sec < 0 || timeout->tv_nsec < 0 || timeout->tv_nsec >= 1000000000) return EINVAL;
        if (!timeout->tv_sec && !timeout->tv_nsec) return ETIMEDOUT;
        if (uintptr_t(timeout->tv_sec) > (UINT64_MAX - 1000) / 1000) return EINVAL;
        ms = uintptr_t(timeout->tv_sec) * 1000 + (timeout->tv_nsec + 999999) / 1000000;
    }
    return error(call(MC_FUTEX_WAIT32, ptr(p), uint32_t(expected), ms));
}
int Sysdeps<FutexWake>::operator()(int *p, bool all) {
    return error(call(MC_FUTEX_WAKE32, ptr(p), all ? INT_MAX : 1));
}
int Sysdeps<Open>::operator()(const char *path, int flags, mode_t mode, int *fd) {
    uintptr_t f;
    if (int e = open_flags(flags, &f)) return e;
    auto r = call(MC_OPEN, ptr(path), strlen(path), f, mode);
    if (int e = error(r)) return e;
    *fd = r;
    return 0;
}
int Sysdeps<Uname>::operator()(struct utsname *output) {
    char fields[4][65]{};
    if (int e = error(call(MC_POSIX_SIGNAL, 19, ptr(fields)))) return e;
    memset(output, 0, sizeof(*output));
    memcpy(output->sysname, fields[0], sizeof(fields[0]));
    memcpy(output->release, fields[1], sizeof(fields[1]));
    memcpy(output->version, fields[2], sizeof(fields[2]));
    memcpy(output->machine, fields[3], sizeof(fields[3]));
    strcpy(output->nodename, "machos");
    return 0;
}

int Sysdeps<OpenDir>::operator()(const char *path, int *fd) {
    return sysdep<Open>(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC, 0, fd);
}

int Sysdeps<ReadEntries>::operator()(int fd, void *buffer, size_t capacity, size_t *bytes_read) {
    struct Entry {
        uint64_t kind, size, mtime, mode, uid, gid, name_length;
        char name[256];
        uint64_t inode;
    } entry{};
    constexpr size_t header = offsetof(struct dirent, d_name);
    if (capacity < sizeof(struct dirent)) return EINVAL;
    *bytes_read = 0;
    while (capacity - *bytes_read >= sizeof(struct dirent)) {
        auto result = call(MC_READDIR_LONG, fd, UINT64_MAX, ptr(&entry));
        if (int e = error(result)) return *bytes_read ? 0 : e;
        if (!result) break;
        struct dirent record{};
        record.d_ino = entry.inode;
        record.d_reclen = sizeof(record);
        record.d_off = call(MC_SEEK, fd, 0, MC_SEEK_CUR);
        switch (entry.kind) {
            case MC_KIND_FILE: record.d_type = DT_REG; break;
            case MC_KIND_DIR: record.d_type = DT_DIR; break;
            case MC_KIND_LINK: record.d_type = DT_LNK; break;
            default: record.d_type = DT_UNKNOWN; break;
        }
        memcpy(record.d_name, entry.name, entry.name_length);
        record.d_name[entry.name_length] = 0;
        memcpy(static_cast<char *>(buffer) + *bytes_read, &record, header + entry.name_length + 1);
        *bytes_read += sizeof(record);
    }
    return 0;
}
int Sysdeps<Read>::operator()(int fd, void *b, size_t n, ssize_t *done) { return io(MC_READ, fd, b, n, done); }
int Sysdeps<Write>::operator()(int fd, const void *b, size_t n, ssize_t *done) { return io(MC_WRITE, fd, const_cast<void *>(b), n, done); }
int Sysdeps<Pread>::operator()(int fd, void *b, size_t n, off_t o, ssize_t *done) {
    if (o < 0) return EINVAL;
    return io(MC_PREAD, fd, b, n, done, o);
}
int Sysdeps<Pwrite>::operator()(int fd, const void *b, size_t n, off_t o, ssize_t *done) {
    if (o < 0) return EINVAL;
    return io(MC_PWRITE, fd, const_cast<void *>(b), n, done, o);
}
int Sysdeps<Seek>::operator()(int fd, off_t off, int whence, off_t *out) {
    if (whence != SEEK_SET && whence != SEEK_CUR && whence != SEEK_END) return EINVAL;
    auto r = call(MC_SEEK, fd, off, whence);
    if (int e = error(r)) return e;
    *out = r;
    return 0;
}
int Sysdeps<Close>::operator()(int fd) { return error(call(MC_CLOSE, fd)); }
int Sysdeps<Isatty>::operator()(int fd) { McTermios term; return error(call(MC_TCGETATTR, fd, ptr(&term))); }
int Sysdeps<Stat>::operator()(fsfd_target target, int fd, const char *path, int flags, struct stat *out) {
    McStat s;
    uintptr_t r;
    if (flags & ~AT_SYMLINK_NOFOLLOW) return EINVAL;
    if (target == fsfd_target::fd) r = call(MC_FSTAT, fd, ptr(&s));
    else {
        if (target == fsfd_target::fd_path && fd != AT_FDCWD && path[0] != '/') return ENOTSUP;
        r = call(MC_STAT, ptr(path), strlen(path), ptr(&s), flags & AT_SYMLINK_NOFOLLOW ? MC_O_NOFOLLOW : 0);
    }
    if (int e = error(r)) return e;
    memset(out, 0, sizeof(*out));
    mode_t type;
    switch (s.kind) {
        case MC_KIND_FILE: type = S_IFREG; break;
        case MC_KIND_DIR: type = S_IFDIR; break;
        case MC_KIND_DEV: type = s.sector ? S_IFBLK : S_IFCHR; break;
        case MC_KIND_PIPE: type = S_IFIFO; break;
        case MC_KIND_LINK: type = S_IFLNK; break;
        case MC_KIND_SOCKET: type = S_IFSOCK; break;
        default: return EIO;
    }
    out->st_mode = type | s.mode; out->st_size = s.size;
    out->st_uid = s.uid; out->st_gid = s.gid; out->st_nlink = s.nlink;
    out->st_dev = s.dev; out->st_ino = s.ino; out->st_rdev = s.rdev;
    out->st_blksize = 4096; out->st_blocks = (s.size + 511) / 512;
    out->st_atim.tv_sec = out->st_mtim.tv_sec = out->st_ctim.tv_sec = s.mtime;
    return 0;
}
int Sysdeps<ClockGet>::operator()(int clock, time_t *s, long *ns) {
    uintptr_t target=0;
    if(clock < -3) {uint64_t value=uint64_t(-int64_t(clock)-4);target=value/2;clock=(value&1)?CLOCK_THREAD_CPUTIME_ID:CLOCK_PROCESS_CPUTIME_ID;if(!target)return EINVAL;}
    if (clock != CLOCK_REALTIME && clock != CLOCK_MONOTONIC && clock!=CLOCK_PROCESS_CPUTIME_ID && clock!=CLOCK_THREAD_CPUTIME_ID) return EINVAL;
    McTimespec time;
    auto r = call(MC_CLOCK,clock,ptr(&time),target);
    if (int e = error(r)) return clock==CLOCK_PROCESS_CPUTIME_ID || clock==CLOCK_THREAD_CPUTIME_ID ? EINVAL:e;
    *s = time.sec; *ns = time.nsec;
    return 0;
}
int Sysdeps<Sleep>::operator()(time_t *s, long *ns) {
    thread_testcancel();
    struct timespec request{*s,*ns},remaining{};
    auto r=call(MC_POSIX_SIGNAL,11,CLOCK_MONOTONIC,0,ptr(&request),ptr(&remaining));
    if (error(r) == EINTR) thread_testcancel();
    if(int e=error(r)){if(e==EINTR){*s=remaining.tv_sec;*ns=remaining.tv_nsec;}return e;}
    *s=0;*ns=0;return 0;
}
pid_t Sysdeps<GetPid>::operator()() { return call(MC_GETPID); }
pid_t Sysdeps<GetTid>::operator()() { return call(MC_GETTID); }
pid_t Sysdeps<GetPpid>::operator()() { return call(MC_GETPPID); }
int Sysdeps<Kill>::operator()(pid_t pid, int signal) {
    if (signal < 0 || signal >= MC_NSIG) return EINVAL;
    return error(call(MC_KILL, uintptr_t(pid), signal));
}
uid_t Sysdeps<GetUid>::operator()() { return call(MC_GETUID); }
uid_t Sysdeps<GetEuid>::operator()() { return call(MC_GETEUID); }
gid_t Sysdeps<GetGid>::operator()() { return call(MC_GETGID); }
gid_t Sysdeps<GetEgid>::operator()() { return call(MC_GETEGID); }
int Sysdeps<GetEntropy>::operator()(void *b, size_t n) {
    if (n > 256) return EIO;
    auto r = call(MC_GETRANDOM, ptr(b), n);
    if (int e = error(r)) return e;
    return r == n ? 0 : EIO;
}
int Sysdeps<Fork>::operator()(pid_t *child) {
    auto r = call(MC_FORK); if (int e = error(r)) return e; *child = r; return 0;
}
int Sysdeps<Waitpid>::operator()(pid_t pid, int *status, int flags, struct rusage *ru, pid_t *child) {
    if (flags & ~(WNOHANG | WUNTRACED)) return EINVAL;
    if (ru) return ENOTSUP;
    uint64_t st = 0;
    auto r = call(MC_WAIT, uintptr_t(pid), ptr(&st), flags);
    if (int e = error(r)) return e;
    *child = r; if (r && status) *status = st;
    return 0;
}
int Sysdeps<Execve>::operator()(const char *path, char *const argv[], char *const envp[]) {
    // The native ABI packs argv/env into bounded NUL-separated buffers.
    char args[65536], env[65536];
    auto pack = [](char *out, char *const vec[], size_t *used) {
        *used = 0;
        if (vec) for (size_t i = 0; vec[i]; ++i) {
            size_t n = strnlen(vec[i], 65536) + 1;
            if (n > 65535 - *used) return E2BIG;
            memcpy(out + *used, vec[i], n); *used += n;
        }
        out[*used] = 0;
        return 0;
    };
    size_t an, en;
    if (int e = pack(args, argv, &an)) return e;
    if (int e = pack(env, envp, &en)) return e;
    return error(call(MC_EXECVE, ptr(path), strlen(path), ptr(args), an, ptr(env)));
}
int Sysdeps<Access>::operator()(const char *path, int mode) { return error(call(MC_ACCESS, ptr(path), strlen(path), mode)); }
int Sysdeps<Chdir>::operator()(const char *path) { return error(call(MC_CHDIR, ptr(path), strlen(path))); }
int Sysdeps<GetCwd>::operator()(char *b, size_t n) { return error(call(MC_GETCWD, ptr(b), n)); }
int Sysdeps<Mkdir>::operator()(const char *p, mode_t m) { return error(call(MC_MKDIR, ptr(p), strlen(p), m)); }
int Sysdeps<Unlinkat>::operator()(int fd, const char *path, int flags) {
    if (fd != AT_FDCWD && path[0] != '/') return ENOTSUP;
    if (flags & ~AT_REMOVEDIR) return EINVAL;
    struct stat s;
    if (int e = sysdep<Stat>(fsfd_target::path, 0, path, AT_SYMLINK_NOFOLLOW, &s)) return e;
    if (flags & AT_REMOVEDIR) { if (!S_ISDIR(s.st_mode)) return ENOTDIR; }
    else if (S_ISDIR(s.st_mode)) return EISDIR;
    return error(call(MC_REMOVE, ptr(path), strlen(path)));
}
int Sysdeps<Rmdir>::operator()(const char *p) { return sysdep<Unlinkat>(AT_FDCWD, p, AT_REMOVEDIR); }
int Sysdeps<Rename>::operator()(const char *a, const char *b) { return error(call(MC_RENAME, ptr(a), strlen(a), ptr(b), strlen(b))); }
int Sysdeps<Dup>::operator()(int fd, int flags, int *out) {
    if (flags & ~O_CLOEXEC) return EINVAL;
    auto r = flags & O_CLOEXEC ? call(MC_FCNTL, fd, MC_F_DUPFD_CLOEXEC, 0) : call(MC_DUP, fd);
    if (int e = error(r)) return (flags & O_CLOEXEC) && e == EINVAL ? EMFILE : e;
    *out = r; return 0;
}
int Sysdeps<Dup2>::operator()(int fd, int flags, int out) {
    if (flags & ~O_CLOEXEC) return EINVAL;
    if (flags & O_CLOEXEC) return error(call(MC_FCNTL, fd, MC_F_DUP2_CLOEXEC, out));
    return error(call(MC_DUP2, fd, out));
}
int Sysdeps<Fcntl>::operator()(int fd, int request, va_list args, int *out) {
    static_assert(F_DUPFD == MC_F_DUPFD && F_GETFD == MC_F_GETFD && F_SETFD == MC_F_SETFD &&
                  F_GETFL == MC_F_GETFL && F_SETFL == MC_F_SETFL);
    if (request == F_GETLK || request == F_SETLK || request == F_SETLKW) {
        auto lock = va_arg(args, struct flock *);
        if (!lock) return EFAULT;
        uint64_t kind;
        switch (lock->l_type) {
            case F_RDLCK: kind = 0; break;
            case F_WRLCK: kind = 1; break;
            case F_UNLCK: kind = 2; break;
            default: return EINVAL;
        }
        uint64_t data[5] = {kind, uint64_t(lock->l_whence), uint64_t(lock->l_start),
                           uint64_t(lock->l_len), uint64_t(lock->l_pid)};
        int command = request == F_GETLK ? 20 : (request == F_SETLK ? 21 : 22);
        if (int e = error(call(MC_FCNTL, fd, command, ptr(data)))) return e;
        if (request == F_GETLK) {
            lock->l_type = data[0] == 2 ? F_UNLCK : (data[0] == 0 ? F_RDLCK : F_WRLCK);
            lock->l_whence = data[1]; lock->l_start = data[2];
            lock->l_len = data[3]; lock->l_pid = data[4];
        }
        *out = 0;
        return 0;
    }
    uintptr_t arg = 0;
    int native_request = request;
    if (request == F_DUPFD_CLOEXEC) native_request = MC_F_DUPFD_CLOEXEC;
    if (request == F_SETFD || request == F_DUPFD || request == F_DUPFD_CLOEXEC) arg = va_arg(args, int);
    else if (request == F_SETFL) {
        int flags = va_arg(args, int);
        if (flags & ~(O_ACCMODE | O_APPEND | O_NONBLOCK | O_SYNC | O_DSYNC | O_LARGEFILE)) return ENOTSUP;
        arg = (flags & O_APPEND ? MC_O_APPEND : 0) | (flags & O_NONBLOCK ? MC_O_NONBLOCK : 0);
    } else if (request != F_GETFD && request != F_GETFL) return ENOTSUP;
    auto r = call(MC_FCNTL, fd, native_request, arg);
    if (int e = error(r)) return e;
    if (request == F_GETFL) {
        uintptr_t access = r & (MC_O_READ | MC_O_WRITE);
        *out = access == MC_O_READ ? O_RDONLY : access == MC_O_WRITE ? O_WRONLY : O_RDWR;
        if (r & MC_O_APPEND) *out |= O_APPEND;
        if (r & MC_O_NONBLOCK) *out |= O_NONBLOCK;
        if (r & MC_O_SYNC) *out |= O_SYNC;
        if (r & MC_O_DSYNC) *out |= O_DSYNC;
    } else *out = r;
    return 0;
}
int Sysdeps<Pipe>::operator()(int *fds, int flags) {
    if (flags) return ENOTSUP;
    uint64_t pair[2]; auto r = call(MC_PIPE, ptr(pair));
    if (int e = error(r)) return e;
    fds[0] = pair[0]; fds[1] = pair[1]; return 0;
}
int Sysdeps<Fchmod>::operator()(int fd, mode_t mode) { return error(call(MC_FCHMOD, fd, mode)); }
int Sysdeps<Chmod>::operator()(const char *path, mode_t mode) { return error(call(MC_CHMOD, ptr(path), strlen(path), mode)); }
int Sysdeps<Ftruncate>::operator()(int fd,size_t length) {
    if(length>INT64_MAX)return EINVAL;
    return error(call(MC_FTRUNCATE,fd,length));
}
int Sysdeps<Truncate>::operator()(const char *path,off_t length) {
    if(length<0)return EINVAL;
    int fd;if(int e=sysdep<Open>(path,O_WRONLY,0,&fd))return e;
    int e=sysdep<Ftruncate>(fd,length);sysdep<Close>(fd);return e;
}

int Sysdeps<Msync>::operator()(void *address,size_t length,int flags) {
    return error(call(MC_POSIX_SIGNAL,13,ptr(address),length,flags));
}

int Sysdeps<GetRlimit>::operator()(int resource,struct rlimit *limit) {
    if(resource!=RLIMIT_NOFILE && resource!=RLIMIT_AS && resource!=RLIMIT_MEMLOCK && resource!=RLIMIT_DATA)return EINVAL;
    if(!limit)return EFAULT;
    uint64_t values[2];auto r=call(MC_POSIX_SIGNAL,14,resource == RLIMIT_NOFILE ? 0 : (resource == RLIMIT_AS ? 1 : (resource == RLIMIT_MEMLOCK ? 2 : 3)),0,ptr(values));
    if(int e=error(r))return e;limit->rlim_cur=values[0];limit->rlim_max=values[1];return 0;
}
int Sysdeps<SetRlimit>::operator()(int resource,const struct rlimit *limit) {
    if(resource!=RLIMIT_NOFILE && resource!=RLIMIT_AS && resource!=RLIMIT_MEMLOCK && resource!=RLIMIT_DATA)return EINVAL;
    if(!limit)return EFAULT;
    uint64_t values[2]={limit->rlim_cur,limit->rlim_max};
    return error(call(MC_POSIX_SIGNAL,14,resource == RLIMIT_NOFILE ? 0 : (resource == RLIMIT_AS ? 1 : (resource == RLIMIT_MEMLOCK ? 2 : 3)),ptr(values),0));
}

}

namespace mlibc {
int Sysdeps<Socketpair>::operator()(int domain,int type,int protocol,int *fds) {
    if(domain!=AF_UNIX)return EAFNOSUPPORT;
    if(protocol)return EPROTONOSUPPORT;
    int kind=type & ~(SOCK_CLOEXEC|SOCK_NONBLOCK);
    if(kind!=SOCK_STREAM && kind!=SOCK_DGRAM)return EPROTOTYPE;
    uint64_t native=kind==SOCK_STREAM?MC_SOCK_STREAM:MC_SOCK_DGRAM;
    if(type&SOCK_CLOEXEC)native|=MC_SOCK_CLOEXEC;
    if(type&SOCK_NONBLOCK)native|=MC_SOCK_NONBLOCK;
    uint64_t pair[2];auto r=call(MC_SOCKETPAIR,native,ptr(pair));
    if(int e=error(r))return e;
    fds[0]=pair[0];fds[1]=pair[1];return 0;
}
int Sysdeps<GetSockopt>::operator()(int fd,int layer,int option,void *buffer,socklen_t *size) {
    if(layer!=SOL_SOCKET)return ENOPROTOOPT;
    if(!size || (!buffer && *size))return EFAULT;
    uint64_t native;
    if(option==SO_SNDBUF)native=MC_SO_SNDBUF;
    else if(option==SO_RCVBUF)native=MC_SO_RCVBUF;
    else if(option==SO_ERROR)native=MC_SO_ERROR;
    else return ENOPROTOOPT;
    auto r=call(MC_GETSOCKOPT,fd,native);if(int e=error(r))return e;
    int value=r;if(option==SO_ERROR && r)value=error(uintptr_t(0)-r);
    socklen_t copied=*size<sizeof(value)?*size:sizeof(value);
    memcpy(buffer,&value,copied);*size=copied;return 0;
}
int Sysdeps<Shutdown>::operator()(int fd,int how) {
    if(how<SHUT_RD || how>SHUT_RDWR)return EINVAL;
    return error(call(MC_SHUTDOWN,fd,how==SHUT_RD?MC_SHUT_RD:how==SHUT_WR?MC_SHUT_WR:MC_SHUT_RDWR));
}
}

extern "C" int __machos_futex_has_waiters(int *word) {
    auto result = machos::call(MC_POSIX_SIGNAL, 21, reinterpret_cast<uintptr_t>(word));
    if (machos::failed(result)) return -error(result);
    return static_cast<int>(result);
}
