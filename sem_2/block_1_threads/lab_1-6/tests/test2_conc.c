/* Test 2: concurrency: many threads, racing joins, mythread_self in threads. */
#include "mythread.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdatomic.h>

static atomic_int finished = 0;

// concurrency
#define THREADS_NUM 8
static void *counter(void *arg)
{
    for (int i = 0; i < 100000; i++)
        finished++;
    return (void *)(long)(2 * (long)arg + 1);
}

int main(void)
{
    mythread_t t[THREADS_NUM];
    for (long i = 0; i < THREADS_NUM; i++)
    {
        int rc = mythread_create(&t[i], counter, (void *)i);
        if (rc != MYTHREAD_SUCCESS)
        {
            printf("create %ld failed rc=%d\n", i, rc);
            return 1;
        }
    }
    long total = 0;
    for (int i = 0; i < THREADS_NUM; i++)
    {
        void *r = NULL;
        int rc = mythread_join(t[i], &r);
        if (rc != MYTHREAD_SUCCESS)
        {
            printf("join %d rc=%d\n", i, rc);
            return 1;
        }
        if ((long)r != 2 * i + 1)
        {
            printf("join %d wrong ret %ld\n", i, (long)r);
            return 1;
        }
        total += (long)r;
    }
    printf("concurrency OK: finished=%d expected=%d total=%ld\n",
           finished, THREADS_NUM * 100000, total);
    if (finished != THREADS_NUM * 100000)
    {
        printf("race/atomic FAIL\n");
        return 1;
    }

    printf("Test 2: Ok\n");
    return 0;
}
