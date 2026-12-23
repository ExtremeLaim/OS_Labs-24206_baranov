#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

#include "debugger.h"

typedef struct Data {
	int number;
	char* text;
} data_t;

void *my_thread(void *arg) {
    data_t *d = (data_t *)arg;

	DBG_LOG("thread", getpid(), getppid(), gettid(), "number = %d, text = %s", d->number, d->text);

    return NULL;
}

int main(void) {
    data_t data;
    data.number = 42;
    data.text = "Hello from thread";

    DBG_LOG("main", getpid(), getppid(), gettid(), "number = %d, text = %s", data.number, data.text);

    pthread_t tid;
    int err = pthread_create(&tid, NULL, my_thread, &data);
    if (err != 0) {
    	DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() error: %s", strerror(err));
        return EXIT_FAILURE;
    }

    pthread_join(tid, NULL);

	return EXIT_SUCCESS;
}
