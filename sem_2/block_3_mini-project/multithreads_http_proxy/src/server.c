#include "server.h"

#include <unistd.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

int tcp_server_init(tcp_server_t *const server, const uint16_t port, const int max_pconn)
{
    if (!server || port == 0 || max_pconn <= 0)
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
    int errno_val = 0;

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

    // maybe setsockopt(SO_REUSEADDR, SO_RCVTIMEO, SO_SNDTIMEO, SO_LINGERб TCP_CORK) ??????

    if (bind(tmp_serv_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
        goto FAIL;

    if (listen(tmp_serv_fd, server->max_pconn) < 0)
        goto FAIL;

    server->socket_fd = tmp_serv_fd;

    return 0;

FAIL:
    errno_val = errno;
    close(tmp_serv_fd); // quiet error!!!
    errno = errno_val;
    return -1;
}

int tcp_server_accept(tcp_server_t *const server)
{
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

    do
    {
        client_fd = accept(server->socket_fd, NULL, NULL);
    } while (client_fd < 0 && errno == EINTR);

    return client_fd;
}

void tcp_server_stop(tcp_server_t *const server)
{
    if (!server)
    {
        errno = EINVAL;
        return;
    }

    if (server->socket_fd >= 0)
    {
        close(server->socket_fd); // quiet error!!!
        server->socket_fd = -1;
    }
}