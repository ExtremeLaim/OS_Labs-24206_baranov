#include <stdio.h>
#include <stdlib.h>

#include "server.h"
#include "cli.h"
#include "shutdown_signal.h"
#include "acceptor.h"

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

    accept_loop(&server, shutdown_signal_read_fd(&sig));

    tcp_server_stop(&server);
    shutdown_signal_stop(&sig);

    return EXIT_SUCCESS;
}
