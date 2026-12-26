#include "shutdown_signal.h"

#include <stdio.h>
#include <errno.h>

static void *signal_thread(void *arg)
{
    shutdown_signal_t *sig = arg;

    int err = sigwait(&sig->signals, NULL);
    if (err)
    {
        fprintf(stderr, "sigwait: %s\n", strerror(err));
    }

    const char byte = 0;
    for (;;)
    {
        if (write(sig->stop_pipe[1], &byte, 1) < 0)
        {
            if (errno == EINTR)
                continue;

            break;
        }
    }

    return NULL;
}

int shutdown_signal_block(shutdown_signal_t *sig)
{
    if (!sig)
    {
        errno = EINVAL;
        return -1;
    }

    sigemptyset(&sig->signals);
    sigaddset(&sig->signals, SIGINT);
    sigaddset(&sig->signals, SIGTERM);

    const int err = pthread_sigmask(SIG_BLOCK, &sig->signals, NULL);
    if (err)
    {
        errno = err;
        return -1;
    }

    return 0;
}

int shutdown_signal_start(shutdown_signal_t *sig)
{
    if (!sig)
    {
        errno = EINVAL;
        return -1;
    }

    if (pipe(sig->stop_pipe) < 0)
        return -1;

    int err = pthread_create(&sig->thread, NULL, signal_thread, sig);
    if (err)
    {
        close(sig->stop_pipe[0]);
        close(sig->stop_pipe[1]);
        errno = err;
        return -1;
    }

    return 0;
}

int shutdown_signal_read_fd(const shutdown_signal_t *sig)
{
    if (!sig)
    {
        errno = EINVAL;
        return -1;
    }

    return sig->stop_pipe[0];
}

void shutdown_signal_stop(shutdown_signal_t *sig)
{
    int err;
    if (!sig)
    {
        err = EINVAL;
        goto FAIL;
    }

    err = pthread_kill(&sig->thread, SIGTERM);
    if (err)
    {
        goto FAIL;
    }

    err = pthread_join(&sig->thread, NULL);
    if (err)
    {
        close(sig->stop_pipe[0]);
        close(sig->stop_pipe[1]);
        goto FAIL;
    }

    close(sig->stop_pipe[0]);
    close(sig->stop_pipe[1]);

FAIL:
    errno = err;
    return -1;
}