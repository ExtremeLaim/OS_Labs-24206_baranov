#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

#include "debugger.h"

void cleanup_free(void *arg)
{
    free(arg);
    const char msg[] = "cleanup: memory freed\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);
}

void *my_thread(void *arg)
{
    (void)arg;

    char *str = malloc(strlen("hello world") + 1);
    if (!str)
    {
        perror("malloc");
        return NULL;
    }
    strcpy(str, "hello world");

    pthread_cleanup_push(cleanup_free, str);

    while (1)
    {
        printf("%s\n", str);
        fflush(stdout);
        pthread_testcancel();
    }

    pthread_cleanup_pop(0);
    return NULL;
}

int main(void)
{
    DBG_LOG("main", getpid(), getppid(), gettid(), "Hello from main!");

    pthread_t tid;
    pthread_create(&tid, NULL, my_thread, NULL);

    sleep(3);
    pthread_cancel(tid);
    DBG_LOG("main", getpid(), getppid(), gettid(), "cancel request sent");

    void *res;
    pthread_join(tid, &res);

    if (res == PTHREAD_CANCELED)
    {
        printf("main: thread was canceled\n");
    }

    return EXIT_SUCCESS;
}
