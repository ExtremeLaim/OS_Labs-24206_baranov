#include "server.h"

#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/time.h>

int tcp_server_init(tcp_server_t *const server, const uint16_t port, const unsigned int max_pconn)
{
    if (!server || port == 0 || max_pconn == 0)
    {
        errno = EINVAL;
        return -1;
    }

    server->port = port;
    server->max_pconn = max_pconn;
    server->socket_fd = -1;

    return 0;
}

int tcp_server_start(tcp_server_t *const server)
{
    int err = 0;

    if (!server)
    {
        errno = EINVAL;
        return -1;
    }

    if (server->socket_fd >= 0)
    {
        errno = EALREADY;
        return -1;
    }

    int tmp_serv_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (tmp_serv_fd < 0)
    {
        return -1;
    }

    struct sockaddr_in addr = {0};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(server->port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    const int reuse = 1;
    if (setsockopt(tmp_serv_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
        goto FAIL;

    const int flags = fcntl(tmp_serv_fd, F_GETFL);
    if (flags < 0 || fcntl(tmp_serv_fd, F_SETFL, flags | O_NONBLOCK) < 0)
        goto FAIL;

    if (bind(tmp_serv_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
        goto FAIL;

    if (listen(tmp_serv_fd, (int)server->max_pconn) < 0)
        goto FAIL;

    server->socket_fd = tmp_serv_fd;

    return 0;

FAIL:
    err = errno;
    close(tmp_serv_fd); // quiet error!!!
    errno = err;
    return -1;
}

int tcp_server_accept(tcp_server_t *const server)
{
    int err = 0;

    if (!server)
    {
        errno = EINVAL;
        return -1;
    }

    if (server->socket_fd < 0)
    {
        errno = EINVAL;
        return -1;
    }

    int client_fd;

    client_fd = accept(server->socket_fd, NULL, NULL);

    struct timeval tv = {.tv_sec = 5, .tv_usec = 0};
    if (setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0)
        goto FAIL;
    if (setsockopt(client_fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) < 0)
        goto FAIL;

    return client_fd;
FAIL:
    err = errno;
    close(client_fd);
    errno = err;
    return -1;
}

void tcp_server_stop(tcp_server_t *const server)
{
    if (!server)
        return;

    if (server->socket_fd >= 0)
    {
        close(server->socket_fd); // quiet error!!!
        server->socket_fd = -1;
    }
}