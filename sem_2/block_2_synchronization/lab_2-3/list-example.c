#include <stdatomic.h>
#include <time.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "list.h"

#define DEFAULT_SIZE 100

static void fill_list(list_t *list)
{
	char buf[LIST_STRING_SIZE];
	unsigned seed = (unsigned)time(NULL);

	for (int i = 0; i < DEFAULT_SIZE; ++i)
	{
		int len = 1 + rand_r(&seed) % (LIST_STRING_SIZE - 1);
		memset(buf, 'a', len);
		buf[len] = '\0';
		list_push_front(list, buf);
	}
}

int main(int argc, char **argv)
{
	list_t *list = list_init(DEFAULT_SIZE);
	fill_list(list);

	list_destroy(list);
	return 0;
}
