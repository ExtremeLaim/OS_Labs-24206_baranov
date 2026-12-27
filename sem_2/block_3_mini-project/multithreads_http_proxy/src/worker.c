#include "worker.h"
#include "http_parser.h"
#include "net_io.h"
#include "forward.h"
#include "client.h"

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define REQUEST_TIMEOUT_MS 30000
#define CONNECT_TIMEOUT_MS 10000
#define IDLE_TIMEOUT_MS 30000

#define LINGER_TIMEOUT_MS 1000
#define RELAY_BUF_SIZE 16384
#define RESPONSE_SIZE 2048
#define HOST_SIZE 256

static int send_response(const int fd, const int stop_fd, const char *status)
{
    char response[RESPONSE_SIZE];

    const int len = snprintf(response, sizeof(response),
                             "HTTP/1.0 %s\r\n"
                             "Content-Length: 0\r\n"
                             "Connection: close\r\n"
                             "\r\n",
                             status);

    if (len < 0 || (size_t)len >= sizeof(response))
    {
        errno = EOVERFLOW;
        return -1;
    }

    return net_send_all(fd, response, (size_t)len, stop_fd, IDLE_TIMEOUT_MS);
}

static void drain_input(const int fd, const int stop_fd)
{
    int saved_errno = errno;
    char buf[4096];
    const long long deadline = net_now_ms() + LINGER_TIMEOUT_MS;

    if (shutdown(fd, SHUT_WR) == 0)
    {
        while (net_recv(fd, buf, sizeof(buf), stop_fd, deadline) > 0)
        {
        }
    }

    errno = saved_errno;
}

static int expects_continue(const http_request_t *req)
{
    const http_slice_t *value = http_find_header(req, "Expect");

    return req->version_minor >= 1 && value && value->len == 12 && strncasecmp(value->ptr, "100-continue", 12) == 0;
}

static const char *error_status(const http_parse_result_t result)
{
    switch (result)
    {
    case HTTP_PARSE_HEAD_TOO_LARGE:
        return "431 Request Header Fields Too Large";
    case HTTP_PARSE_BODY_TOO_LARGE:
        return "413 Payload Too Large";
    case HTTP_PARSE_NOT_IMPLEMENTED:
        return "501 Not Implemented";
    case HTTP_PARSE_BAD_VERSION:
        return "505 HTTP Version Not Supported";
    default:
        return "400 Bad Request";
    }
}

static void abort_on_close(const int fd)
{
    const struct linger lg = {.l_onoff = 1, .l_linger = 0};

    if (setsockopt(fd, SOL_SOCKET, SO_LINGER, &lg, sizeof(lg)) < 0)
        perror("setsockopt(SO_LINGER)");
}

static int exchange(const int client_fd, const int upstream_fd, const int stop_fd, const char *head, const size_t head_len, const http_slice_t body)
{
    char buf[RELAY_BUF_SIZE];
    const size_t total = head_len + body.len;
    size_t sent = 0;
    int sending = 1;
    int upload_failed = 0;
    int started = 0;
    long long deadline = net_now_ms() + IDLE_TIMEOUT_MS;

    for (;;)
    {
        const short wanted = sending ? POLLIN | POLLOUT : POLLIN;
        const int ready = net_wait(upstream_fd, wanted, stop_fd, deadline);
        if (ready < 0)
            break;

        if (sending && (ready & (POLLOUT | POLLERR | POLLHUP)))
        {
            const int in_head = sent < head_len;
            const char *data = in_head ? head + sent : body.ptr + (sent - head_len);
            const size_t left = in_head ? head_len - sent : total - sent;
            const ssize_t n = send(upstream_fd, data, left, MSG_NOSIGNAL | MSG_DONTWAIT);

            if (n >= 0)
            {
                sent += (size_t)n;
                sending = sent < total;
                deadline = net_now_ms() + IDLE_TIMEOUT_MS;
            }
            else if (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK)
            {
                sending = 0;
                upload_failed = 1;
            }
        }

        if (!(ready & (POLLIN | POLLERR | POLLHUP)))
            continue;

        const ssize_t received = recv(upstream_fd, buf, sizeof(buf), MSG_DONTWAIT);
        if (received > 0)
        {
            started = 1;
            if (net_send_all(client_fd, buf, (size_t)received, stop_fd, IDLE_TIMEOUT_MS) < 0)
                break;

            deadline = net_now_ms() + IDLE_TIMEOUT_MS;
            continue;
        }

        if (started && (received == 0 || (upload_failed && errno == ECONNRESET)))
            return 0;

        if (received == 0)
        {
            errno = ECONNRESET;
            break;
        }

        if (errno != EINTR && errno != EAGAIN && errno != EWOULDBLOCK)
            break;
    }

    const int err = errno;

    if (started)
        abort_on_close(client_fd);
    else if (err != ECANCELED)
        return send_response(client_fd, stop_fd, err == ETIMEDOUT ? "504 Gateway Timeout" : "502 Bad Gateway");

    errno = err;
    return -1;
}

static int handle_request(const int client_fd, const int stop_fd, const http_request_t *req)
{
    if (req->method.len == 7 && memcmp(req->method.ptr, "CONNECT", 7) == 0)
        return send_response(client_fd, stop_fd, "501 Not Implemented");

    http_target_t target;
    char host[HOST_SIZE];

    if (http_parse_target(req->target, &target) < 0 || target.host.len >= sizeof(host))
        return send_response(client_fd, stop_fd, "400 Bad Request");

    memcpy(host, target.host.ptr, target.host.len);
    host[target.host.len] = '\0';

    char head[FORWARD_HEAD_SIZE];
    const int head_len = forward_build_head(req, &target, "http-proxy", head, sizeof(head));
    if (head_len < 0)
        return send_response(client_fd, stop_fd, "431 Request Header Fields Too Large");

    const int upstream_fd = upstream_connect(host, target.port, stop_fd, CONNECT_TIMEOUT_MS);
    if (upstream_fd < 0)
    {
        if (errno == ECANCELED)
            return -1;

        return send_response(client_fd, stop_fd, errno == ETIMEDOUT ? "504 Gateway Timeout" : "502 Bad Gateway");
    }

    const int status = exchange(client_fd, upstream_fd, stop_fd, head, (size_t)head_len, req->body);

    const int saved_errno = errno;
    close(upstream_fd);
    errno = saved_errno;

    return status;
}

int worker_serve(const int client_fd, const int stop_fd)
{
    size_t capacity = HTTP_MAX_HEAD;
    size_t length = 0;
    char *buf = malloc(capacity);
    if (!buf)
        return -1;

    http_request_t req;
    const long long deadline = net_now_ms() + REQUEST_TIMEOUT_MS;
    int status = -1;
    int continue_sent = 0;

    for (;;)
    {
        const ssize_t received = net_recv(client_fd, buf + length, capacity - length, stop_fd, deadline);

        if (received < 0)
        {
            if (errno == ETIMEDOUT)
                status = send_response(client_fd, stop_fd, "408 Request Timeout");
            break;
        }

        if (received == 0)
        {
            status = 0;
            break;
        }

        length += (size_t)received;

        const http_parse_result_t result = http_parse_request(buf, length, &req);

        if (result == HTTP_PARSE_OK)
        {
            status = handle_request(client_fd, stop_fd, &req);
            if (status == 0)
                drain_input(client_fd, stop_fd);
            break;
        }

        if (result != HTTP_PARSE_INCOMPLETE)
        {
            status = send_response(client_fd, stop_fd, error_status(result));
            drain_input(client_fd, stop_fd);
            break;
        }

        // Expect is not forwarded, so the proxy has to answer it itself
        if (!continue_sent && req.head_len > 0 && expects_continue(&req))
        {
            static const char reply[] = "HTTP/1.1 100 Continue\r\n\r\n";

            if (net_send_all(client_fd, reply, sizeof(reply) - 1, stop_fd, IDLE_TIMEOUT_MS) < 0)
                break;

            continue_sent = 1;
        }

        if (req.head_len > 0 && req.head_len + req.content_length > capacity)
        {
            capacity = req.head_len + req.content_length;

            char *bigger = realloc(buf, capacity);
            if (!bigger)
            {
                status = send_response(client_fd, stop_fd, "500 Internal Server Error");
                break;
            }

            buf = bigger;
        }
    }

    if (status < 0 && errno == ECANCELED)
        status = 0;

    const int saved_errno = errno;
    free(buf);
    errno = saved_errno;

    return status;
}
