#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <poll.h>

#include "server.h"
#include "worker.h"
#include "accept_error.h"
#include "cli.h"
#include "shutdown_signal.h"

#define ACCEPT_TIMEWAIT_MS 100 // 100 miliseconds

int main(int argc, char *argv[])
{
    server_config_t serv_config;
    if (config_parse(&serv_config, argc, argv) < 0)
    {
        perror("config_parse");
        return EXIT_FAILURE;
    }

    shutdown_signal_t sig;
    if (shutdown_signal_block(&sig) < 0)
    {
        perror("shutdown_signal_block");
        return EXIT_FAILURE;
    }

    tcp_server_t server;

    if (tcp_server_init(&server, serv_config.port, serv_config.max_pconn) < 0)
    {
        perror("tcp_server_init");
        return EXIT_FAILURE;
    }

    if (tcp_server_start(&server) < 0)
    {
        perror("tcp_server_start");
        return EXIT_FAILURE;
    }

    if (shutdown_signal_start(&sig) < 0)
    {
        perror("shutdown_signal_start");
        return EXIT_FAILURE;
    }

    printf("Server listening on port %u\n (max workers: %zu)", (unsigned)serv_config.port, serv_config.max_workers);

    struct pollfd fds[1] = {
        {.fd = shutdown_signal_read_fd(&sig), .events = POLLIN},
    };

    while (1)
    {
        if (poll(fds, 1, 10) < 0) // ВРЕМЕННАЯ хуйня !!!
        {
            if (errno == EINTR)
                continue;

            perror("poll");
            return EXIT_FAILURE;
        }

        int client_fd = tcp_server_accept(&server);
        if (client_fd < 0)
        {
            int err = errno;
            const accept_error_t kind = check_accept_error(errno);

            perror("server accept");

            if (kind == ACCEPT_ERROR_FATAL)
                break;

            if (kind == ACCEPT_ERROR_RETRY)
                continue;

            if (poll(fds, 1, ACCEPT_TIMEWAIT_MS) > 0)
            {
                perror("poll server accept");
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

    tcp_server_stop(&server);
    shutdown_signal_stop(&sig);

    return EXIT_SUCCESS;
}
