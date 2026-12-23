#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

#include "debugger.h"

void *mythread(void *args) {
	(void)args;

	int err = pthread_detach(pthread_self());
	if (err != 0) {
		DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() failed: %s", strerror(err));
		fprintf(stderr, "pthread_detach: %s\n", strerror(err));
	}

	DBG_LOG("thread", getpid(), getppid(), gettid(), "Hello from thread: id=%lu", (unsigned long)pthread_self());
	return NULL;
}

int main() {
	DBG_LOG("main", getpid(), getppid(), gettid(), "Hello from main!");

	unsigned long count = 0;
	
	while (1) {
		pthread_t tid;
		int err = pthread_create(&tid, NULL, mythread, NULL);
		if(err) {
			DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() failed: %s", strerror(err));
			break;
		}

		count++;
	}

	DBG_LOG("main", getpid(), getppid(), gettid(), "Threads created: %lu", count);

	return EXIT_SUCCESS;
}
