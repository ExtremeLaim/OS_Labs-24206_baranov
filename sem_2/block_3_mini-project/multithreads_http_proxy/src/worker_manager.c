#include "worker_manager.h"
#include "worker.h"
#include "debugger.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static void *client_thread(void *arg)
{
    worker_slot_t *slot = arg;
    worker_manager_t *manager = slot->manager;

    (void)worker_serve(slot->client_fd, manager->stop_fd);

    pthread_mutex_lock(&manager->lock);
    close(slot->client_fd); // похуй
    slot->client_fd = -1;
    slot->state = WORKER_DONE;
    pthread_cond_broadcast(&manager->slot_released);
    pthread_mutex_unlock(&manager->lock);

    return NULL;
}

static int join_slot(worker_slot_t *slot)
{
    int err = pthread_join(slot->thread, NULL);
    if (err)
    {
        errno = err;
        return -1;
    }

    slot->state = WORKER_FREE;

    return 0;
}

static worker_slot_t *find_free_slot(worker_manager_t *manager)
{
    worker_slot_t *free_slot = NULL;

    for (size_t i = 0; i < manager->max_workers; ++i)
    {
        worker_slot_t *slot = &manager->slots[i];

        if (slot->state == WORKER_DONE)
            if (join_slot(slot) < 0)
            {
                perror("pthread_join");
                continue;
            }

        if (slot->state == WORKER_FREE && !free_slot)
            free_slot = slot;
    }

    return free_slot;
}

int worker_manager_init(worker_manager_t *manager, size_t max_workers)
{
    if (!manager || max_workers == 0)
    {
        errno = EINVAL;
        return -1;
    }

    manager->slots = calloc(max_workers, sizeof(*manager->slots));
    if (!manager->slots)
        return -1;

    for (size_t i = 0; i < max_workers; ++i)
    {
        manager->slots[i].manager = manager;
        manager->slots[i].client_fd = -1;
        manager->slots[i].state = WORKER_FREE;
    }

    manager->max_workers = max_workers;
    manager->stopping = 0;
    manager->stop_fd = -1;

    int err = pthread_mutex_init(&manager->lock, NULL);
    if (err)
        goto FAIL_MUTEX;

    err = pthread_cond_init(&manager->slot_released, NULL);
    if (err)
        goto FAIL_COND;

    return 0;

FAIL_COND:
    pthread_mutex_destroy(&manager->lock);
FAIL_MUTEX:
    free(manager->slots);
    manager->slots = NULL;
    errno = err;
    return -1;
}

int worker_manager_acquire(worker_manager_t *manager)
{
    if (!manager)
    {
        errno = EINVAL;
        return -1;
    }

    pthread_mutex_lock(&manager->lock);

    if (!manager->stopping && !find_free_slot(manager))
        DBG_WARN("manager", "All %zu workers are busy, new clients wait in the pending", manager->max_workers);

    while (!manager->stopping && !find_free_slot(manager))
        pthread_cond_wait(&manager->slot_released, &manager->lock);

    const int stopping = manager->stopping;

    pthread_mutex_unlock(&manager->lock);

    if (stopping)
    {
        errno = ECANCELED;
        return -1;
    }

    return 0;
}

int worker_manager_start(worker_manager_t *manager, int client_fd)
{
    if (!manager || client_fd < 0)
    {
        errno = EINVAL;
        return -1;
    }

    int err = 0;

    pthread_mutex_lock(&manager->lock);

    worker_slot_t *slot = NULL;

    if (manager->stopping)
        err = ECANCELED;
    else if (!(slot = find_free_slot(manager)))
        err = EAGAIN;

    if (!err)
    {
        slot->client_fd = client_fd;

        err = pthread_create(&slot->thread, NULL, client_thread, slot);
        if (err)
            slot->client_fd = -1;
        else
            slot->state = WORKER_RUNNING;
    }

    pthread_mutex_unlock(&manager->lock);

    if (err)
    {
        errno = err;
        return -1;
    }

    return 0;
}

int worker_manager_shutdown(worker_manager_t *manager)
{
    if (!manager)
    {
        errno = EINVAL;
        return -1;
    }

    int first_error = 0;

    pthread_mutex_lock(&manager->lock);

    const int first_call = !manager->stopping;
    size_t interrupted = 0;

    manager->stopping = 1;

    for (size_t i = 0; i < manager->max_workers; ++i)
    {
        worker_slot_t *slot = &manager->slots[i];

        if (slot->state != WORKER_RUNNING)
            continue;

        ++interrupted;

        if (shutdown(slot->client_fd, SHUT_RD) < 0 && errno != ENOTCONN && !first_error)
            first_error = errno;
    }

    pthread_cond_broadcast(&manager->slot_released);
    pthread_mutex_unlock(&manager->lock);

    if (first_call)
        DBG_LOG("manager", "Interrupting %zu active connection(s)", interrupted);

    if (first_error)
    {
        errno = first_error;
        return -1;
    }

    return 0;
}

void worker_manager_wait(worker_manager_t *manager)
{
    if (!manager)
    {
        errno = EINVAL;
        return;
    }

    pthread_mutex_lock(&manager->lock);

    for (size_t i = 0; i < manager->max_workers; ++i)
    {
        worker_slot_t *slot = &manager->slots[i];

        while (slot->state == WORKER_RUNNING)
            pthread_cond_wait(&manager->slot_released, &manager->lock);

        if (slot->state == WORKER_DONE)
            if (join_slot(slot) < 0)
                perror("pthread_join");
    }

    pthread_mutex_unlock(&manager->lock);
}

void worker_manager_destroy(worker_manager_t *manager)
{
    if (!manager || !manager->slots)
        return;

    pthread_cond_destroy(&manager->slot_released);
    pthread_mutex_destroy(&manager->lock);
    free(manager->slots);
    manager->slots = NULL;
}