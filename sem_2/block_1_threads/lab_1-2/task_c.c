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

	char str[] = "hello world";
	char* ptr = str;
	DBG_LOG("thread", getpid(), getppid(), gettid(), "Thread: pointer=%p, string=%s, ptr=%p", str, str, ptr);
	
	return (void*)1737;
}

int main() {
	DBG_LOG("main", getpid(), getppid(), gettid(), "Hello from main!");

	pthread_t tid;
	int err;
	void *ret = NULL;

	err = pthread_create(&tid, NULL, mythread, NULL);
	if(err) {
		DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() failed");
		return EXIT_FAILURE;
	}

	sleep(10);

	err = pthread_join(tid, &ret);
    if (err != 0) {
    	DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_join() failed");
        return EXIT_FAILURE;
    }

	int str = (int)ret;
	DBG_LOG("main", getpid(), getppid(), gettid(), "Get from thread: pointer=%p, string=%d", &str, str);
	
	return EXIT_SUCCESS;
}
