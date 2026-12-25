#ifndef __FITOS_QUEUE_H__
#define __FITOS_QUEUE_H__

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>
#include <semaphore.h>

typedef struct _QueueNode
{
	int val;
	struct _QueueNode *next;
} qnode_t;

typedef struct _Queue
{
	qnode_t *first;
	qnode_t *last;

	pthread_t qmonitor_tid;

	int count;
	int max_count;

	// queue statistics
	long add_attempts;
	long get_attempts;
	long add_count;
	long get_count;

	pthread_spinlock_t spin_lock;
	pthread_mutex_t mutex_lock;
	pthread_cond_t not_empty;
	pthread_cond_t not_full;
	sem_t sem_lock;
	sem_t free_slots;
	sem_t available_items;
} queue_t;

queue_t *queue_init(int max_count);

// q = NULL; after use!!!!
void queue_destroy(queue_t *q);

int queue_add(queue_t *q, int val);

int queue_get(queue_t *q, int *val);

void queue_print_stats(queue_t *q);

#endif // __FITOS_QUEUE_H__
