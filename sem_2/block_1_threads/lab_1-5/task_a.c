#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>

#include "debugger.h"

static volatile sig_atomic_t got_sigint = 0;
static volatile sig_atomic_t stop_thread1 = 0;

static void sigint_handler(int signo)
{
    (void)signo;
    const char msg[] = "Thread 2: SIGINT handled by signal handler\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    got_sigint = 1;
}

static void *thread1_func(void *arg)
{
    (void)arg;

    sigset_t all;
    sigfillset(&all);

    int err = pthread_sigmask(SIG_BLOCK, &all, NULL);
    if (err)
    {
        DBG_ERR("thread 1", getpid(), getppid(), gettid(), "pthread_sigmask() t1 error: %s", strerror(err));
    }

    DBG_LOG("thread 1", getpid(), getppid(), gettid(), "all signals blocked");

    while (!stop_thread1)
    {
        sleep(1);
    }

    DBG_LOG("thread 1", getpid(), getppid(), gettid(), "while (!stop_thread) got stop_thread == 1");

    DBG_LOG("thread 1", getpid(), getppid(), gettid(), "exit");
    return NULL;
}

static void *thread2_func(void *arg)
{
    (void)arg;

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGINT);

    int err = pthread_sigmask(SIG_UNBLOCK, &set, NULL);
    if (err)
    {
        DBG_ERR("thread 2", getpid(), getppid(), gettid(), "pthread_sigmask() t2 error: %s", strerror(err));
    }

    DBG_LOG("thread 2", getpid(), getppid(), gettid(), "SIGINT unblocked, waiting for handler");

    while (!got_sigint)
    {
        sleep(1);
    }

    DBG_LOG("thread 2", getpid(), getppid(), gettid(), "exit");
    return NULL;
}

static void *thread3_func(void *arg)
{
    (void)arg;

    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGQUIT);

    int err = pthread_sigmask(SIG_BLOCK, &set, NULL);
    if (err)
    {
        DBG_ERR("thread 3", getpid(), getppid(), gettid(), "pthread_sigmask() t3 error: %s", strerror(err));
    }

    DBG_LOG("thread 3", getpid(), getppid(), gettid(), "SIGQUIT unblocked, waiting with sigwait()");

    int sig;
    err = sigwait(&set, &sig);
    if (err)
    {
        DBG_ERR("thread 3", getpid(), getppid(), gettid(), "sigwait() error: %s", strerror(err));
        return NULL;
    }

    DBG_LOG("thread 3", getpid(), getppid(), gettid(), "sigwait() got signal %d (SIGQUIT)", sig);

    DBG_LOG("thread 3", getpid(), getppid(), gettid(), "exit");
    return NULL;
}

int main(void)
{
    sigset_t all;
    sigfillset(&all);

    int err = pthread_sigmask(SIG_BLOCK, &all, NULL);
    if (err)
    {
        DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_sigmask() error: %s", strerror(err));
        return 1;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    if (sigaction(SIGINT, &sa, NULL) == -1)
    {
        DBG_ERR("main", getpid(), getppid(), gettid(), "sigaction() error");
        return 1;
    }

    pthread_t t1, t2, t3;

    err = pthread_create(&t1, NULL, thread1_func, NULL);
    if (err)
    {
        DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() t1 error: %s", strerror(err));
        return 1;
    }

    err = pthread_create(&t2, NULL, thread2_func, NULL);
    if (err)
    {
        DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() t2 error: %s", strerror(err));
        return 1;
    }

    err = pthread_create(&t3, NULL, thread3_func, NULL);
    if (err)
    {
        DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() t3 error: %s", strerror(err));
        return 1;
    }

    sleep(3);

    DBG_LOG("main", getpid(), getppid(), gettid(), "sending SIGINT to process");
    kill(getpid(), SIGINT);

    sleep(3);

    DBG_LOG("main", getpid(), getppid(), gettid(), "sending SIGQUIT to process");
    kill(getpid(), SIGQUIT);

    sleep(20);

    DBG_LOG("main", getpid(), getppid(), gettid(), "setting var stop_thread to 1");
    stop_thread1 = 1;

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);
    pthread_join(t3, NULL);

    return 0;
}
