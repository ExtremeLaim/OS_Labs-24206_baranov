#include "net_io.h"

#include <errno.h>
#include <limits.h>
#include <poll.h>
#include <sys/socket.h>
#include <time.h>

long long net_now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

int net_wait(const int fd, const short events, const int stop_fd, const long long deadline)
{
    for (;;)
    {
        const long long left = deadline - net_now_ms();
        if (left <= 0)
        {
            errno = ETIMEDOUT;
            return -1;
        }

        struct pollfd fds[2] = {
            {.fd = stop_fd, .events = POLLIN},
            {.fd = fd, .events = events},
        };

        const int ready = poll(fds, 2, left > INT_MAX ? INT_MAX : (int)left);
        if (ready < 0 && errno != EINTR)
            return -1;

        if (ready <= 0)
            continue;

        if (fds[0].revents)
        {
            errno = ECANCELED;
            return -1;
        }

        return fds[1].revents;
    }
}

ssize_t net_recv(const int fd, void *buf, const size_t size, const int stop_fd, const long long deadline)
{
    for (;;)
    {
        if (net_wait(fd, POLLIN, stop_fd, deadline) < 0)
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
        if (net_wait(fd, POLLOUT, stop_fd, net_now_ms() + idle_ms) < 0)
            return -1;

        const ssize_t sent = send(fd, pos, len, MSG_NOSIGNAL | MSG_DONTWAIT); // EPIPE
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