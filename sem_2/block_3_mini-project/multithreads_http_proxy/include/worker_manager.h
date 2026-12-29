#ifndef HTTP_PROXY_WORKERMANAGER_H
#define HTTP_PROXY_WORKERMANAGER_H

#include <pthread.h>
#include <stddef.h>

typedef struct WorkerManager_
{
    pthread_mutex_t lock;
    pthread_cond_t all_done;
    pthread_attr_t attr;

    size_t active;
    int stop_fd;
    int released_fd;
} worker_manager_t;

int worker_manager_init(worker_manager_t *manager, int stop_fd);

int worker_manager_start(worker_manager_t *manager, int client_fd);

/*
 * Block until some worker releases its resources or stop_fd sets.
 *
 * Returns:
 * 1 - if stop_fd was sets
 * 0 - if can retry
 * -1 - if there is no workers or poll has failed
 */
int worker_manager_wait_release(worker_manager_t *manager);

void worker_manager_wait(worker_manager_t *manager);

void worker_manager_destroy(worker_manager_t *manager);

#endif // HTTP_PROXY_WORKERMANAGER_H
