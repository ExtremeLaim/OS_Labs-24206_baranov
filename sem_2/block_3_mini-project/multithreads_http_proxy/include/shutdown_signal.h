#ifndef HTTP_PROXY_SHUTDOWNSIGNAL_H
#define HTTP_PROXY_SHUTDOWNSIGNAL_H

#include "worker_manager.h"

#include <pthread.h>
#include <signal.h>

typedef struct ShutdownSignal_
{
    sigset_t signals;
    pthread_t thread;
    worker_manager_t *manager;
    int stop_pipe[2];
} shutdown_signal_t;

int shutdown_signal_block(shutdown_signal_t *sig);

int shutdown_signal_start(shutdown_signal_t *sig, worker_manager_t *manager);

int shutdown_signal_read_fd(const shutdown_signal_t *sig);

int shutdown_signal_stop(shutdown_signal_t *sig);

void shutdown_signal_destroy(shutdown_signal_t *sig);

#endif // HTTP_PROXY_SHUTDOWNSIGNAL_H