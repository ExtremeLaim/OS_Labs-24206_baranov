#define _GNU_SOURCE
#include <assert.h>

#include "list.h"

static void check(int err, const char *msg)
{
	if (err)
	{
		fprintf(stderr, "%s failed: %s\n", msg, strerror(err));
		abort();
	}
}

static void read_lock(pthread_rwlock_t *rw)
{
	check(pthread_rwlock_rdlock(rw), "pthread_rwlock_rdlock()");
}

static void write_lock(pthread_rwlock_t *rw)
{
	check(pthread_rwlock_wrlock(rw), "pthread_rwlock_wrlock()");
}

static void unlock(pthread_rwlock_t *rw)
{
	check(pthread_rwlock_unlock(rw), "pthread_rwlock_unlock()");
}

static void node_free(lnode_t *node)
{
	check(
		pthread_rwlock_destroy(&node->rw_lock), "pthread_rwlock_destroy()");

	free(node);
}

list_t *list_init(int max_count)
{
	if (max_count < 0)
		return NULL;

	list_t *l = malloc(sizeof(*l));
	if (!l)
	{
		printf("Cannot allocate memory for a list\n");
		abort();
	}

	l->first = NULL;
	l->max_count = max_count;
	l->count = 0;

	check(
		pthread_rwlock_init(&l->rw_head_lock, NULL), "pthread_rwlock_init(head_lock)");

	check(
		pthread_rwlock_init(&l->rw_stats_lock, NULL), "pthread_rwlock_init(stats_lock)");

	return l;
}

void list_destroy(list_t *l)
{
	if (!l)
		return;

	lnode_t *cur = l->first;

	while (cur)
	{
		lnode_t *next = cur->next;
		node_free(cur);
		cur = next;
	}

	check(
		pthread_rwlock_destroy(&l->rw_head_lock), "pthread_rwlock_destroy(head_lock)");

	check(
		pthread_rwlock_destroy(&l->rw_stats_lock), "pthread_rwlock_destroy(stats_lock)");

	free(l);
}

int list_push_front(list_t *l, const char *val)
{
	if (!l || !val)
		return 0;

	lnode_t *node = malloc(sizeof(*node));
	if (!node)
	{
		printf("Cannot allocate memory for new node\n");
		abort();
	}

	snprintf(node->value, sizeof(node->value), "%s", val);

	check(
		pthread_rwlock_init(&node->rw_lock, NULL), "pthread_rwlock_init(node)");

	write_lock(&l->rw_head_lock);

	write_lock(&l->rw_stats_lock);

	assert(l->count >= 0);
	assert(l->count <= l->max_count);

	int full = l->count >= l->max_count;

	if (!full)
	{
		node->next = l->first;
		l->first = node;

		l->count++;
	}

	unlock(&l->rw_stats_lock);

	unlock(&l->rw_head_lock);

	if (full)
		node_free(node);

	return !full;
}

int list_pop_front(list_t *l)
{
	if (!l)
		return 0;

	write_lock(&l->rw_head_lock);

	lnode_t *node = l->first;

	if (!node)
	{
		unlock(&l->rw_head_lock);
		return 0;
	}

	write_lock(&node->rw_lock);

	l->first = node->next;

	write_lock(&l->rw_stats_lock);
	l->count--;
	unlock(&l->rw_stats_lock);

	unlock(&node->rw_lock);

	unlock(&l->rw_head_lock);

	node_free(node);

	return 1;
}

int list_get_at(list_t *l, int ind, char *buf, size_t size)
{
	if (!l || !buf || size == 0 || ind < 0)
		return 0;

	pthread_rwlock_t *prev_lock = &l->rw_head_lock;

	read_lock(prev_lock);

	lnode_t *cur = l->first;

	for (size_t i = 0; i < ind; ++i)
	{
		if (!cur)
		{
			unlock(prev_lock);
			return 0;
		}

		read_lock(&cur->rw_lock);

		unlock(prev_lock);

		prev_lock = &cur->rw_lock;
		cur = cur->next;
	}

	if (!cur)
	{
		unlock(prev_lock);
		return 0;
	}

	read_lock(&cur->rw_lock);

	unlock(prev_lock);

	snprintf(buf, size, "%s", cur->value);

	unlock(&cur->rw_lock);

	return 1;
}

// prev -> ind (a) -> ind+1 (b) -> ind+2 (c) => prev -> ind+1 (b) -> ind (a) -> ind+2 (c)
int list_swap(list_t *l, int ind)
{
	if (!l || ind < 0)
		return 0;

	pthread_rwlock_t *prev_lock = &l->rw_head_lock;

	write_lock(prev_lock);

	lnode_t *prev = NULL;
	lnode_t *a = l->first;

	for (int i = 0; i < ind; ++i)
	{
		if (!a)
		{
			unlock(prev_lock);
			return 0;
		}

		write_lock(&a->rw_lock);

		unlock(prev_lock);

		prev_lock = &a->rw_lock;
		prev = a;
		a = a->next;
	}

	if (!a)
	{
		unlock(prev_lock);
		return 0;
	}

	write_lock(&a->rw_lock);

	lnode_t *b = a->next;

	if (!b)
	{
		unlock(&a->rw_lock);
		unlock(prev_lock);
		return 0;
	}

	write_lock(&b->rw_lock);

	a->next = b->next;
	b->next = a;

	if (prev)
		prev->next = b;
	else
		l->first = b;

	unlock(&b->rw_lock);
	unlock(&a->rw_lock);
	unlock(prev_lock);

	return 1;
}

long list_count_pairs(list_t *l, int order)
{
	if (!l)
		return 0;

	read_lock(&l->rw_head_lock);

	lnode_t *cur = l->first;

	if (!cur)
	{
		unlock(&l->rw_head_lock);
		return 0;
	}

	read_lock(&cur->rw_lock);

	unlock(&l->rw_head_lock);

	long pairs = 0;

	while (cur->next != NULL)
	{
		lnode_t *next = cur->next;

		read_lock(&next->rw_lock);

		size_t a = strlen(cur->value);
		size_t b = strlen(next->value);

		if ((b > a) - (b < a) == order)
			pairs++;

		unlock(&cur->rw_lock);

		cur = next;
	}

	unlock(&cur->rw_lock);

	return pairs;
}