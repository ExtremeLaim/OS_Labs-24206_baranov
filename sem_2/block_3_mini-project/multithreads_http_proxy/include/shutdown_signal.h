#ifndef HTTP_PROXY_SHUTDOWNSIGNAL_H
#define HTTP_PROXY_SHUTDOWNSIGNAL_H

#include <pthread.h>
#include <signal.h>

typedef struct ShutdownSignal_
{
    sigset_t signals;
    pthread_t thread;
    int stop_pipe[2];
} shutdown_signal_t;

int shutdown_signal_block(shutdown_signal_t *sig);

int shutdown_signal_start(shutdown_signal_t *sig);

int shutdown_signal_read_fd(const shutdown_signal_t *sig);

int shutdown_signal_request(const shutdown_signal_t *sig);

#endif // HTTP_PROXY_SHUTDOWNSIGNAL_H
