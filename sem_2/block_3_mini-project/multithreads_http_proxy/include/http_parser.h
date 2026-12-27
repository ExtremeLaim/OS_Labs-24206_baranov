#ifndef HTTP_PROXY_HTTPPARSER_H
#define HTTP_PROXY_HTTPPARSER_H

#include <stddef.h>
#include <stdint.h>

#define HTTP_MAX_HEAD 8192 // request line + headers + final CRLF
#define HTTP_MAX_HEADERS 64

/* A fragment of the request buffer. NOT null-terminated, owns nothing. */
typedef struct HttpSlice_
{
    const char *ptr;
    size_t len;
} http_slice_t;

typedef struct HttpHeader_
{
    http_slice_t name;
    http_slice_t value; // without surrounding spaces and tabs
} http_header_t;

typedef struct HttpRequest_
{
    http_slice_t method;
    http_slice_t target;
    int version_minor; // HTTP/1.<version_minor>

    http_header_t headers[HTTP_MAX_HEADERS];
    size_t header_count;

    size_t head_len; // 0 until the whole head has been parsed
    uint64_t content_length;
    http_slice_t body; // only the part that is already in the buffer
} http_request_t;

typedef struct HttpTarget_
{
    http_slice_t host; // IPv6 literals without brackets
    uint16_t port;
    http_slice_t path; // path and query; "/" if absent
} http_target_t;

typedef enum HttpParseResult_
{
    HTTP_PARSE_OK,
    HTTP_PARSE_INCOMPLETE,      // read more data and call again
    HTTP_PARSE_BAD_REQUEST,     // 400
    HTTP_PARSE_HEAD_TOO_LARGE,  // 431
    HTTP_PARSE_BODY_TOO_LARGE,  // 413: Content-Length does not fit in 64 bits
    HTTP_PARSE_NOT_IMPLEMENTED, // 501
    HTTP_PARSE_BAD_VERSION      // 505
} http_parse_result_t;

/*
 * Parse a request from the first len bytes of buf.
 *
 * Stateless: pass the whole accumulated data every time. All slices point
 * into buf and become invalid if it is moved or changed.
 *
 * HTTP_PARSE_OK is returned as soon as the head is complete. The rest of
 * the body (content_length - body.len bytes) has to be read by the caller.
 * Bytes following the body are ignored (one request per connection).
 */
http_parse_result_t http_parse_request(const char *buf, size_t len, http_request_t *req);

/* Case-insensitive lookup of the first header with this name, or NULL. */
const http_slice_t *http_find_header(const http_request_t *req, const char *name);

/*
 * Split an absolute "http://host[:port][/path]" target, the form clients
 * use with a proxy. Returns 0 on success, -1 otherwise.
 */
int http_parse_target(http_slice_t target, http_target_t *out);

#endif // HTTP_PROXY_HTTPPARSER_H