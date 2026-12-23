#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

#include "debugger.h"

void *my_thread(void *arg)
{
    (void)arg;
	pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);
    while (1)
    {
        DBG_LOG("thread", getpid(), getppid(), gettid(), "Hello from thread!");
        fflush(stdout);
        sleep(10);
        pthread_testcancel();
    }

    return NULL;
}

int main(void)
{
    DBG_LOG("main", getpid(), getppid(), gettid(), "Hello from main!");

	sleep(10);
	
    pthread_t tid;
    int err = pthread_create(&tid, NULL, my_thread, NULL);
    if (err != 0)
    {
        DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() error: %s", strerror(err));
        return EXIT_FAILURE;
    }

    sleep(3);
    int res = pthread_cancel(tid);
    if (res >= 0) {
    	DBG_LOG("main", getpid(), getppid(), gettid(), "cancel sended to thread");
    }
    pthread_join(tid, NULL);

    DBG_LOG("main", getpid(), getppid(), gettid(), "thread canceled");
    return EXIT_SUCCESS;
}
