#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>

#include "server.h"
#include "worker.h"
#include "accept_error.h"
#include "cli.h"

#define SERVER_PORT 8080
#define SERVER_MAXPENDINGCONN 100
#define MIN_PORTNUMBER 1
#define MAX_PORTNUMBER 65535
#define MAX_CONNECTIONS 32

static volatile sig_atomic_t shutdown_req = 0;

static void handle_signal(int signo)
{
    (void)signo;
    shutdown_req = 1;
}

int main(int argc, char *argv[])
{
    server_config_t serv_config;
    if (config_parse(&serv_config, argc, argv) < 0)
        return EXIT_FAILURE;

    struct sigaction sa = {0};

    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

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

    printf("Server listening on port %d\n", serv_config.port);

    while (1)
    {
        int client_fd = tcp_server_accept(&server);
        if (client_fd < 0)
        {
            int err = errno;
            const accept_error_t kind = check_accept_error(errno);

            if (kind == ACCEPT_ERROR_RETRY)
                continue;

            perror("server accept");

            if (kind == ACCEPT_ERROR_FATAL)
                break;

            if (err == EINTR && shutdown_req)
                break;

            usleep(100);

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

    return EXIT_SUCCESS;
}
