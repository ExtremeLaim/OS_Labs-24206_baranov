#include "acceptor.h"
#include "accept_error.h"
#include "debugger.h"

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <unistd.h>

#define ACCEPT_TIMEWAIT_MS 100 // 100 miliseconds

int accept_loop(tcp_server_t *server, worker_manager_t *manager, int stop_fd)
{
    struct pollfd fds[2] = {
        {.fd = stop_fd, .events = POLLIN},
        {.fd = server->socket_fd, .events = POLLIN},
    };

    for (;;)
    {
        if (worker_manager_acquire(manager) < 0)
            return errno == ECANCELED ? 0 : -1;

        if (poll(fds, 2, -1) < 0)
        {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (fds[0].revents & POLLIN)
            return 0;

        if (fds[0].revents)
        {
            errno = EIO; // the stop pipe is broken
            return -1;
        }

        int client_fd = tcp_server_accept(server);
        if (client_fd < 0)
        {
            const int err = errno;
            const accept_error_t kind = check_accept_error(err);

            // Nothing to accept on a non-blocking socket is not an error
            if (err == EAGAIN || err == EWOULDBLOCK)
                continue;

            perror("server accept");

            if (kind == ACCEPT_ERROR_FATAL)
                return -1;

            if (kind == ACCEPT_ERROR_RETRY)
                continue;

            if (poll(fds, 1, ACCEPT_TIMEWAIT_MS) > 0)
            {
                return 0;
            }

            continue;
        }

        if (worker_manager_start(manager, client_fd) < 0)
        {
            const int err = errno;
            close(client_fd);

            if (err == ECANCELED)
                return 0;

            perror("worker_manager_start");
            continue;
        }

        DBG_LOG("acceptor", "New client connected, fd=%d\n", client_fd);
    }
}