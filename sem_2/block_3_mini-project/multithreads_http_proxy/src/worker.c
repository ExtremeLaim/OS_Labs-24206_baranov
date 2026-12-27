#include "worker.h"
#include "http_parser.h"
#include "net_io.h"
#include "forward.h"
#include "client.h"
#include "relay.h"
#include "debugger.h"

#include <errno.h>
#include <inttypes.h>
#include <netdb.h>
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
#define LINGER_MAX_MS 10000
#define RESPONSE_SIZE 2048
#define HOST_SIZE 256
#define PEER_SIZE (NI_MAXHOST + 16)
#define ERRTEXT_SIZE 128

// logging info
static _Thread_local char peer[PEER_SIZE];
static _Thread_local uint64_t uploaded;
static _Thread_local uint64_t relayed;

// Thread-safe strerror()
#define ERRTEXT(err) strerror_r((err), (char[ERRTEXT_SIZE]){0}, ERRTEXT_SIZE)

static void set_peer(const int fd)
{
    struct sockaddr_storage addr;
    socklen_t len = sizeof(addr);
    char host[NI_MAXHOST];
    char port[8];

    if (getpeername(fd, (struct sockaddr *)&addr, &len) == 0 &&
        getnameinfo((struct sockaddr *)&addr, len, host, sizeof(host), port, sizeof(port), NI_NUMERICHOST | NI_NUMERICSERV) == 0)
        snprintf(peer, sizeof(peer), "%s:%s", host, port);
    else
        snprintf(peer, sizeof(peer), "unknown");
}

static int send_response(const int fd, const int stop_fd, const char *status)
{
    char response[RESPONSE_SIZE];

    const int len = snprintf(response, sizeof(response),
                             "HTTP/1.0 %s\r\n"
                             "Content-Length: 0\r\n"
                             "Connection: close\r\n"
                             "\r\n",
                             status);

    DBG_WARN("worker", "%s: proxy replies %s", peer, status);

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
    const long long limit = net_now_ms() + LINGER_MAX_MS;

    if (shutdown(fd, SHUT_WR) == 0)
    {
        while (net_now_ms() < limit &&
               net_recv(fd, buf, sizeof(buf), stop_fd, net_now_ms() + LINGER_TIMEOUT_MS) > 0)
        {
        }
    }

    errno = saved_errno;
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

static int finish_exchange(const int client_fd, const int stop_fd, const relay_result_t result, const relay_stats_t *stats)
{
    const int err = errno;
    const char *reply = NULL;

    switch (result)
    {
    case RELAY_OK:
        return 0;
    case RELAY_CANCELED:
        break;
    case RELAY_CLIENT_CLOSED:
        DBG_WARN("worker", "%s: client disconnected during the transfer: %s", peer, ERRTEXT(err));
        break;
    case RELAY_CLIENT_TIMEOUT:
        DBG_WARN("worker", "%s: client transfer timed out", peer);
        reply = "408 Request Timeout";
        break;
    case RELAY_UPSTREAM_CLOSED:
        DBG_WARN("worker", "%s: upstream closed without a response", peer);
        reply = "502 Bad Gateway";
        break;
    case RELAY_UPSTREAM_ERROR:
        DBG_WARN("worker", "%s: upstream failed: %s", peer, ERRTEXT(err));
        reply = "502 Bad Gateway";
        break;
    case RELAY_UPSTREAM_TIMEOUT:
        DBG_WARN("worker", "%s: upstream timed out", peer);
        reply = "504 Gateway Timeout";
        break;
    case RELAY_INTERNAL_ERROR:
        DBG_ERR("worker", "%s: poll failed: %s", peer, ERRTEXT(err));
        reply = "500 Internal Server Error";
        break;
    }

    if (stats->response_bytes > 0)
        abort_on_close(client_fd);
    else if (reply)
        return send_response(client_fd, stop_fd, reply);

    errno = result == RELAY_CANCELED ? ECANCELED : err;
    return -1;
}

static int expects_continue(const http_request_t *req)
{
    const http_slice_t *value = http_find_header(req, "Expect");

    return req->version_minor >= 1 && value && value->len == 12 && strncasecmp(value->ptr, "100-continue", 12) == 0;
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

    const char *query = memchr(target.path.ptr, '?', target.path.len);
    const size_t path_len = query ? (size_t)(query - target.path.ptr) : target.path.len;

    DBG_LOG("worker", "%s: %.*s %s:%u%.*s%s (body %" PRIu64 " bytes)", peer,
            (int)req->method.len, req->method.ptr, host, (unsigned)target.port,
            (int)path_len, target.path.ptr, query ? "?..." : "", req->content_length);

    char head[FORWARD_HEAD_SIZE];
    const int head_len = forward_build_head(req, &target, "http-proxy", head, sizeof(head));
    if (head_len < 0)
        return send_response(client_fd, stop_fd, "431 Request Header Fields Too Large");

    const int upstream_fd = upstream_connect(host, target.port, stop_fd, CONNECT_TIMEOUT_MS);
    if (upstream_fd < 0)
    {
        if (errno == ECANCELED)
            return -1;

        DBG_WARN("worker", "%s: cannot connect to %s:%u: %s", peer, host, (unsigned)target.port, ERRTEXT(errno));

        return send_response(client_fd, stop_fd, errno == ETIMEDOUT ? "504 Gateway Timeout" : "502 Bad Gateway");
    }

    if (expects_continue(req) && req->body.len < req->content_length)
    {
        static const char reply[] = "HTTP/1.1 100 Continue\r\n\r\n";

        if (net_send_all(client_fd, reply, sizeof(reply) - 1, stop_fd, IDLE_TIMEOUT_MS) < 0)
        {
            const int err = errno;
            close(upstream_fd);
            errno = err;
            return -1;
        }
    }

    const relay_request_t request = {head, (size_t)head_len, req->body, req->content_length};
    relay_stats_t stats;

    const relay_result_t result = relay_exchange(client_fd, upstream_fd, stop_fd, &request, IDLE_TIMEOUT_MS, &stats);
    const int relay_errno = errno;

    uploaded = stats.body_bytes;
    relayed = stats.response_bytes;

    if (stats.status[0])
        DBG_LOG("worker", "%s: upstream status %s", peer, stats.status);

    errno = relay_errno;
    const int status = finish_exchange(client_fd, stop_fd, result, &stats);

    const int saved_errno = errno;
    close(upstream_fd);
    errno = saved_errno;

    return status;
}

int worker_serve(const int client_fd, const int stop_fd)
{
    size_t length = 0;
    char *buf = malloc(HTTP_MAX_HEAD);
    if (!buf)
        return -1;

    set_peer(client_fd);
    uploaded = 0;
    relayed = 0;
    DBG_LOG("worker", "%s: client connected", peer);

    const long long started_at = net_now_ms();
    http_request_t req;
    const long long deadline = net_now_ms() + REQUEST_TIMEOUT_MS;
    int status = -1;

    for (;;)
    {
        const ssize_t received = net_recv(client_fd, buf + length, HTTP_MAX_HEAD - length, stop_fd, deadline);

        if (received < 0)
        {
            if (errno != ECANCELED)
                DBG_WARN("worker", "%s: cannot read the request: %s", peer, ERRTEXT(errno));

            if (errno == ETIMEDOUT)
                status = send_response(client_fd, stop_fd, "408 Request Timeout");
            break;
        }

        if (received == 0)
        {
            DBG_LOG("worker", "%s: client disconnected %s", peer,
                    length == 0 ? "without sending a request" : "before the request was complete");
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
    }

    if (status < 0 && errno == ECANCELED)
    {
        DBG_LOG("worker", "%s: interrupted by server shutdown", peer);
        status = 0;
    }

    if (status < 0 && errno != EPIPE && errno != ECONNRESET && errno != ETIMEDOUT)
        DBG_ERR("worker", "%s: connection failed: %s", peer, ERRTEXT(errno));

    DBG_LOG("worker", "%s: connection closed, %" PRIu64 " body bytes received, %" PRIu64 " response bytes sent, %lld ms", peer, uploaded, relayed, net_now_ms() - started_at);

    const int saved_errno = errno;
    free(buf);
    errno = saved_errno;

    return status;
}
