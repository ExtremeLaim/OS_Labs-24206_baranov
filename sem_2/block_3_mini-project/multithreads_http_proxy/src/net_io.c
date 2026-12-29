#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "net_io.h"

#include <errno.h>
#include <limits.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <time.h>

long long net_now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

void net_keepalive(const int fd)
{
    const int on = 1, idle = 60, interval = 10, count = 5;

    (void)setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &on, sizeof(on));
    (void)setsockopt(fd, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof(idle));
    (void)setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &interval, sizeof(interval));
    (void)setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT, &count, sizeof(count));
}

int net_wait(const int fd, const short events, const int stop_fd, const int watch_fd, const long long deadline)
{
    for (;;)
    {
        const long long left = deadline - net_now_ms();
        if (left <= 0)
        {
            errno = ETIMEDOUT;
            return -1;
        }

        struct pollfd fds[3] = {
            {.fd = stop_fd, .events = POLLIN},
            {.fd = fd, .events = events},
            {.fd = watch_fd, .events = POLLRDHUP},
        };

        const int ready = poll(fds, 3, left > INT_MAX ? INT_MAX : (int)left);
        if (ready < 0 && errno != EINTR)
            return -1;

        if (ready <= 0)
            continue;

        if (fds[0].revents)
        {
            errno = ECANCELED;
            return -1;
        }

        if (fds[2].revents)
        {
            errno = ECONNRESET;
            return -1;
        }

        return fds[1].revents;
    }
}

ssize_t net_recv(const int fd, void *buf, const size_t size, const int stop_fd, const long long deadline)
{
    for (;;)
    {
        if (net_wait(fd, POLLIN, stop_fd, -1, deadline) < 0)
            return -1;

        const ssize_t received = recv(fd, buf, size, MSG_DONTWAIT);
        if (received >= 0 || (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK))
            return received;
    }
}

int net_send_all(const int fd, const void *data, size_t len, const int stop_fd, const int idle_ms)
{
    const char *pos = data;

    while (len > 0)
    {
        if (net_wait(fd, POLLOUT, stop_fd, -1, net_now_ms() + idle_ms) < 0)
            return -1;

        const ssize_t sent = send(fd, pos, len, MSG_DONTWAIT);
        if (sent < 0)
        {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK)
                continue;

            return -1;
        }

        pos += sent;
        len -= (size_t)sent;
    }

    return 0;
}