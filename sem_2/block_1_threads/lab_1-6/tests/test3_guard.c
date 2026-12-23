/* Test 3: guard-page. */
#define _GNU_SOURCE
#include "mythread.h"
#include <stdio.h>
#include <string.h>

static int recursion(int depth)
{
    volatile char pad[4096];
    memset((void *)pad, depth & 0xff, sizeof pad);
    int r = recursion(depth + 1);

    return r + (int)pad[depth & 0xff]; // dead code
}

static void *grow(void *arg)
{
    printf("grow thread: expect SIGSEGV in guard page\n");
    fflush(stdout);
    recursion(0);

    return arg;
}

int main(void)
{
    mythread_t g;
    int rc = mythread_create(&g, grow, NULL);
    if (rc != MYTHREAD_SUCCESS)
    {
        printf("create rc=%d\n", rc);
        return 1;
    }
    void *r;
    rc = mythread_join(g, &r);
    printf("join rc=%d (thread killed by SIGSEGV, ESRCH expected)\n", rc);
    return 0;
}
