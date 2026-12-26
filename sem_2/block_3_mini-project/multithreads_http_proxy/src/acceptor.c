#include "acceptor.h"
#include "accept_error.h"

#include <poll.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>

#define ACCEPT_TIMEWAIT_MS 100 // 100 miliseconds

int accept_loop(tcp_server_t *server, int stop_fd)
{
    struct pollfd fds[1] = {
        {.fd = stop_fd, .events = POLLIN},
    };

    for (;;)
    {
        if (poll(fds, 1, 10) < 0) // ВРЕМЕННАЯ хуйня !!!
        {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (fds[0].revents)
            return 0;

        int client_fd = tcp_server_accept(&server);
        if (client_fd < 0)
        {
            const accept_error_t kind = check_accept_error(errno);

            perror("server accept");

            if (kind == ACCEPT_ERROR_FATAL)
                break;

            if (kind == ACCEPT_ERROR_RETRY)
                continue;

            if (poll(fds, 1, ACCEPT_TIMEWAIT_MS) > 0)
            {
                break;
            }

            continue;
        }

        if (worker_start(client_fd) < 0)
        {
            perror("worker_start");
            close(client_fd);
            continue;
        }

        printf("New client connected, fd=%d\n", client_fd);
    }

    return 0;
}