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
	(void)args;
	int x = 42;
	puts("Thread technology Inc. LICENZED BY MACROLEXA (R) (A) (B) (C)");
	DBG_LOG("thread", getpid(), getppid(), gettid(), "Hello from thread! x=%d, ptrX=%p", x, &x);
	return (void *)(intptr_t)x;
}

int main()
{
	DBG_LOG("main", getpid(), getppid(), gettid(), "Hello from main!");

	pthread_t tid;
	int err;
	void *ret = NULL;

	err = pthread_create(&tid, NULL, mythread, NULL);
	if (err)
	{
		DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() failed");
		return EXIT_FAILURE;
	}

	sleep(10);

	err = pthread_join(tid, &ret);
	if (err != 0)
	{
		DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_join() failed");
		return EXIT_FAILURE;
	}

	int value = (int)(intptr_t)ret;
	DBG_LOG("main", getpid(), getppid(), gettid(), "Get from thread: x=%d, ptrX=%p", value, &value);

	sleep(5);

	//pthread_exit(NULL);
	return EXIT_SUCCESS;
}
