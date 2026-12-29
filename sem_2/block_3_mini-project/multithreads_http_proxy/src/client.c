#include "client.h"
#include "net_io.h"

#include <errno.h>
#include <netdb.h>
#include <poll.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

#define ATTEMPT_TIMEOUT_MS 5000

static int connect_one(const struct addrinfo *ai, const int stop_fd, const int client_fd, const long long deadline)
{
    if (!ai)
    {
        errno = EINVAL;
        return -1;
    }

    const int fd = socket(ai->ai_family, ai->ai_socktype | SOCK_NONBLOCK, ai->ai_protocol);
    if (fd < 0)
        return -1;

    int err = 0;
    socklen_t err_len = sizeof(err);

    if (connect(fd, ai->ai_addr, ai->ai_addrlen) == 0)
        return fd;

    if (errno != EINPROGRESS && errno != EINTR)
        goto FAIL;

    if (net_wait(fd, POLLOUT, stop_fd, client_fd, deadline) < 0)
        goto FAIL;

    if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &err_len) < 0)
        goto FAIL;

    if (err == 0)
        return fd;

    errno = err;

FAIL:
    err = errno;
    close(fd);
    errno = err;
    return -1;
}

int upstream_connect(const char *host, const uint16_t port, const int stop_fd, const int client_fd, const int timeout_ms)
{
    const struct addrinfo hints = {.ai_family = AF_INET, .ai_socktype = SOCK_STREAM}; // IPv4 + TCP
    struct addrinfo *list = NULL;
    char service[6];

    snprintf(service, sizeof(service), "%u", (unsigned)port);

    if (getaddrinfo(host, service, &hints, &list) != 0)
    {
        errno = EHOSTUNREACH;
        return -1;
    }

    const long long deadline = net_now_ms() + timeout_ms;
    int fd = -1;
    int err = EHOSTUNREACH;

    for (const struct addrinfo *ai = list; ai; ai = ai->ai_next)
    {
        const long long attempt = net_now_ms() + ATTEMPT_TIMEOUT_MS;

        fd = connect_one(ai, stop_fd, client_fd, attempt < deadline ? attempt : deadline);
        if (fd >= 0)
            break;

        err = errno;
        if (err == ECANCELED || err == ECONNRESET || net_now_ms() >= deadline)
            break;
    }

    freeaddrinfo(list);

    if (fd < 0)
        errno = err;

    return fd;
}