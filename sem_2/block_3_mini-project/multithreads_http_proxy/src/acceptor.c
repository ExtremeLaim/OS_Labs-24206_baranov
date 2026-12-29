#include "acceptor.h"
#include "accept_error.h"
#include "debugger.h"

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <unistd.h>

int accept_loop(tcp_server_t *server, worker_manager_t *manager, int stop_fd)
{
    struct pollfd fds[2] = {
        {.fd = stop_fd, .events = POLLIN},
        {.fd = server->socket_fd, .events = POLLIN},
    };

    for (;;)
    {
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
            errno = EIO;
            return -1;
        }

        int client_fd = tcp_server_accept(server);
        if (client_fd < 0)
        {
            const int err = errno;
            const accept_error_t kind = check_accept_error(err);

            if (err == EAGAIN || err == EWOULDBLOCK)
                continue;

            perror("server accept");

            if (kind == ACCEPT_ERROR_FATAL)
                return -1;

            if (kind == ACCEPT_ERROR_RETRY)
                continue;

            const int released = worker_manager_wait_release(manager);
            if (released == 1)
                return 0;

            if (released < 0)
            {
                errno = err;
                return -1;
            }

            continue;
        }

        if (worker_manager_start(manager, client_fd) < 0)
        {
            perror("worker_manager_start");
            close(client_fd);
            continue;
        }

        DBG_LOG("acceptor", "New client connected, fd=%d", client_fd);
    }
}