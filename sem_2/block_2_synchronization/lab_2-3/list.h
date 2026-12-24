#ifndef __MY_LIST_H__
#define __MY_LIST_H__

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>
#include <pthread.h>

#define LIST_STRING_SIZE 100

typedef struct _ListNode
{
	char value[LIST_STRING_SIZE];
	struct _ListNode *next;
	pthread_mutex_t lock;
	pthread_spinlock_t spin_lock;
	pthread_rwlock_t rw_lock;
} lnode_t;

typedef struct _List
{
	lnode_t *first;
	pthread_mutex_t head_lock;
	pthread_spinlock_t spin_head_lock;
	pthread_rwlock_t rw_head_lock;

	pthread_mutex_t stats_lock;
	pthread_spinlock_t spin_stats_lock;
	pthread_rwlock_t rw_stats_lock;

	int max_count;
	int count;
} list_t;

list_t *list_init(int max_count);

void list_destroy(list_t *l);

int list_push_front(list_t *l, const char *val);

int list_pop_front(list_t *l);

int list_get_at(list_t *l, int ind, char *buf, size_t size);

int list_swap(list_t *l, int ind);

long list_count_pairs(list_t *l, int order);

#endif /* __MY_LIST_H__ */
