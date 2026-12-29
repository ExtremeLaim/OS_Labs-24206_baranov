#ifndef MUTEX_WRAP_H
#define MUTEX_WRAP_H

#include <pthread.h>

// ERRORCHECK + ROBUST mutex and condvar wrappers //

void wrapped_mutex_init(pthread_mutex_t *mutex);
void wrapped_mutex_lock(pthread_mutex_t *mutex);
void wrapped_mutex_unlock(pthread_mutex_t *mutex);
void wrapped_mutex_destroy(pthread_mutex_t *mutex);

void wrapped_cond_init(pthread_cond_t *cond);
void wrapped_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex);
void wrapped_cond_signal(pthread_cond_t *cond);
void wrapped_cond_broadcast(pthread_cond_t *cond);
void wrapped_cond_destroy(pthread_cond_t *cond);

#endif