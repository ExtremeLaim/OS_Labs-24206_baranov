#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdarg.h>

#include "mythread.h"

#define THREAD_COUNT 5

static void say(const char *fmt, ...)
{
	char buf[256];
	va_list ap;
	va_start(ap, fmt);
	int n = vsnprintf(buf, sizeof buf, fmt, ap);
	va_end(ap);
	if (n < 0)
		return;
	if (n >= (int)sizeof buf)
		n = (int)sizeof buf - 1;
	write(STDOUT_FILENO, buf, (size_t)n);
}

void *thread(void *arg)
{
	(void)arg;
	say("mythread [%d %d %d]: Hello from thread!\n", getpid(), getppid(), gettid());
	return NULL;
}

int main()
{
	mythread_t tid[THREAD_COUNT];
	int err;

	say("main [%d %d %d]: Hello from main!\n", getpid(), getppid(), gettid());

	for (int i = 0; i < THREAD_COUNT; i++)
	{
		err = mythread_create(&(tid[i]), thread, NULL);
		if (err)
		{
			say("main: mythread_create() failed: %s\n", mythread_strerror(err));
			return -1;
		}
	}

	sleep(3);

	return 0;
}
