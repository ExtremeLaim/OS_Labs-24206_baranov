#include "shutdown_signal.h"
#include "debugger.h"

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define GRACE_PERIOD_SEC 5

static void *signal_thread(void *arg)
{
    shutdown_signal_t *sig = (shutdown_signal_t *)arg;
    int signo;

    if (sigwait(&sig->signals, &signo) != 0)
        _exit(EXIT_FAILURE);

    DBG_LOG("signal", "Received signal %d, stopping", signo);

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

    const struct timespec grace = {.tv_sec = GRACE_PERIOD_SEC};
    int second;
    do
    {
        second = sigtimedwait(&sig->signals, NULL, &grace);
    } while (second < 0 && errno == EINTR);

    static const char message[] = "http-proxy: forced termination\n";
    if (write(STDERR_FILENO, message, sizeof(message) - 1) < 0)
    {
    }

    _exit(EXIT_FAILURE);
}

int shutdown_signal_block(shutdown_signal_t *sig)
{
    sigemptyset(&sig->signals);
    sigaddset(&sig->signals, SIGINT);
    sigaddset(&sig->signals, SIGTERM);
    sigaddset(&sig->signals, SIGPIPE);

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
    if (pipe2(sig->stop_pipe, O_CLOEXEC) < 0)
        return -1;

    const int err = pthread_create(&sig->thread, NULL, signal_thread, sig);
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

int shutdown_signal_request(const shutdown_signal_t *sig)
{
    const int err = pthread_kill(sig->thread, SIGTERM);
    if (err)
    {
        errno = err;
        return -1;
    }

    return 0;
}
