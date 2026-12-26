#include <stdio.h>
#include <stdlib.h>

#include "server.h"
#include "cli.h"
#include "shutdown_signal.h"
#include "acceptor.h"

int main(int argc, char *argv[])
{
    server_config_t serv_config;
    if (args_parse(&serv_config, argc, argv) < 0)
    {
        perror("args_parse");
        return EXIT_FAILURE;
    }

    shutdown_signal_t sig;
    if (shutdown_signal_block(&sig) < 0)
    {
        perror("shutdown_signal_block");
        return EXIT_FAILURE;
    }

    int status = EXIT_FAILURE;
    tcp_server_t server;

    if (tcp_server_init(&server, serv_config.port, serv_config.max_pconn) < 0)
    {
        perror("tcp_server_init");
        return EXIT_FAILURE;
    }

    if (tcp_server_start(&server) < 0)
    {
        perror("tcp_server_start");
        goto DESTROY_MANAGER;
    }

    worker_manager_t manager;

    if (worker_manager_init(&manager, serv_config.max_workers) < 0)
    {
        perror("worker_manager_init");
        goto STOP_SERVER;
    }

    if (shutdown_signal_start(&sig, &manager) < 0)
    {
        perror("shutdown_signal_start");
        goto DESTROY_MANAGER;
    }

    printf("Server listening on port %u\n (max workers: %u)", (unsigned)serv_config.port, serv_config.max_workers);
    fflush(stdin);

    if (accept_loop(&server, &manager, shutdown_signal_read_fd(&sig)) == 0)
        status = EXIT_SUCCESS;

    printf("Shutting down...\n");

    tcp_server_stop(&server);
    shutdown_signal_stop(&sig);

    worker_manager_shutdown(&manager);
    worker_manager_wait(&manager);

    printf("All workers stopped\n");

DESTROY_MANAGER:
    worker_manager_destroy(&manager);
STOP_SERVER:
    tcp_server_stop(&server);

    return status;
}
