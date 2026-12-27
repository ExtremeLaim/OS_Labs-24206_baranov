#ifndef HTTP_PROXY_WORKERMANAGER_H
#define HTTP_PROXY_WORKERMANAGER_H

#include <pthread.h>
#include <stddef.h>

typedef enum WorkerState_
{
    WORKER_FREE, // after join or before create
    WORKER_RUNNING,
    WORKER_DONE // after exit, before join
} worker_state_t;

struct WorkerManager_;

typedef struct WorkerSlot_
{
    struct WorkerManager_ *manager;
    pthread_t thread;
    int client_fd;
    worker_state_t state;
} worker_slot_t;

typedef struct WorkerManager_
{
    pthread_mutex_t lock;
    pthread_cond_t slot_released;

    worker_slot_t *slots;
    size_t max_workers;

    int stopping;
    int stop_fd;
} worker_manager_t;

int worker_manager_init(worker_manager_t *manager, size_t max_workers);

int worker_manager_acquire(worker_manager_t *manager);

int worker_manager_start(worker_manager_t *manager, int client_fd);

int worker_manager_shutdown(worker_manager_t *manager);

void worker_manager_wait(worker_manager_t *manager);

void worker_manager_destroy(worker_manager_t *manager);

#endif // HTTP_PROXY_WORKERMANAGER_H