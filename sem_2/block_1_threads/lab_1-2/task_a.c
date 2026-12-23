#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

#include "debugger.h"

void *mythread(void *args)
{
	pthread_detach(pthread_self());
	DBG_LOG("thread", getpid(), getppid(), gettid(), "Hello from thread!");
	sleep(10);
	return NULL;
}

int main()
{
	DBG_LOG("main", getpid(), getppid(), gettid(), "Hello from main!");

	pthread_t tid;
	int err;

	sleep(10);

	err = pthread_create(&tid, NULL, mythread, NULL);
	if (err)
	{
		DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() failed");
		return EXIT_FAILURE;
	}

	err = pthread_join(tid, NULL);
	if (err != 0)
	{
		DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_join() failed");
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
