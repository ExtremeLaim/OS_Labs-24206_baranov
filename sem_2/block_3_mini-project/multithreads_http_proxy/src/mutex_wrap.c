#include "mutex_wrap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(int err, const char *what)
{
    if (err)
    {
        fprintf(stderr, "mutex misuse: %s: %s\n", what, strerror(err));
        abort();
    }
}

void wrapped_mutex_init(pthread_mutex_t *mutex)
{
    pthread_mutexattr_t attr;

    check(pthread_mutexattr_init(&attr), "mutexattr_init");
    check(pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_ERRORCHECK), "mutexattr_settype");
    check(pthread_mutexattr_setrobust(&attr, PTHREAD_MUTEX_ROBUST), "mutexattr_setrobust");
    check(pthread_mutex_init(mutex, &attr), "mutex_init");
    check(pthread_mutexattr_destroy(&attr), "mutexattr_destroy");
}

void wrapped_mutex_lock(pthread_mutex_t *mutex)
{
    check(pthread_mutex_lock(mutex), "mutex_lock");
}

void wrapped_mutex_unlock(pthread_mutex_t *mutex)
{
    check(pthread_mutex_unlock(mutex), "mutex_unlock");
}

void wrapped_mutex_destroy(pthread_mutex_t *mutex)
{
    check(pthread_mutex_destroy(mutex), "mutex_destroy");
}

void wrapped_cond_init(pthread_cond_t *cond)
{
    check(pthread_cond_init(cond, NULL), "cond_init");
}

void wrapped_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex)
{
    check(pthread_cond_wait(cond, mutex), "cond_wait");
}

void wrapped_cond_signal(pthread_cond_t *cond)
{
    check(pthread_cond_signal(cond), "cond_signal");
}

void wrapped_cond_broadcast(pthread_cond_t *cond)
{
    check(pthread_cond_broadcast(cond), "cond_broadcast");
}

void wrapped_cond_destroy(pthread_cond_t *cond)
{
    check(pthread_cond_destroy(cond), "cond_destroy");
}