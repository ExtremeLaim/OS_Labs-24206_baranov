#define _GNU_SOURCE
#include <stdio.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

#define THREADS_COUNT 5

int global = 5;

void *mythread(void *arg) {
	int local = 5;
	static int local_static;
	const int local_const = 5;

	local+=1;
	global+=1;
	
	//printf("mythread [%d %d %d %lu]: Hello from mythread!\n", getpid(), getppid(), gettid(), pthread_self());
	printf("thread_%d vars: local[%p]=%d, local_static[%p]=%d, local_const[%p]=%d, global[%p]=%d\n", gettid(), &local, local, &local_static, local_static, &local_const, local_const, &global, global);
	return NULL;
}

int main() {
	pthread_t tids[THREADS_COUNT];
	int err;

	printf("main [%d %d %d]: Hello from main!\n", getpid(), getppid(), gettid());

	for (int i = 0; i < THREADS_COUNT; i++) {
		printf("===================================================\n");
		err = pthread_create(&(tids[i]), NULL, mythread, NULL);
		if (err) {
		    printf("main: pthread_create() failed: %s\n", strerror(err));
			return -1;
		}	
		printf("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");
	}

	printf("Wait 10 seconds. Put PID: %d\n", getpid());
	sleep(10);
	
	for (int i = 0; i < THREADS_COUNT; i++) {
		err = pthread_join(tids[i], NULL);
		printf("thread_%d id: %lu\n", i, tids[i]);
	}

	return 0;
}

