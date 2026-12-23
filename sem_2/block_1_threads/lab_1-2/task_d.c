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

	DBG_LOG("thread", getpid(), getppid(), gettid(), "Hello from thread: id=%lu", (unsigned long)pthread_self());
	// sleep(-1);
	return NULL;
}

int main()
{
	DBG_LOG("main", getpid(), getppid(), gettid(), "Hello from main!");

	unsigned long count = 0;

	sleep(10);

	while (1)
	{
		pthread_t tid;
		int err = pthread_create(&tid, NULL, mythread, NULL);
		if (err)
		{
			DBG_ERR("main", getpid(), getppid(), gettid(),
					"pthread_create() failed after %lu threads: %s", count, strerror(err));
			sleep(2);
			continue;
			// break;
		}

		count++;
	}

	DBG_LOG("main", getpid(), getppid(), gettid(), "Threads created: %lu", count);

	// sleep(10);

	// pthread_exit(NULL);
	return EXIT_SUCCESS;
}
