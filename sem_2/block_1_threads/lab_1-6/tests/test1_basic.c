/* Test 1: basic: single create + join, return val. */
#include "mythread.h"
#include <stdio.h>
#include <assert.h>

static int shared_counter = 0;

static void *worker(void *arg)
{
    long n = (long)arg;
    shared_counter++;
    printf("worker: arg=%ld, self=%p\n", n, (void *)mythread_self());
    return (void *)(n * 2);
}

int main(void)
{
    mythread_t t;
    int rc = mythread_create(&t, worker, (void *)21);
    printf("create rc=%d (%s)\n", rc, mythread_strerror(rc));
    assert(rc == MYTHREAD_SUCCESS);

    void *ret = NULL;
    rc = mythread_join(t, &ret);
    printf("join rc=%d, ret=%ld, counter=%d\n", rc, (long)ret, shared_counter);
    assert(rc == MYTHREAD_SUCCESS);
    assert((long)ret == 42);
    assert(shared_counter == 1);

    printf("self in main = %p (expected NULL)\n", (void *)mythread_self());
    assert(mythread_self() == NULL);
    printf("Test 1: Ok\n");
    return 0;
}
