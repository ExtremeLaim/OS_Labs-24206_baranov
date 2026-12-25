
#ifndef HTTP_PROXY_SERVER_H
#define HTTP_PROXY_SERVER_H

#include <stdint.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

/*
 * TCP server configuration and state.
 */
typedef struct tcpServer
{
    int socket_fd; // Server socket descriptor
    uint16_t port; // Listening port
    int max_pconn; // Maximum pending connections
} tcp_server_t;

/*
 * Initialize the server structure.
 *
 * Returns:
 *   0  - success
 *  -1  - error
 */
int tcp_server_init(tcp_server_t *server, uint16_t port, int max_pconn);

/*
 * Create, configure and bind the server socket.
 *
 * Returns:
 *   0  - success
 *  -1  - error
 */
int tcp_server_start(tcp_server_t *server);

/*
 * Accept an incoming client connection.
 *
 * Returns:
 *   Client socket descriptor on success.
 *  -1 on error.
 */
int tcp_server_accept(tcp_server_t *server);

/*
 * Close the server socket and release resources.
 */
void tcp_server_stop(tcp_server_t *server);

#endif // HTTP_PROXY_SERVER_
