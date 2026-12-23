#define _GNU_SOURCE
#include <pthread.h>
#include <assert.h>

#include "queue.h"

static void sem_wait_checked(sem_t *sem)
{
	while (sem_wait(sem) == -1)
	{
		if (errno == EINTR)
		{
			continue;
		}

		fprintf(stderr, "sem_wait() failed: %s\n", strerror(errno));
		abort();
	}
}

static void sem_post_checked(sem_t *sem)
{
	if (sem_post(sem) == -1)
	{
		fprintf(stderr, "sem_post() failed: %s\n", strerror(errno));
		abort();
	}
}

static void queue_lock(queue_t *q)
{
	sem_wait_checked(&q->sem_lock);
}

static void queue_unlock(queue_t *q)
{
	sem_post_checked(&q->sem_lock);
}

void *qmonitor(void *arg)
{
	queue_t *q = (queue_t *)arg;

	printf("qmonitor: [%d %d %d]\n", getpid(), getppid(), gettid());

	while (1)
	{
		queue_print_stats(q);
		sleep(1);
	}

	return NULL;
}

queue_t *queue_init(int max_count)
{
	int err;

	queue_t *q = malloc(sizeof(queue_t));
	if (!q)
	{
		printf("Cannot allocate memory for a queue\n");
		abort();
	}

	q->first = NULL;
	q->last = NULL;
	q->max_count = max_count;
	q->count = 0;

	q->add_attempts = q->get_attempts = 0;
	q->add_count = q->get_count = 0;

	err = sem_init(&q->sem_lock, 0, 1);
	if (err != 0)
	{
		printf("queue_init: sem_init(sem_lock) failed: %s\n", strerror(err));
		free(q);
		abort();
	}

	err = sem_init(&q->free_slots, 0, max_count);
	if (err != 0)
	{
		printf("queue_init: sem_init(free_slots) failed: %s\n", strerror(err));
		sem_destroy(&q->sem_lock);
		free(q);
		abort();
	}

	err = sem_init(&q->available_items, 0, 0);
	if (err != 0)
	{
		printf("queue_init: sem_init(available_items) failed: %s\n", strerror(err));
		sem_destroy(&q->free_slots);
		sem_destroy(&q->sem_lock);
		free(q);
		abort();
	}

	err = pthread_create(&q->qmonitor_tid, NULL, qmonitor, q);
	if (err != 0)
	{
		fprintf(stderr, "pthread_create() failed: %s\n", strerror(err));

		sem_destroy(&q->available_items);
		sem_destroy(&q->free_slots);
		sem_destroy(&q->sem_lock);

		free(q);
		abort();
	}

	return q;
}

void queue_destroy(queue_t *q)
{
	if (!q)
	{
		return;
	}

	int err = pthread_cancel(q->qmonitor_tid);
	if (err)
	{
		printf("queue_destroy: pthread_cancel() failed: %s\n", strerror(err));
		abort();
	}

	err = pthread_join(q->qmonitor_tid, NULL);
	if (err)
	{
		printf("queue_destroy: pthread_join() failed: %s\n", strerror(err));
		abort();
	}

	queue_lock(q);

	qnode_t *cur = q->first;

	q->first = NULL;
	q->last = NULL;
	q->count = 0;

	queue_unlock(q);

	while (cur)
	{
		qnode_t *next = cur->next;
		free(cur);
		cur = next;
	}

	err = sem_destroy(&q->available_items);
	if (err != 0)
	{
		printf("queue_destroy: sem_destroy(available_items) failed: %s\n", strerror(err));
		abort();
	}

	err = sem_destroy(&q->free_slots);
	if (err != 0)
	{
		printf("queue_destroy: sem_destroy(free_slots) failed: %s\n", strerror(err));
		abort();
	}

	err = sem_destroy(&q->sem_lock);
	if (err != 0)
	{
		printf("queue_destroy: sem_destroy(sem_lock) failed: %s\n", strerror(err));
		abort();
	}

	free(q);
}

int queue_add(queue_t *q, int val)
{
	queue_lock(q);
	q->add_attempts++;
	queue_unlock(q);

	sem_wait_checked(&q->free_slots);

	qnode_t *new = malloc(sizeof(qnode_t));
	if (!new)
	{
		sem_post_checked(&q->free_slots);

		fprintf(stderr, "Cannot allocate memory for new node\n");
		abort();
	}

	new->val = val;
	new->next = NULL;

	queue_lock(q);

	assert(q->count <= q->max_count);

	if (!q->first)
		q->first = q->last = new;
	else
	{
		q->last->next = new;
		q->last = q->last->next;
	}

	q->count++;
	q->add_count++;

	queue_unlock(q);

	sem_post_checked(&q->available_items);

	return 1;
}

int queue_get(queue_t *q, int *val)
{
	queue_lock(q);
	q->get_attempts++;
	queue_unlock(q);

	sem_wait_checked(&q->available_items);

	queue_lock(q);

	assert(q->count >= 0);

	qnode_t *tmp = q->first;

	*val = tmp->val;
	q->first = q->first->next;

	if (!q->first)
	{
		q->last = NULL;
	}

	q->count--;
	q->get_count++;

	queue_unlock(q);

	sem_post_checked(&q->free_slots);

	free(tmp);

	return 1;
}

void queue_print_stats(queue_t *q)
{
	queue_lock(q);
	printf("queue stats: current size %d; attempts: (%ld %ld %ld); counts (%ld %ld %ld)\n",
		   q->count,
		   q->add_attempts, q->get_attempts, q->add_attempts - q->get_attempts,
		   q->add_count, q->get_count, q->add_count - q->get_count);
	queue_unlock(q);
}

void queue_print_stat_faster(queue_t *q)
{
	int count;
	long add_attempts;
	long get_attempts;
	long add_count;
	long get_count;

	queue_lock(q);

	count = q->count;
	add_attempts = q->add_attempts;
	get_attempts = q->get_attempts;
	add_count = q->add_count;
	get_count = q->get_count;

	queue_unlock(q);

	printf("queue stats: current size %d; attempts: (%ld %ld %ld); counts (%ld %ld %ld)\n",
		   count,
		   add_attempts, get_attempts, add_attempts - get_attempts,
		   add_count, get_count, add_count - get_count);
}
