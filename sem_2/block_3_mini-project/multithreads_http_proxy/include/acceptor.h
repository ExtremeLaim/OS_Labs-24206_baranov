#ifndef HTTP_PROXY_ACCEPTOR_H
#define HTTP_PROXY_ACCEPTOR_H

#include "server.h"

int accept_loop(tcp_server_t *server, int stop_fd);

#endif // HTTP_PROXY_ACCEPTOR_H
