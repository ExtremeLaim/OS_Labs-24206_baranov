#define _GNU_SOURCE
#include <pthread.h>
#include <assert.h>

#include "queue.h"

static void queue_lock(queue_t *q)
{
	int err = pthread_mutex_lock(&q->mutex_lock);

	if (err != 0)
	{
		fprintf(stderr, "pthread_mutex_lock() failed: %s\n", strerror(err));
		abort();
	}
}

static void queue_unlock(queue_t *q)
{
	int err = pthread_mutex_unlock(&q->mutex_lock);

	if (err != 0)
	{
		fprintf(stderr, "pthread_mutex_unlock() failed: %s\n", strerror(err));
		abort();
	}
}

static void queue_wait(queue_t *q, pthread_cond_t *cond)
{
	int err = pthread_cond_wait(cond, &q->mutex_lock);

	if (err != 0)
	{
		fprintf(stderr, "pthread_cond_wait() failed: %s\n", strerror(err));
		abort();
	}
}

static void queue_signal(pthread_cond_t *cond)
{
	int err = pthread_cond_signal(cond);

	if (err != 0)
	{
		fprintf(stderr, "pthread_cond_signal() failed: %s\n", strerror(err));
		abort();
	}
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

	err = pthread_mutex_init(&q->mutex_lock, NULL);
	if (err != 0)
	{
		printf("queue_init: pthread_mutex_init() failed: %s\n", strerror(err));
		free(q);
		abort();
	}

	err = pthread_cond_init(&q->not_empty, NULL);
	if (err != 0)
	{
		printf("queue_init: pthread_cond_init(not_empty) failed: %s\n", strerror(err));
		pthread_mutex_destroy(&q->mutex_lock);
		free(q);
	}

	err = pthread_cond_init(&q->not_full, NULL);
	if (err != 0)
	{
		printf("queue_init: pthread_cond_init(not_full) failed: %s\n", strerror(err));
		pthread_cond_destroy(&q->not_empty);
		pthread_mutex_destroy(&q->mutex_lock);
		free(q);
	}

	err = pthread_create(&q->qmonitor_tid, NULL, qmonitor, q);
	if (err)
	{
		printf("queue_init: pthread_create() failed: %s\n", strerror(err));
		pthread_cond_destroy(&q->not_empty);
		pthread_cond_destroy(&q->not_full);
		pthread_mutex_destroy(&q->mutex_lock);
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

	err = pthread_mutex_destroy(&q->mutex_lock);
	if (err != 0)
	{
		printf("queue_destroy: pthread_mutex_destroy() failed: %s\n", strerror(err));
		abort();
	}

	err = pthread_cond_destroy(&q->not_empty);
	if (err != 0)
	{
		printf("queue_destroy: pthread_cond_destroy(not_empty) failed: %s\n", strerror(err));
		abort();
	}

	err = pthread_cond_destroy(&q->not_full);
	if (err != 0)
	{
		printf("queue_destroy: pthread_cond_destroy(not_full) failed: %s\n", strerror(err));
		abort();
	}

	free(q);
}

int queue_add(queue_t *q, int val)
{
	qnode_t *new = malloc(sizeof(qnode_t));
	if (!new)
	{
		printf("Cannot allocate memory for new node\n");
		abort();
	}

	new->val = val;
	new->next = NULL;

	queue_lock(q);

	q->add_attempts++;

	assert(q->count <= q->max_count);

	while (q->count == q->max_count)
	{
		queue_wait(q, &q->not_full);
	}

	if (!q->first)
		q->first = q->last = new;
	else
	{
		q->last->next = new;
		q->last = q->last->next;
	}

	q->count++;
	q->add_count++;

	queue_signal(&q->not_empty);

	queue_unlock(q);

	return 1;
}

int queue_get(queue_t *q, int *val)
{
	queue_lock(q);

	q->get_attempts++;

	assert(q->count >= 0);

	while (q->count == 0)
	{
		queue_wait(q, &q->not_empty);
	}

	qnode_t *tmp = q->first;

	*val = tmp->val;
	q->first = q->first->next;

	if (!q->first)
	{
		q->last = NULL;
	}

	q->count--;
	q->get_count++;

	queue_signal(&q->not_full);

	queue_unlock(q);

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
