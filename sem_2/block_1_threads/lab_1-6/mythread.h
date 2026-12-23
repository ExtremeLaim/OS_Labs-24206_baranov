#ifndef MYTHREAD_H
#define MYTHREAD_H

#include <stddef.h>

#ifdef __cplusplus
extern "C"
{
#endif

#define MYTHREAD_SUCCESS 0
#define MYTHREAD_ENOMEM (-1)
#define MYTHREAD_EINVAL (-2)
#define MYTHREAD_EAGAIN (-3)
#define MYTHREAD_EDEADLK (-4)
#define MYTHREAD_ESRCH (-5)

    typedef struct mythread *mythread_t;

    /*
     * errno is same for all threads
     */
    int mythread_create(mythread_t *restrict thread, void *(*start_routine)(void *), void *restrict arg);

    /*
     * loose exit status and retval for main thread
     * 'cause main thread created by pthread lib, not by
     * mythread lib.
     */
    _Noreturn void mythread_exit(void *retval);

    /*
     * double-join, concurent-join - UB
     */
    int mythread_join(mythread_t thread, void **retval);

    /*
     * returns NULL for main thread
     */
    mythread_t mythread_self(void);

    const char *mythread_strerror(int code);

#ifdef __cplusplus
}
#endif

#endif /* MYTHREAD_H */