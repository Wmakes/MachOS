#pragma once
#include <mlibc/thread-types.hpp>
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>

namespace machos {
// sigevent attributes belong to the caller. Snapshot them before queuing work;
// both the public attribute object and its heap-backed contents may go away.
inline int clone_notification(sigevent *event) {
    auto original=event->sigev_notify_attributes;
    event->sigev_notify_attributes=nullptr;
    if(event->sigev_notify!=SIGEV_THREAD || !original)return 0;
    auto copy=static_cast<pthread_attr_t *>(malloc(sizeof(pthread_attr_t)));
    if(!copy)return ENOMEM;
    if(int e=pthread_attr_init(copy)){free(copy);return e;}
    *__mlibc_threadattr::from(copy)=*__mlibc_threadattr::from(original);
    event->sigev_notify_attributes=copy;return 0;
}
inline void destroy_notification(sigevent *event) {
    if(auto attributes=event->sigev_notify_attributes){pthread_attr_destroy(attributes);free(attributes);event->sigev_notify_attributes=nullptr;}
}
}
