#include "worker.h"
#include "http_parser.h"

#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>

#define REQUEST_TIMEOUT_MS 30000
#define SEND_TIMEOUT_SEC 30
#define LINGER_TIMEOUT_MS 1000
#define RESPONSE_SIZE 2048

static long long now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static ssize_t recv_until(const int fd, char *buf, const size_t size, const long long deadline)
{
    for (;;)
    {
        const long long left = deadline - now_ms();
        if (left <= 0)
        {
            errno = ETIMEDOUT;
            return -1;
        }

        struct pollfd pfd = {.fd = fd, .events = POLLIN};
        const int ready = poll(&pfd, 1, (int)left);
        if (ready < 0)
        {
            if (errno == EINTR)
                continue;

            return -1;
        }

        if (ready <= 0)
            continue;

        const ssize_t received = recv(fd, buf, size, 0);
        if (received >= 0 || errno != EINTR)
            return received;
    }
}

static int send_all(const int fd, const char *data, size_t len)
{
    while (len > 0)
    {
        const ssize_t sent = send(fd, data, len, MSG_NOSIGNAL); // EPIPE
        if (sent < 0)
        {
            if (errno == EINTR)
                continue;

            return -1;
        }

        data += sent;
        len -= (size_t)sent;
    }

    return 0;
}

static int send_response(const int fd, const char *status, const char *body, const int has_body)
{
    char response[RESPONSE_SIZE];
    const size_t body_len = strlen(body);

    const int len = snprintf(response, sizeof(response),
                             "HTTP/1.0 %s\r\n"
                             "Content-Type: text/plain\r\n"
                             "Content-Length: %zu\r\n"
                             "Connection: close\r\n"
                             "\r\n"
                             "%s",
                             status, body_len, has_body ? body : "");

    if (len < 0 || (size_t)len >= sizeof(response))
    {
        errno = EOVERFLOW;
        return -1;
    }

    return send_all(fd, response, (size_t)len);
}

static void drain_input(const int fd)
{
    char buf[4096];
    const long long deadline = now_ms() + LINGER_TIMEOUT_MS;

    if (shutdown(fd, SHUT_WR) < 0)
        return;

    while (recv_until(fd, buf, sizeof(buf), deadline) > 0)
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

// ЗАГЛУШКА ВМЕСТО ПЕРЕСЫЛКИ НА СЕРВЕР!!! ПОТОМ ПОПРАВИТЬ!!!
static int handle_request(const int fd, const http_request_t *req)
{
    char body[1024];

    snprintf(body, sizeof(body),
             "method: %.*s\ntarget: %.*s\nheaders: %zu\nbody bytes: %zu\n",
             (int)(req->method.len < 32 ? req->method.len : 32), req->method.ptr,
             (int)(req->target.len < 512 ? req->target.len : 512), req->target.ptr,
             req->header_count, req->body.len);

    const int is_head = req->method.len == 4 && memcmp(req->method.ptr, "HEAD", 4) == 0;

    return send_response(fd, "200 OK", body, !is_head);
}

int worker_serve(const int client_fd)
{
    const struct timeval send_timeout = {.tv_sec = SEND_TIMEOUT_SEC, .tv_usec = 0};
    if (setsockopt(client_fd, SOL_SOCKET, SO_SNDTIMEO, &send_timeout, sizeof(send_timeout)) < 0)
        return -1;

    size_t capacity = HTTP_MAX_HEAD;
    size_t length = 0;
    char *buf = malloc(capacity);
    if (!buf)
        return -1;

    http_request_t req;
    const long long deadline = now_ms() + REQUEST_TIMEOUT_MS;
    int status = -1;

    for (;;)
    {
        const ssize_t received = recv_until(client_fd, buf + length, capacity - length, deadline);

        if (received < 0)
        {
            if (errno == ETIMEDOUT)
                status = send_response(client_fd, "408 Request Timeout", "timeout\n", 1);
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
            status = handle_request(client_fd, &req);
            drain_input(client_fd);
            break;
        }

        if (result != HTTP_PARSE_INCOMPLETE)
        {
            status = send_response(client_fd, error_status(result), "bad request\n", 1);
            drain_input(client_fd);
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

    const int saved_errno = errno;
    free(buf);
    errno = saved_errno;

    return status;
}
