#ifndef HTTP_PROXY_ACCEPTOR_H
#define HTTP_PROXY_ACCEPTOR_H

#include "server.h"
#include "worker_manager.h"

int accept_loop(tcp_server_t *server, worker_manager_t *manager, int stop_fd);

#endif // HTTP_PROXY_ACCEPTOR_H
