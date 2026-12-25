#include "worker.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <errno.h>

#define CLIENT_BUF_SIZE 4096

typedef struct ClientTask_
{
    int client_fd;
} client_task_t;

static int handle_client(const int client_fd)
{
    char buf[CLIENT_BUF_SIZE];
    for (;;)
    {
        ssize_t rem = recv(client_fd, buf, sizeof(buf), 0);

        if (rem == 0)
            break;

        if (rem < 0)
        {
            if (errno == EINTR)
                continue;

            return -1;
        }
    }

    return 0;
}

static void *client_thread(void *arg)
{
    client_task_t *client_data = (client_task_t *)arg;
    int client_fd = client_data->client_fd;
    free(client_data);

    if (handle_client(client_fd) < 0)
    {
        perror("handle_client");
    }

    close(client_fd); // quiet error!!!

    return NULL;
}

int worker_start(const int client_fd)
{
    int err;

    if (client_fd < 0)
    {
        err = EINVAL;
        goto FAIL;
    }

    client_task_t *client_data = (client_task_t *)malloc(sizeof(client_task_t));
    if (!client_data)
    {
        err = ENOMEM;
        goto FAIL;
    }

    client_data->client_fd = client_fd;

    pthread_attr_t attr;
    err = pthread_attr_init(&attr);
    if (err)
        goto FAIL_INIT;

    err = pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    if (err)
        goto FAIL_DETACH;

    pthread_t client_worker;
    err = pthread_create(&client_worker, &attr, client_thread, (void *)client_data);
    if (err)
        goto FAIL_DETACH;

    pthread_attr_destroy(&attr);
    return 0;

FAIL_DETACH:
    pthread_attr_destroy(&attr);
FAIL_INIT:
    free(client_data);
FAIL:
    errno = err;
    return -1;
}