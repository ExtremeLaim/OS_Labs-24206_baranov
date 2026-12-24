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

static void lock(pthread_mutex_t *m)
{
	check(pthread_mutex_lock(m), "pthread_mutex_lock()");
}

static void unlock(pthread_mutex_t *m)
{
	check(pthread_mutex_unlock(m), "pthread_mutex_unlock()");
}

static void node_free(lnode_t *node)
{
	check(pthread_mutex_destroy(&node->lock), "pthread_mutex_destroy()");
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

	l->max_count = max_count;
	l->first = NULL;
	l->count = 0;

	check(pthread_mutex_init(&l->head_lock, NULL), "pthread_mutex_init(head_lock)");
	check(pthread_mutex_init(&l->stats_lock, NULL), "pthread_mutex_init(stats_lock)");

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

	check(pthread_mutex_destroy(&l->head_lock), "pthread_mutex_destroy(head_lock)");
	check(pthread_mutex_destroy(&l->stats_lock), "pthread_mutex_destroy(stats_lock)");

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
	check(pthread_mutex_init(&node->lock, NULL), "pthread_mutex_init()");

	lock(&l->head_lock);

	// if (l->count >= l->max_count)
	// {
	// 	node_free(node);
	// 	return 0;
	// }

	lock(&l->stats_lock);

	assert(l->count >= 0);
	assert(l->count <= l->max_count);

	int full = l->count >= l->max_count;

	if (!full)
	{
		node->next = l->first;
		l->first = node;
	}

	if (!full)
	{
		l->count++;
	}

	unlock(&l->stats_lock);

	unlock(&l->head_lock);

	if (full)
		node_free(node);

	return !full;
}

int list_pop_front(list_t *l)
{
	if (!l)
		return 0;

	lock(&l->head_lock);

	lnode_t *node = l->first;
	if (!node)
	{
		unlock(&l->head_lock);
		return 0;
	}

	lock(&node->lock);

	l->first = node->next;

	lock(&l->stats_lock);
	l->count--;
	unlock(&l->stats_lock);

	unlock(&node->lock);

	unlock(&l->head_lock);

	node_free(node);

	return 1;
}

int list_get_at(list_t *l, int ind, char *buf, size_t size)
{
	if (!l || !buf || size == 0 || ind < 0)
		return 0;

	pthread_mutex_t *prev_lock = &l->head_lock;
	lock(prev_lock);

	lnode_t *cur = l->first;

	for (size_t i = 0; i < ind; ++i)
	{
		if (!cur)
		{
			unlock(prev_lock);
			return 0;
		}

		lock(&cur->lock);
		unlock(prev_lock);
		prev_lock = &cur->lock;
		cur = cur->next;
	}

	if (!cur)
	{
		unlock(prev_lock);
		return 0;
	}

	lock(&cur->lock);
	unlock(prev_lock);

	snprintf(buf, size, "%s", cur->value);

	unlock(&cur->lock);

	return 1;
}

// prev -> ind (a) -> ind+1 (b) -> ind+2 (c); => prev -> ind+1 (b) -> ind (a) -> ind+2 (c)
int list_swap(list_t *l, int ind)
{
	if (!l || ind < 0)
		return 0;

	pthread_mutex_t *prev_lock = &l->head_lock;
	lock(prev_lock);

	lnode_t *prev = NULL;
	lnode_t *a = l->first;

	for (int i = 0; i < ind; ++i)
	{
		if (!a)
		{
			unlock(prev_lock);
			return 0;
		}
		lock(&a->lock);
		unlock(prev_lock);
		prev_lock = &a->lock;
		prev = a;
		a = a->next;
	}

	if (!a)
	{
		unlock(prev_lock);
		return 0;
	}

	lock(&a->lock);

	lnode_t *b = a->next;
	if (!b)
	{
		unlock(&a->lock);
		unlock(prev_lock);
		return 0;
	}
	lock(&b->lock);

	a->next = b->next;
	b->next = a;
	if (prev)
		prev->next = b;
	else
		l->first = b;

	unlock(&b->lock);
	unlock(&a->lock);
	unlock(prev_lock);

	return 1;
}

long list_count_pairs(list_t *l, int order)
{
	if (!l)
		return 0;

	lock(&l->head_lock);

	lnode_t *cur = l->first;
	if (!cur)
	{
		unlock(&l->head_lock);
		return 0;
	}

	lock(&cur->lock);

	unlock(&l->head_lock);

	long pairs = 0;

	while (cur->next != NULL)
	{
		lnode_t *next = cur->next;

		lock(&next->lock);

		size_t a = strlen(cur->value);
		size_t b = strlen(next->value);

		if ((b > a) - (b < a) == order)
			pairs++;

		unlock(&cur->lock);
		cur = next;
	}

	unlock(&cur->lock);

	return pairs;
}
