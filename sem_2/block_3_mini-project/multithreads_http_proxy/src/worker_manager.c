#include "worker_manager.h"
#include "worker.h"
#include "mutex_wrap.h"

#include <errno.h>
#include <poll.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/eventfd.h>
#include <unistd.h>

#define WORKER_STACK_SIZE (256 * 1024) // 256 KB

typedef struct WorkerArg_
{
    worker_manager_t *manager;
    int client_fd;
} worker_arg_t;

static void *client_thread(void *arg)
{
    const worker_arg_t task = *(worker_arg_t *)arg;
    worker_manager_t *manager = task.manager;
    free(arg);

    (void)worker_serve(task.client_fd, manager->stop_fd);
    close(task.client_fd);

    wrapped_mutex_lock(&manager->lock);

    const uint64_t one = 1;
    while (write(manager->released_fd, &one, sizeof(one)) < 0 && errno == EINTR)
    {
    }

    if (--manager->active == 0)
        wrapped_cond_signal(&manager->all_done);

    wrapped_mutex_unlock(&manager->lock);

    return NULL;
}

int worker_manager_init(worker_manager_t *manager, const int stop_fd)
{
    manager->released_fd = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
    if (manager->released_fd < 0)
        return -1;

    int err = pthread_attr_init(&manager->attr);
    if (err)
        goto FAIL;

    err = pthread_attr_setdetachstate(&manager->attr, PTHREAD_CREATE_DETACHED);
    if (err)
        goto FAIL_ATTR;
    err = pthread_attr_setstacksize(&manager->attr, WORKER_STACK_SIZE);
    if (err)
        goto FAIL_ATTR;

    manager->active = 0;
    manager->stop_fd = stop_fd;

    wrapped_mutex_init(&manager->lock);
    wrapped_cond_init(&manager->all_done);

    return 0;

FAIL_ATTR:
    pthread_attr_destroy(&manager->attr);
FAIL:
    close(manager->released_fd);
    errno = err;
    return -1;
}

int worker_manager_start(worker_manager_t *manager, const int client_fd)
{
    worker_arg_t *arg = malloc(sizeof(*arg));
    if (!arg)
        return -1;

    *arg = (worker_arg_t){manager, client_fd};

    wrapped_mutex_lock(&manager->lock);

    pthread_t thread;
    const int err = pthread_create(&thread, &manager->attr, client_thread, arg);
    if (!err)
        ++manager->active;

    wrapped_mutex_unlock(&manager->lock);

    if (err)
    {
        free(arg);
        errno = err;
        return -1;
    }

    return 0;
}

int worker_manager_wait_release(worker_manager_t *manager)
{
    struct pollfd fds[2] = {
        {.fd = manager->stop_fd, .events = POLLIN},
        {.fd = manager->released_fd, .events = POLLIN},
    };

    wrapped_mutex_lock(&manager->lock);
    const size_t active = manager->active;
    wrapped_mutex_unlock(&manager->lock);

    if (poll(fds, 2, active ? -1 : 0) < 0)
        return errno == EINTR ? 0 : -1;

    if (fds[0].revents)
        return 1;

    uint64_t count;
    if (read(manager->released_fd, &count, sizeof(count)) == sizeof(count))
        return 0;

    return -1;
}

void worker_manager_wait(worker_manager_t *manager)
{
    wrapped_mutex_lock(&manager->lock);

    while (manager->active > 0)
        wrapped_cond_wait(&manager->all_done, &manager->lock);

    wrapped_mutex_unlock(&manager->lock);
}

void worker_manager_destroy(worker_manager_t *manager)
{
    worker_manager_wait(manager);

    wrapped_cond_destroy(&manager->all_done);
    wrapped_mutex_destroy(&manager->lock);
    pthread_attr_destroy(&manager->attr);
    close(manager->released_fd);
}
