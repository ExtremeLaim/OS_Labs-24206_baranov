#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdarg.h>

#include "mythread.h"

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

typedef struct Data
{
    int number;
    char *text;
} data_t;

void *thread(void *arg)
{
    data_t *d = (data_t *)arg;

    say("thread [%d, %d, %d] thread with id=%d, number = %d, text=%s\n", getpid(), getppid(), gettid(), (mythread_self() == NULL) ? 0 : mythread_self(), d->number, d->text);

    return NULL;
}

int main(void)
{
    data_t data;
    data.number = 42;
    data.text = "Hello from thread";

    say("main [%d, %d, %d] thread with id=%d, number = %d, text=%s\n", getpid(), getppid(), gettid(), mythread_self(), data.number, data.text);

    mythread_t tid;
    int err = mythread_create(&tid, thread, &data);
    if (err != 0)
    {
        say("main [%d, %d, %d] pthread_create() error: %s\n", getpid(), getppid(), gettid(), mythread_strerror(err));
        return EXIT_FAILURE;
    }

    mythread_join(tid, NULL);

    return EXIT_SUCCESS;
}
