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
    struct sigaction sa = {0};

    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    uint16_t s_port = SERVER_PORT;
    uint32_t max_pconn = SERVER_MAXPENDINGCONN;

    if (argc > 3)
    {
        fprintf(stderr, "Usage: %s [port [max_connections]]\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (argc >= 2)
    {
        char *end = NULL;
        errno = 0;
        long port = strtol(argv[1], &end, 10);
        if (errno != 0 || *argv[1] == '\0' || *end != '\0' || port < MIN_PORTNUMBER || port > MAX_PORTNUMBER)
        {
            fprintf(stderr, "Invalid port: %s\n", argv[1]);
            return EXIT_FAILURE;
        }
        s_port = (uint16_t)port;
    }

    if (argc == 3)
    {
        char *end = NULL;
        errno = 0;
        long tmp = strtol(argv[2], &end, 10);
        if (errno != 0 || *argv[2] == '\0' || *end != '\0' || tmp < 1 || tmp > INT_MAX)
        {
            fprintf(stderr, "Invalid max pending connections: %s\n", argv[2]);
            return EXIT_FAILURE;
        }
        max_pconn = (uint32_t)tmp;
    }

    tcp_server_t server;

    if (tcp_server_init(&server, s_port, max_pconn) < 0)
    {
        perror("tcp_server_init");
        return EXIT_FAILURE;
    }

    if (tcp_server_start(&server) < 0)
    {
        perror("tcp_server_start");
        return EXIT_FAILURE;
    }

    printf("Server listening on port %d\n", s_port);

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
