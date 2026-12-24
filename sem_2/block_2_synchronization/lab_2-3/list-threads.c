#include <stdatomic.h>
#include <time.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "list.h"

#define DEFAULT_SIZE 100

enum
{
	INCREASE,
	DECREASE,
	EQUAL
};
#define SCANNERS 3
#define SWAPPERS 3

static atomic_long iterations[SCANNERS];
static atomic_long access_swaps[SWAPPERS];
static atomic_int stop;

static list_t *list;
static int size = DEFAULT_SIZE;

static void *scanner(void *arg)
{
	int id = *(int *)arg;
	static const int order[SCANNERS] = {1, -1, 0};

	long pairs_found = 0;

	while (!atomic_load(&stop))
	{
		atomic_store(&pairs_found, list_count_pairs(list, order[id]));
		atomic_fetch_add(&iterations[id], 1);
	}
	return NULL;
}

static void *swapper(void *arg)
{
	int id = *(int *)arg;
	unsigned seed = (unsigned)time(NULL) ^ (unsigned)syscall(SYS_gettid);

	while (!atomic_load(&stop))
	{
		int ind = rand_r(&seed) % (size - 1);
		if (rand_r(&seed) % 2 && list_swap(list, ind))
			atomic_fetch_add(&access_swaps[id], 1);
	}
	return NULL;
}

static void start(pthread_t *tid, void *(*func)(void *), int *id)
{
	int err = pthread_create(tid, NULL, func, id);
	if (err)
	{
		fprintf(stderr, "pthread_create() failed: %s\n", strerror(err));
		exit(EXIT_FAILURE);
	}
}

static void fill_list(void)
{
	char buf[LIST_STRING_SIZE];
	unsigned seed = (unsigned)time(NULL);

	for (int i = 0; i < size; ++i)
	{
		int len = 1 + rand_r(&seed) % (LIST_STRING_SIZE - 1);
		memset(buf, 'a', len);
		buf[len] = '\0';
		list_push_front(list, buf);
	}
}

static void print_counters(void)
{
	printf("iterations: asc %ld, desc %ld, eq %ld | access_swaps: %ld %ld %ld\n",
		   atomic_load(&iterations[INCREASE]),
		   atomic_load(&iterations[DECREASE]),
		   atomic_load(&iterations[EQUAL]),
		   atomic_load(&access_swaps[0]),
		   atomic_load(&access_swaps[1]),
		   atomic_load(&access_swaps[2]));
}

int main(int argc, char **argv)
{
	int seconds = 0;

	if (argc > 1)
		size = atoi(argv[1]);
	if (argc > 2)
		seconds = atoi(argv[2]);
	if (size < 2 || seconds < 0)
	{
		fprintf(stderr, "usage: %s [size >= 2] [seconds]\n", argv[0]);
		return EXIT_FAILURE;
	}

	list = list_init(size);
	fill_list();

	pthread_t scan_tid[SCANNERS], swap_tid[SWAPPERS];
	int ids[] = {0, 1, 2};

	for (int i = 0; i < SCANNERS; ++i)
		start(&scan_tid[i], scanner, &ids[i]);
	for (int i = 0; i < SWAPPERS; ++i)
		start(&swap_tid[i], swapper, &ids[i]);

	for (int t = 0; seconds == 0 || t < seconds; ++t)
	{
		sleep(1);
		print_counters();
	}

	atomic_store(&stop, 1);
	for (int i = 0; i < SCANNERS; ++i)
		pthread_join(scan_tid[i], NULL);
	for (int i = 0; i < SWAPPERS; ++i)
		pthread_join(swap_tid[i], NULL);

	list_destroy(list);
	return 0;
}
