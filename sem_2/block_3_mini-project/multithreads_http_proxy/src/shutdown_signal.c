#include "shutdown_signal.h"
#include "debugger.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void *signal_thread(void *arg)
{
    shutdown_signal_t *sig = arg;
    int signo;

    int err = sigwait(&sig->signals, &signo);
    if (err)
    {
        errno = err;
        perror("sigwait");
    }

    else
    {
        DBG_LOG("signal", "Received signal %d, stopping", signo);
    }

    const char byte = 0;
    for (;;)
    {
        if (write(sig->stop_pipe[1], &byte, 1) < 0)
        {
            if (errno == EINTR)
                continue;
        }
        break;
    }

    if (worker_manager_shutdown(sig->manager) < 0)
        perror("worker_manager_shutdown");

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

int shutdown_signal_start(shutdown_signal_t *sig, worker_manager_t *manager)
{
    if (!sig)
    {
        errno = EINVAL;
        return -1;
    }

    if (pipe2(sig->stop_pipe, O_CLOEXEC) < 0)
        return -1;

    sig->manager = manager;

    int err = pthread_create(&sig->thread, NULL, signal_thread, sig);
    if (err)
    {
        shutdown_signal_destroy(sig);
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

int shutdown_signal_stop(shutdown_signal_t *sig)
{
    int err;
    if (!sig)
    {
        err = EINVAL;
        goto FAIL;
    }

    err = pthread_kill(sig->thread, SIGTERM);
    if (err == 0 || err == ESRCH)
        err = pthread_join(sig->thread, NULL);

    if (err)
        goto FAIL;

    return 0;

FAIL:
    errno = err;
    return -1;
}

void shutdown_signal_destroy(shutdown_signal_t *sig)
{
    if (!sig)
        return;

    close(sig->stop_pipe[0]);
    close(sig->stop_pipe[1]);
}