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
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR)
    {
        perror("signal");
        return EXIT_FAILURE;
    }

    server_config_t serv_config;
    if (args_parse(&serv_config, argc, argv) < 0)
        return EXIT_FAILURE;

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
        return EXIT_FAILURE;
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

    manager.stop_fd = shutdown_signal_read_fd(&sig);

    DBG_LOG("main", "Server listening on port %u (max workers: %u)", (unsigned)serv_config.port, serv_config.max_workers);

    if (accept_loop(&server, &manager, manager.stop_fd) == 0)
        status = EXIT_SUCCESS;
    else
        perror("accept_loop");

    DBG_LOG("main", "Shutting down...");

    tcp_server_stop(&server);

    DBG_LOG("main", "Server socket stopped");

    const int signal_stopped = shutdown_signal_stop(&sig) == 0;
    if (!signal_stopped)
    {
        perror("shutdown_signal_stop");
        status = EXIT_FAILURE;
    }

    DBG_LOG("main", "Signal handler thread stopped");

    if (worker_manager_shutdown(&manager) < 0)
        perror("worker_manager_shutdown");

    worker_manager_wait(&manager);

    DBG_LOG("main", "All workers stopped");

    if (signal_stopped)
        shutdown_signal_destroy(&sig);

DESTROY_MANAGER:
    worker_manager_destroy(&manager);
STOP_SERVER:
    tcp_server_stop(&server);

    return status;
}
