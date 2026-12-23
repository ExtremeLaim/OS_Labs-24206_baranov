#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

#include "debugger.h"

volatile unsigned long counter = 0;

void *my_thread(void *arg)
{
    (void)arg;
    DBG_LOG("thread", getpid(), getppid(), gettid(), "Thread created!");
	pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, NULL);
    while (1)
    {
        counter++;
        // pthread_testcancel();
    }

    return NULL;
}

int main(void)
{
    DBG_LOG("main", getpid(), getppid(), gettid(), "Hello from main!");

	sleep(5);

    pthread_t tid;
    int err = pthread_create(&tid, NULL, my_thread, NULL);
    if (err != 0)
    {
        DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() error: %s", strerror(err));
        return EXIT_FAILURE;
    }

    sleep(3);
    int res = -1;
    //res = pthread_cancel(tid);
    if (res >= 0) {
        DBG_LOG("main", getpid(), getppid(), gettid(), "cancel request sent");	
    }

    pthread_join(tid, NULL);

    DBG_LOG("main", getpid(), getppid(), gettid(), "counter=%lu", counter);
    return EXIT_SUCCESS;
}
