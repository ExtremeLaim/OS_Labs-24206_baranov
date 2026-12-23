#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

#include "debugger.h"

typedef struct Data
{
	int number;
	char *text;
} data_t;

void *my_thread(void *arg)
{
	data_t *d = (data_t *)arg;

	DBG_LOG("thread", getpid(), getppid(), gettid(), "number = %d, text = %s", d->number, d->text);

	free(d->text);
	free(d);

	return NULL;
}

int main(void)
{
	data_t *data = malloc(sizeof(struct Data));
	if (!data)
	{
		return EXIT_FAILURE;
	}

	data->number = 42;
	data->text = malloc(32);
	if (!data->text)
	{
		free(data);
		return EXIT_FAILURE;
	}
	strcpy(data->text, "Hello from thread");

	DBG_LOG("main", getpid(), getppid(), gettid(), "number = %d, text = %s", data->number, data->text);

	int err = 0;

	pthread_attr_t attr;
	err = pthread_attr_init(&attr);
	if (err)
	{
		DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_attr_init() failed: %s", strerror(err));
		return EXIT_FAILURE;
	}

	err = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	if (err)
	{
		DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_attr_setdetachstate() failed: %s", strerror(err));
		pthread_attr_destroy(&attr);
		return EXIT_FAILURE;
	}

	pthread_t tid;
	err = pthread_create(&tid, NULL, my_thread, data);
	if (err != 0)
	{
		DBG_ERR("main", getpid(), getppid(), gettid(), "pthread_create() error: %s", strerror(err));
		free(data->text);
		free(data);
		return EXIT_FAILURE;
	}

	pthread_attr_destroy(&attr);

	pthread_exit(NULL);
	// return EXIT_SUCCESS;
}
