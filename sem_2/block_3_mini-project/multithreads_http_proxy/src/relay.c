#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "relay.h"
#include "net_io.h"

#include <errno.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>

#define RELAY_BUF_SIZE 16 * 1024 // 16 KB
#define STATUS_LINE_MIN 1

static int is_temp_err(const int err)
{
    return err == EINTR || err == EAGAIN || err == EWOULDBLOCK;
}

static void start_response(relay_stats_t *stats, char *data, const size_t len)
{
    // Maybe handle HTTP/0.9 ???

    data[7] = '0';

    if (len < STATUS_LINE_MIN)
        return;

    for (size_t i = 9; i < 12; ++i)
    {
        if (data[i] < '0' || data[i] > '9')
            return;
    }

    memcpy(stats->status, data + 9, 3);
}

relay_result_t relay_exchange(const int client_fd, const int upstream_fd, const int stop_fd, const relay_request_t *request, relay_stats_t *stats)
{
    char up_buf[RELAY_BUF_SIZE];   // client -> upstream
    char down_buf[RELAY_BUF_SIZE]; // upstream -> client

    const char *up = request->head;
    size_t up_len = request->head_len;
    const char *down = down_buf;
    size_t down_len = 0;

    http_slice_t prefix = request->body_prefix;
    uint64_t unread = request->content_length - prefix.len;

    int upload_failed = 0;
    int upstream_eof = 0;
    int responded = 0;
    size_t held = 0; // start of the response

    memset(stats, 0, sizeof(*stats));
    stats->body_bytes = prefix.len;

    for (;;)
    {
        if (up_len == 0 && prefix.len > 0)
        {
            up = prefix.ptr;
            up_len = prefix.len;
            prefix.len = 0;
        }

        if (upstream_eof && down_len == 0)
            return RELAY_OK;

        const int want_body = up_len == 0 && unread > 0;
        short client_events = want_body ? POLLIN : (unread == 0 ? POLLRDHUP : 0);
        short upstream_events = up_len > 0 ? POLLOUT : 0;

        if (down_len > 0)
            client_events |= POLLOUT;
        else if (!upstream_eof)
            upstream_events |= POLLIN;

        struct pollfd fds[3] = {
            {.fd = stop_fd, .events = POLLIN},
            {.fd = client_fd, .events = client_events},
            {.fd = upstream_events ? upstream_fd : -1, .events = upstream_events},
        };

        const int ready = poll(fds, 3, -1);

        if (ready < 0)
        {
            if (errno == EINTR)
                continue;

            return RELAY_INTERNAL_ERROR;
        }

        if (fds[0].revents)
        {
            errno = ECANCELED;
            return RELAY_CANCELED;
        }

        const short failed = POLLERR | POLLHUP;

        if ((fds[1].revents & POLLRDHUP) || (!want_body && down_len == 0 && (fds[1].revents & failed)))
        {
            errno = ECONNRESET;
            return RELAY_CLIENT_CLOSED;
        }

        if (want_body && (fds[1].revents & (POLLIN | failed)))
        {
            const size_t room = unread < sizeof(up_buf) ? (size_t)unread : sizeof(up_buf);
            const ssize_t n = recv(client_fd, up_buf, room, MSG_DONTWAIT);

            if (n > 0)
            {
                unread -= (uint64_t)n;
                stats->body_bytes += (uint64_t)n;

                if (!upload_failed)
                {
                    up = up_buf;
                    up_len = (size_t)n;
                }
            }
            else if (n == 0 || !is_temp_err(errno))
            {
                if (n == 0)
                    errno = ECONNRESET;

                return RELAY_CLIENT_CLOSED;
            }
        }

        if (down_len > 0 && (fds[1].revents & (POLLOUT | failed)))
        {
            const ssize_t n = send(client_fd, down, down_len, MSG_DONTWAIT);

            if (n >= 0)
            {
                down += n;
                down_len -= (size_t)n;
                stats->response_bytes += (uint64_t)n;
            }
            else if (!is_temp_err(errno))
            {
                return RELAY_CLIENT_CLOSED;
            }
        }

        if ((upstream_events & POLLOUT) && (fds[2].revents & (POLLOUT | failed)))
        {
            const ssize_t n = send(upstream_fd, up, up_len, MSG_DONTWAIT);

            if (n >= 0)
            {
                up += n;
                up_len -= (size_t)n;
            }
            else if (!is_temp_err(errno))
            {
                upload_failed = 1;
                up_len = 0;
                prefix.len = 0;
            }
        }

        if ((upstream_events & POLLIN) && (fds[2].revents & (POLLIN | failed)))
        {
            const ssize_t n = recv(upstream_fd, down_buf + held, sizeof(down_buf) - held, MSG_DONTWAIT);

            if (n > 0 && responded)
            {
                down = down_buf;
                down_len = (size_t)n;
            }
            else if (n > 0)
            {
                held += (size_t)n;

                if (held >= STATUS_LINE_MIN)
                {
                    start_response(stats, down_buf, held);
                    responded = 1;
                    down = down_buf;
                    down_len = held;
                    held = 0;
                }
            }
            else if (n == 0)
            {
                if (!responded)
                {
                    if (held == 0)
                        return RELAY_UPSTREAM_CLOSED;

                    start_response(stats, down_buf, held);
                    responded = 1;
                    down = down_buf;
                    down_len = held;
                    held = 0;
                }

                upstream_eof = 1;
            }
            else if (!is_temp_err(errno))
            {
                const int upload_unfinished = upload_failed || unread > 0 || up_len > 0;

                if (!(responded && errno == ECONNRESET && upload_unfinished))
                    return RELAY_UPSTREAM_ERROR;

                upstream_eof = 1;
            }
        }
    }
}
