#include <mlibc/all-sysdeps.hpp>
#include <mlibc/tcb.hpp>
#include <mlibc/thread-types.hpp>
#include <machos/syscall.hpp>
#include <errno.h>
#include <sys/shm.h>
#include <fcntl.h>
#include <limits.h>
#include <mqueue.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

namespace {
uintptr_t ptr(const void *p) { return reinterpret_cast<uintptr_t>(p); }
int native_error(uintptr_t r) {
    if (!machos::failed(r)) return 0;
    switch (0-r) {
#include <machos/errors.inc>
        default: return EIO;
    }
}
int result(uintptr_t r) { if (int e = native_error(r)) { errno = e; return -1; } return r; }
int mq_attributes(mqd_t fd, uintptr_t flags, mq_attr *out) {
    uint64_t a[4];
    int e = native_error(machos::call(MC_MQ_ATTR, fd, flags, ptr(a)));
    if (e) return e;
    if (out) {
        memset(out, 0, sizeof(*out));
        out->mq_flags = (a[0] & MC_O_NONBLOCK) ? O_NONBLOCK : 0;
        out->mq_maxmsg = a[1]; out->mq_msgsize = a[2]; out->mq_curmsgs = a[3];
    }
    return 0;
}
}
namespace mlibc {
int Sysdeps<MqOpen>::operator()(const char *name, int flags, mode_t mode, mq_attr *attr, mqd_t *out) {
    if (flags & ~(O_ACCMODE | O_CREAT | O_EXCL | O_NONBLOCK | O_CLOEXEC)) return EINVAL;
    uint64_t f;
    switch (flags & O_ACCMODE) {
        case O_RDONLY: f = MC_O_READ; break;
        case O_WRONLY: f = MC_O_WRITE; break;
        case O_RDWR: f = MC_O_READ | MC_O_WRITE; break;
        default: return EINVAL;
    }
    if (flags & O_CREAT) f |= MC_O_CREATE;
    if (flags & O_EXCL) f |= MC_O_EXCL;
    if (flags & O_NONBLOCK) f |= MC_O_NONBLOCK;
    if (flags & O_CLOEXEC) f |= MC_O_CLOEXEC;
    uint64_t a[2] = {attr ? uint64_t(attr->mq_maxmsg) : 10, attr ? uint64_t(attr->mq_msgsize) : 8192};
    auto r = machos::call(MC_MQ_OPEN, ptr(name), strlen(name), f, mode, ptr(a));
    if (int e = native_error(r)) return e;
    *out = r; return 0;
}
int Sysdeps<MqUnlink>::operator()(const char *name) { return native_error(machos::call(MC_MQ_UNLINK, ptr(name), strlen(name))); }
int Sysdeps<MqGetAttr>::operator()(mqd_t fd, mq_attr *out) { if (!out) return EINVAL; return mq_attributes(fd, UINT64_MAX, out); }
int Sysdeps<MqSetAttr>::operator()(mqd_t fd, const mq_attr *a, mq_attr *old) {
    if (!a) return EINVAL;
    return mq_attributes(fd, a->mq_flags & O_NONBLOCK ? MC_O_NONBLOCK : 0, old);
}
}
extern "C" int mq_close(mqd_t fd) { return close(fd); }
extern "C" int mq_timedsend(mqd_t fd, const char *buffer, size_t length, unsigned priority, const timespec *deadline) {
    return result(machos::call(MC_MQ_SEND, fd, ptr(buffer), length, priority, ptr(deadline)));
}
extern "C" int mq_send(mqd_t fd, const char *buffer, size_t length, unsigned priority) { return mq_timedsend(fd, buffer, length, priority, nullptr); }
extern "C" ssize_t mq_timedreceive(mqd_t fd, char *buffer, size_t size, unsigned *priority, const timespec *deadline) {
    uint64_t value = 0;
    auto r = machos::call(MC_MQ_RECEIVE, fd, ptr(buffer), size, ptr(&value), ptr(deadline));
    if (int e = native_error(r)) { errno = e; return -1; }
    if (priority) *priority = value;
    return r;
}
namespace {
struct NotificationContext { int fd; uint64_t token; struct sigevent event; };
void *queue_notification_worker(void *arg) {
    auto context=static_cast<NotificationContext *>(arg);
    int e;
    do { e=native_error(machos::call(MC_MQ_NOTIFY,context->fd,context->token,0,3)); } while(e==EINTR);
    auto event=context->event;
    machos::call(MC_MQ_NOTIFY,context->fd,0,0,4);
    free(context);
    if(!e) event.sigev_notify_function(event.sigev_value);
    return nullptr;
}
}
extern "C" int mq_notify(mqd_t fd, const sigevent *event) {
    if (!event) return result(machos::call(MC_MQ_NOTIFY, fd, 0, 0, 0));
    if(event->sigev_notify==SIGEV_THREAD) {
        if(!event->sigev_notify_function) {errno=EINVAL;return -1;}
        auto context=static_cast<NotificationContext *>(malloc(sizeof(NotificationContext)));
        if(!context) return -1;
        context->fd=dup(fd);context->event=*event;
        if(context->fd<0) {free(context);return -1;}
        if(fcntl(context->fd,F_SETFD,FD_CLOEXEC)<0) {int e=errno;machos::call(MC_MQ_NOTIFY,context->fd,0,0,4);free(context);errno=e;return -1;}
        auto token=machos::call(MC_MQ_NOTIFY,fd,0,0,2);
        if(int e=native_error(token)) {machos::call(MC_MQ_NOTIFY,context->fd,0,0,4);free(context);errno=e;return -1;}
        context->token=token;
        pthread_t thread;
        int e=pthread_create(&thread,event->sigev_notify_attributes,queue_notification_worker,context);
        if(e) {machos::call(MC_MQ_NOTIFY,fd,0,0,0);machos::call(MC_MQ_NOTIFY,context->fd,0,0,4);free(context);errno=e;return -1;}
        pthread_detach(thread);
        return 0;
    }
    if (event->sigev_notify != SIGEV_SIGNAL && event->sigev_notify != SIGEV_NONE) { errno = EINVAL; return -1; }
    if (event->sigev_notify == SIGEV_SIGNAL && (event->sigev_signo <= 0 || event->sigev_signo >= MC_NSIG)) { errno = EINVAL; return -1; }
    return result(machos::call(MC_MQ_NOTIFY, fd, event->sigev_notify == SIGEV_SIGNAL ? event->sigev_signo : 0,
        ptr(event->sigev_value.sival_ptr), 1));
}
extern "C" int sighold(int sig) { sigset_t set; if (sigemptyset(&set) || sigaddset(&set, sig)) return -1; return sigprocmask(SIG_BLOCK, &set, nullptr); }
extern "C" int sigrelse(int sig) { sigset_t set; if (sigemptyset(&set) || sigaddset(&set, sig)) return -1; return sigprocmask(SIG_UNBLOCK, &set, nullptr); }
extern "C" int sigignore(int sig) { struct sigaction action{}; action.sa_handler = SIG_IGN; return sigaction(sig, &action, nullptr); }
extern "C" int sigpause(int sig) {
    sigset_t set;
    if (sigprocmask(SIG_SETMASK, nullptr, &set) || sigdelset(&set, sig)) return -1;
    return sigsuspend(&set);
}
extern "C" __sighandler sigset(int sig, __sighandler handler) {
    if (sig <= 0 || sig >= MC_NSIG || sig == SIGKILL || sig == SIGSTOP || handler == SIG_ERR) { errno = EINVAL; return SIG_ERR; }
    sigset_t before;
    if (sigprocmask(SIG_SETMASK, nullptr, &before)) return SIG_ERR;
    struct sigaction previous{}, action{};
    action.sa_handler = handler;
    if (sigaction(sig, handler == SIG_HOLD ? nullptr : &action, &previous)) return SIG_ERR;
    if ((handler == SIG_HOLD ? sighold(sig) : sigrelse(sig))) return SIG_ERR;
    return sigismember(&before, sig) ? SIG_HOLD : previous.sa_handler;
}
extern "C" int pthread_mutex_getprioceiling(const pthread_mutex_t *mutex, int *ceiling) {
    if (!mutex || !ceiling) return EINVAL;
    auto value = __mlibc_mutex::from(const_cast<pthread_mutex_t *>(mutex));
    if (!(value->__mlibc_flags & __mlibc_mutex::mutexPrioProtect)) return EINVAL;
    *ceiling = __atomic_load_n(&value->__mlibc_prioceiling, __ATOMIC_RELAXED);
    return 0;
}
extern "C" int pthread_mutex_setprioceiling(pthread_mutex_t *mutex, int ceiling, int *old) {
    if (!mutex || ceiling < 1 || ceiling > 99) return EINVAL;
    int e = pthread_mutex_lock(mutex);
    if (e) return e;
    auto value = __mlibc_mutex::from(mutex);
    int before = __atomic_exchange_n(&value->__mlibc_prioceiling, ceiling, __ATOMIC_RELAXED);
    if (old) *old = before;
    return pthread_mutex_unlock(mutex);
}

// Named semaphores map the same native counter page in every opener.
extern "C" void *__machos_sem_open(const char *name,int flags,unsigned mode,unsigned value) {
    if(flags & ~(O_CREAT|O_EXCL)){errno=EINVAL;return nullptr;}
    uint64_t native=(flags&O_CREAT?MC_O_CREATE:0)|(flags&O_EXCL?MC_O_EXCL:0);
    uint64_t attributes[2]={mode,value};
    auto r=machos::call(MC_POSIX_SEMAPHORE,0,ptr(name),strlen(name),native,ptr(attributes));
    if(int e=native_error(r)){errno=e;return nullptr;}return reinterpret_cast<void *>(r);
}
extern "C" int __machos_sem_close(void *address) {return result(machos::call(MC_POSIX_SEMAPHORE,1,ptr(address)));}
extern "C" int __machos_sem_unlink(const char *name) {return result(machos::call(MC_POSIX_SEMAPHORE,2,ptr(name),strlen(name)));}

namespace mlibc {
int Sysdeps<Shmget>::operator()(int *id, key_t key, size_t size, int flags) {
    auto value = machos::call(MC_POSIX_SIGNAL, 20, 0, uint32_t(key), size, uint32_t(flags));
    if (int e = native_error(value)) return e;
    *id = value;
    return 0;
}
int Sysdeps<Shmat>::operator()(void **address, int id, const void *requested, int flags) {
    auto value = machos::call(MC_POSIX_SIGNAL, 20, 1, id, ptr(requested), uint32_t(flags));
    if (int e = native_error(value)) return e;
    *address = reinterpret_cast<void *>(value);
    return 0;
}
int Sysdeps<Shmdt>::operator()(const void *address) {
    return native_error(machos::call(MC_POSIX_SIGNAL, 20, 2, ptr(address)));
}
int Sysdeps<Shmctl>::operator()(int *result, int id, int command, struct shmid_ds *info) {
    if ((command == IPC_STAT || command == IPC_SET) && !info) return EFAULT;
    uint64_t data[13]{};
    if (command == IPC_SET) {
        data[1] = info->shm_perm.uid; data[2] = info->shm_perm.gid;
        data[5] = info->shm_perm.mode;
    }
    auto value = machos::call(MC_POSIX_SIGNAL, 20, 3, id, command, ptr(data));
    if (int e = native_error(value)) return e;
    if (command == IPC_STAT) {
        memset(info, 0, sizeof(*info));
        info->shm_perm.__ipc_perm_key = data[0];
        info->shm_perm.uid = data[1]; info->shm_perm.gid = data[2];
        info->shm_perm.cuid = data[3]; info->shm_perm.cgid = data[4];
        info->shm_perm.mode = data[5]; info->shm_segsz = data[6];
        info->shm_atime = data[7]; info->shm_dtime = data[8]; info->shm_ctime = data[9];
        info->shm_cpid = data[10]; info->shm_lpid = data[11]; info->shm_nattch = data[12];
    }
    *result = value;
    return 0;
}
}
