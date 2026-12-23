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

	DBG_LOG("thread", getpid(), getppid(), gettid(), "Hello from thread: id=%lu", (unsigned long)pthread_self());
	return NULL;
}

int main() {
	DBG_LOG("main", getpid(), getppid(), gettid(), "Hello from main!");
	int err = 0;

	pthread_attr_t attr;
	err = pthread_attr_init(&attr);
	if(err) {
		DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_attr_init() failed: %s", strerror(err));
		return EXIT_FAILURE;
	}

	err = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	if(err) {
		DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_attr_setdetachstate() failed: %s", strerror(err));
		pthread_attr_destroy(&attr);
		return EXIT_FAILURE;
	}
	
	while (1) {
		pthread_t tid;
		err = pthread_create(&tid, &attr, mythread, NULL);
		if(err) {
			DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() failed: %s", strerror(err));
			break;
		}
	}

	pthread_attr_destroy(&attr);
	return EXIT_SUCCESS;
}
