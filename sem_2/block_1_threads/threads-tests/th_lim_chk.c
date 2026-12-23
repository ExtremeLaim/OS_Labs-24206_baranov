#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>

#include "mythread.h"
#include "debugger.h"

#define PROCESS_COUNT 1
#define THREAD_LOG_EVERY 1000UL

void *thread(void *args)
{
    (void)args;

    DBG_LOG("thread", getpid(), getppid(), gettid(), "Hello from thread: id=%p", (unsigned long)pthread_self());

    //sleep(10);
    return NULL;
}

static void run_thread_creation_loop(void)
{
    DBG_LOG("process", getpid(), getppid(), gettid(), "Hello from process!");

    unsigned long count = 0;

    while (1)
    {
        mythread_t tid;
        int err = mythread_create(&tid, thread, NULL);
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

    fflush(NULL);

    run_thread_creation_loop();

    return EXIT_SUCCESS;
}
