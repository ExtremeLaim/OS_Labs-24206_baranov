#ifndef HTTP_PROXY_RELAY_H
#define HTTP_PROXY_RELAY_H

#include "http_parser.h"

#include <stddef.h>
#include <stdint.h>

typedef enum RelayResult_
{
    RELAY_OK,              // the whole response has reached the client
    RELAY_CANCELED,        // server shutdown
    RELAY_CLIENT_CLOSED,   // the client went away, errno is set
    RELAY_CLIENT_TIMEOUT,  // the client stopped sending or reading
    RELAY_UPSTREAM_CLOSED, // closed without any response
    RELAY_UPSTREAM_ERROR,  // errno is set
    RELAY_UPSTREAM_TIMEOUT,
    RELAY_INTERNAL_ERROR // errno is set
} relay_result_t;

typedef struct RelayRequest_
{
    const char *head; // rewritten request head for the origin server
    size_t head_len;
    http_slice_t body_prefix; // body bytes received together with the head
    uint64_t content_length;  // of the whole body
} relay_request_t;

typedef struct RelayStats_
{
    uint64_t body_bytes;     // request body received from the client
    uint64_t response_bytes; // delivered to the client
    char status[4];          // upstream status code, "" if unknown
} relay_stats_t;

relay_result_t relay_exchange(int client_fd, int upstream_fd, int stop_fd,
                              const relay_request_t *request, int idle_ms,
                              relay_stats_t *stats);

#endif // HTTP_PROXY_RELAY_H
