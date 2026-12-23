#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>

#include "debugger.h"

#define PROCESS_COUNT 20
#define THREAD_LOG_EVERY 1000UL

void *mythread(void *args)
{
    (void)args;

    DBG_LOG("thread", getpid(), getppid(), gettid(), "Hello from thread: id=%lu", (unsigned long)pthread_self());

    sleep(10);
    return NULL;
}

static void run_thread_creation_loop(void)
{
    DBG_LOG("process", getpid(), getppid(), gettid(), "Hello from process!");

    unsigned long count = 0;

    while (1)
    {
        pthread_t tid;
        int err = pthread_create(&tid, NULL, mythread, NULL);
        if (err)
        {
            DBG_ERR("child", getpid(), getppid(), gettid(),
                    "pthread_create() failed after %lu threads: %s", count, strerror(err));
            // sleep(10);
            continue;
        }

        ++count;

        if ((count % THREAD_LOG_EVERY) == 0)
        {
            DBG_LOG("process", getpid(), getppid(), gettid(), "Threads created: %lu", count);
        }
    }

    DBG_LOG("process", getpid(), getppid(), gettid(), "Threads created: %lu", count);
}

int main(void)
{
    DBG_LOG("main", getpid(), getppid(), gettid(), "Hello from main!");

    sleep(10);

    pid_t pids[PROCESS_COUNT];
    int started = 0;

    fflush(NULL);

    for (int i = 0; i < PROCESS_COUNT; ++i)
    {
        pid_t pid = fork();

        if (pid < 0)
        {
            DBG_ERR("main", getpid(), getppid(), gettid(), "fork() failed: %s", strerror(errno));
            break;
        }

        if (pid == 0)
        {
            DBG_LOG("child", getpid(), getppid(), gettid(), "Child #%d started", i + 1);
            run_thread_creation_loop();

            _exit(EXIT_SUCCESS);
        }

        pids[started++] = pid;
    }

    DBG_LOG("main", getpid(), getppid(), gettid(), "Started %d child processes", started);

    for (int i = 0; i < started; ++i)
    {
        waitpid(pids[i], NULL, 0);
    }

    return EXIT_SUCCESS;
}