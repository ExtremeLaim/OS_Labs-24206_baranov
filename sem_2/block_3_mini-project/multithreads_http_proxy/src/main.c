#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

#include "debugger.h"
#include "server.h"
#include "cli.h"
#include "shutdown_signal.h"
#include "acceptor.h"

int main(int argc, char *argv[])
{
    server_config_t serv_config;
    const int parsed = args_parse(&serv_config, argc, argv);
    if (parsed != 0)
        return parsed > 0 ? EXIT_SUCCESS : EXIT_FAILURE;

    shutdown_signal_t sig;
    if (shutdown_signal_block(&sig) < 0)
    {
        perror("shutdown_signal_block");
        return EXIT_FAILURE;
    }

    tcp_server_t server;
    if (tcp_server_init(&server, &serv_config) < 0)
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
        tcp_server_stop(&server);
        return EXIT_FAILURE;
    }

    const int stop_fd = shutdown_signal_read_fd(&sig);
    worker_manager_t manager;

    if (worker_manager_init(&manager, stop_fd) < 0)
    {
        perror("worker_manager_init");
        tcp_server_stop(&server);
        return EXIT_FAILURE;
    }

    DBG_LOG("main", "Server listening on port %u", (unsigned)serv_config.port);

    int status = EXIT_SUCCESS;
    if (accept_loop(&server, &manager, stop_fd) < 0)
    {
        perror("accept_loop");
        status = EXIT_FAILURE;

        if (shutdown_signal_request(&sig) < 0)
        {
            perror("shutdown_signal_request");
            return EXIT_FAILURE;
        }
    }

    DBG_LOG("main", "Shutting down...");

    tcp_server_stop(&server);
    worker_manager_destroy(&manager);

    DBG_LOG("main", "All workers stopped");

    return status;
}
