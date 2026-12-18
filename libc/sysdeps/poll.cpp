#include <mlibc/all-sysdeps.hpp>
#include <machos/syscall.hpp>
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <sys/select.h>

namespace {
int error(uintptr_t result){if(!machos::failed(result))return 0;switch(0-result){
#include <machos/errors.inc>
    default:return EIO;
}}
uintptr_t ptr(const void *p){return reinterpret_cast<uintptr_t>(p);}
}
namespace mlibc {
int Sysdeps<Ppoll>::operator()(pollfd *fds,nfds_t count,const timespec *timeout,const sigset_t *mask,int *out){
    if(count>MC_MAX_HANDLES)return EINVAL;
    if(count && !fds)return EFAULT;
    uint64_t entries[MC_MAX_HANDLES][3];
    for(nfds_t i=0;i<count;i++){
        entries[i][0]=int64_t(fds[i].fd);entries[i][1]=0;entries[i][2]=0;
        if(fds[i].events&(POLLIN|POLLRDNORM))entries[i][1]|=MC_EV_READ;
        if(fds[i].events&(POLLOUT|POLLWRNORM))entries[i][1]|=MC_EV_WRITE;
    }
    uint64_t native_mask=0;
    if(mask){memcpy(&native_mask,mask,8);native_mask=(native_mask<<1)|(native_mask>>63);}
    auto result=machos::call(MC_POSIX_SIGNAL,16,ptr(entries),count,ptr(timeout),mask?ptr(&native_mask):0);
    if(int e=error(result))return e;
    for(nfds_t i=0;i<count;i++){
        short events=0;uint64_t native=entries[i][2];
        if(native&MC_EV_READ)events|=fds[i].events&(POLLIN|POLLRDNORM);
        if(native&MC_EV_WRITE)events|=fds[i].events&(POLLOUT|POLLWRNORM);
        if(native&MC_EV_ERROR)events|=POLLERR;
        if(native&MC_EV_HANGUP)events|=POLLHUP;
        if(native&0x10)events|=POLLNVAL;
        fds[i].revents=events;
    }
    *out=result;return 0;
}
int Sysdeps<Poll>::operator()(pollfd *fds,nfds_t count,int timeout,int *out){
    timespec duration{timeout/1000,(timeout%1000)*1000000L};
    return sysdep<Ppoll>(fds,count,timeout<0?nullptr:&duration,nullptr,out);
}
int Sysdeps<Pselect>::operator()(int n,fd_set *read,fd_set *write,fd_set *except,const timespec *timeout,const sigset_t *mask,int *out){
    if(n<0 || n>FD_SETSIZE)return EINVAL;
    pollfd entries[MC_MAX_HANDLES];nfds_t count=0;
    for(int fd=0;fd<n;fd++){
        short events=0;
        if(read && FD_ISSET(fd,read))events|=POLLIN;
        if(write && FD_ISSET(fd,write))events|=POLLOUT;
        if(except && FD_ISSET(fd,except))events|=POLLPRI;
        if(events){if(fd>=int(MC_MAX_HANDLES))return EBADF;entries[count++]={fd,events,0};}
    }
    int ready;if(int e=sysdep<Ppoll>(entries,count,timeout,mask,&ready))return e;
    for(nfds_t i=0;i<count;i++)if(entries[i].revents&POLLNVAL)return EBADF;
    if(read)FD_ZERO(read);if(write)FD_ZERO(write);if(except)FD_ZERO(except);
    int bits=0;
    for(nfds_t i=0;i<count;i++){
        auto item=entries[i];
        if(read && (item.events&POLLIN) && (item.revents&(POLLIN|POLLHUP|POLLERR))){FD_SET(item.fd,read);bits++;}
        if(write && (item.events&POLLOUT) && (item.revents&(POLLOUT|POLLERR))){FD_SET(item.fd,write);bits++;}
        if(except && (item.events&POLLPRI) && (item.revents&POLLPRI)){FD_SET(item.fd,except);bits++;}
    }
    *out=bits;return 0;
}
}
