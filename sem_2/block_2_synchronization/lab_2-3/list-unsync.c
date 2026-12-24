#define _GNU_SOURCE
#include <assert.h>

#include "list.h"

list_t *list_init(int max_count)
{
	if (max_count < 0)
		return NULL;

	list_t *l = malloc(sizeof(list_t));
	if (!l)
	{
		printf("Cannot allocate memory for a list\n");
		abort();
	}

	l->first = NULL;
	l->max_count = max_count;
	l->count = 0;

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
		free(cur);
		cur = next;
	}

	free(l);
}

int list_push_front(list_t *l, const char *val)
{
	if (!l)
		return 0;

	assert(l->count >= 0);
	assert(l->count <= l->max_count);

	if (l->count >= l->max_count)
		return 0;

	lnode_t *new = malloc(sizeof(lnode_t));
	if (!new)
	{
		printf("Cannot allocate memory for new node\n");
		abort();
	}

	snprintf(new->value, sizeof(new->value), "%s", val);

	new->next = l->first;
	l->first = new;

	l->count++;

	return 1;
}

int list_pop_front(list_t *l)
{
	if (!l || !l->first)
		return 0;

	assert(l->count >= 0);

	if (l->count == 0)
		return 0;

	lnode_t *tmp = l->first;
	l->first = l->first->next;
	free(tmp);

	l->count--;

	return 1;
}

int list_get_at(list_t *l, int ind, char *buf, size_t size)
{
	if (!l || !l->first)
		return 0;

	assert(l->count >= 0);

	if (l->count == 0)
		return 0;

	if (ind < 0 || ind >= l->count)
		return 0;

	lnode_t *cur = l->first;
	for (size_t i = 0; i < ind; ++i)
	{
		cur = cur->next;
		if (!cur)
			return 0;
	}

	snprintf(buf, size, "%s", cur->value);

	return 1;
}
