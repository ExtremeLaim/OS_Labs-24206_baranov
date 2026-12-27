#include "worker.h"
#include "http_parser.h"
#include "net_io.h"
#include "forward.h"
#include "client.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define REQUEST_TIMEOUT_MS 30000
#define CONNECT_TIMEOUT_MS 10000
#define IDLE_TIMEOUT_MS 30000
#define SEND_TIMEOUT_SEC 30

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
    char buf[4096];
    const long long deadline = net_now_ms() + LINGER_TIMEOUT_MS;

    if (shutdown(fd, SHUT_WR) < 0)
        return;

    while (net_recv(fd, buf, sizeof(buf), stop_fd, deadline) > 0)
    {
    }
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

static int relay_response(const int client_fd, const int upstream_fd, const int stop_fd)
{
    char buf[RELAY_BUF_SIZE];
    int started = 0;

    for (;;)
    {
        const ssize_t received = net_recv(upstream_fd, buf, sizeof(buf), stop_fd, net_now_ms() + IDLE_TIMEOUT_MS);

        if (received > 0)
        {
            if (net_send_all(client_fd, buf, (size_t)received, stop_fd, IDLE_TIMEOUT_MS) < 0)
                return -1;

            started = 1;
            continue;
        }

        if (received == 0 && started)
            return 0;

        if (received < 0 && errno == ECANCELED)
            return -1;

        if (started)
            return -1;

        return send_response(client_fd, stop_fd, received < 0 && errno == ETIMEDOUT ? "504 Gateway Timeout" : "502 Bad Gateway");
    }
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

    if (net_send_all(upstream_fd, head, (size_t)head_len, stop_fd, IDLE_TIMEOUT_MS) == 0)
        (void)net_send_all(upstream_fd, req->body.ptr, req->body.len, stop_fd, IDLE_TIMEOUT_MS);

    const int status = relay_response(client_fd, upstream_fd, stop_fd);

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
            drain_input(client_fd, stop_fd);
            break;
        }

        if (result != HTTP_PARSE_INCOMPLETE)
        {
            status = send_response(client_fd, stop_fd, error_status(result));
            drain_input(client_fd, stop_fd);
            break;
        }

        if (req.head_len > 0 && req.head_len + req.content_length > capacity)
        {
            capacity = req.head_len + req.content_length;

            char *bigger = realloc(buf, capacity);
            if (!bigger)
                break;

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
