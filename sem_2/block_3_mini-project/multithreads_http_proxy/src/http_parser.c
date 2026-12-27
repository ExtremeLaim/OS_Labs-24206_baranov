#include "http_parser.h"

#include <string.h>
#include <strings.h>

// <ctype.h> is locale dependent, so the character classes are explicit
static int is_digit(const unsigned char c)
{
    return c >= '0' && c <= '9';
}

static int is_alpha(const unsigned char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static int is_token(const http_slice_t s)
{
    for (size_t i = 0; i < s.len; ++i)
    {
        const unsigned char c = (unsigned char)s.ptr[i];

        if (!is_alpha(c) && !is_digit(c) && (c == '\0' || !strchr("!#$%&'*+-.^_`|~", c)))
            return 0;
    }

    return s.len > 0;
}

static int equals_nocase(const http_slice_t s, const char *str)
{
    return s.len == strlen(str) && strncasecmp(s.ptr, str, s.len) == 0;
}

/*
 * Get the next CRLF-terminated line of the head. Bare CR or LF is rejected:
 * a proxy and an origin server must not disagree on where lines end.
 */
static int next_line(const char **pos, const char *end, http_slice_t *line)
{
    const char *start = *pos;
    const char *lf = memchr(start, '\n', (size_t)(end - start));

    if (!lf || lf == start || lf[-1] != '\r')
        return -1;

    line->ptr = start;
    line->len = (size_t)(lf - start - 1);
    *pos = lf + 1;

    return memchr(line->ptr, '\r', line->len) ? -1 : 0;
}

static http_parse_result_t parse_request_line(const http_slice_t line, http_request_t *req)
{
    const char *end = line.ptr + line.len;

    const char *sp1 = memchr(line.ptr, ' ', line.len);
    if (!sp1)
        return HTTP_PARSE_BAD_REQUEST;

    const char *sp2 = memchr(sp1 + 1, ' ', (size_t)(end - sp1 - 1));
    if (!sp2)
        return HTTP_PARSE_BAD_REQUEST; // HTTP/0.9 is not supported

    req->method = (http_slice_t){line.ptr, (size_t)(sp1 - line.ptr)};
    req->target = (http_slice_t){sp1 + 1, (size_t)(sp2 - sp1 - 1)};

    if (!is_token(req->method) || req->target.len == 0)
        return HTTP_PARSE_BAD_REQUEST;

    for (size_t i = 0; i < req->target.len; ++i)
    {
        const unsigned char c = (unsigned char)req->target.ptr[i];

        if (c <= 0x20 || c >= 0x7f)
            return HTTP_PARSE_BAD_REQUEST;
    }

    const char *v = sp2 + 1;
    if (end - v != 8 || memcmp(v, "HTTP/", 5) != 0 || !is_digit((unsigned char)v[5]) ||
        v[6] != '.' || !is_digit((unsigned char)v[7]))
        return HTTP_PARSE_BAD_REQUEST;

    // HTTP/1.1 is accepted too: most clients send it by default
    if (v[5] != '1' || v[7] > '1')
        return HTTP_PARSE_BAD_VERSION;

    req->version_minor = v[7] - '0';

    return HTTP_PARSE_OK;
}

static http_parse_result_t parse_header(const http_slice_t line, http_request_t *req)
{
    const char *colon = memchr(line.ptr, ':', line.len);
    if (!colon)
        return HTTP_PARSE_BAD_REQUEST;

    // Also rejects folded lines and spaces before the colon
    const http_slice_t name = {line.ptr, (size_t)(colon - line.ptr)};
    if (!is_token(name))
        return HTTP_PARSE_BAD_REQUEST;

    const char *begin = colon + 1;
    const char *end = line.ptr + line.len;

    while (begin < end && (*begin == ' ' || *begin == '\t'))
        ++begin;
    while (end > begin && (end[-1] == ' ' || end[-1] == '\t'))
        --end;

    for (const char *p = begin; p < end; ++p)
    {
        const unsigned char c = (unsigned char)*p;

        if ((c < 0x20 && c != '\t') || c == 0x7f)
            return HTTP_PARSE_BAD_REQUEST;
    }

    if (req->header_count == HTTP_MAX_HEADERS)
        return HTTP_PARSE_HEAD_TOO_LARGE;

    req->headers[req->header_count++] =
        (http_header_t){name, {begin, (size_t)(end - begin)}};

    return HTTP_PARSE_OK;
}

static http_parse_result_t parse_content_length(http_request_t *req)
{
    int seen = 0;

    for (size_t i = 0; i < req->header_count; ++i)
    {
        const http_header_t *h = &req->headers[i];

        // Chunked bodies do not exist in HTTP/1.0
        if (equals_nocase(h->name, "Transfer-Encoding"))
            return HTTP_PARSE_NOT_IMPLEMENTED;

        if (!equals_nocase(h->name, "Content-Length"))
            continue;

        // Duplicates are a classic request smuggling vector
        if (seen || h->value.len == 0)
            return HTTP_PARSE_BAD_REQUEST;
        seen = 1;

        uint64_t value = 0;
        for (size_t j = 0; j < h->value.len; ++j)
        {
            const unsigned char c = (unsigned char)h->value.ptr[j];
            if (!is_digit(c))
                return HTTP_PARSE_BAD_REQUEST;

            const uint64_t digit = (uint64_t)(c - '0');
            if (value > (UINT64_MAX - digit) / 10)
                return HTTP_PARSE_BODY_TOO_LARGE;

            value = value * 10 + digit;
        }

        req->content_length = value;
    }

    // RFC 1945: a valid Content-Length is required for POST
    if (!seen && req->method.len == 4 && memcmp(req->method.ptr, "POST", 4) == 0)
        return HTTP_PARSE_BAD_REQUEST;

    return HTTP_PARSE_OK;
}

// Length of the head including the empty line, 0 if it is not there yet
static size_t find_head_end(const char *buf, const size_t len)
{
    for (size_t i = 3; i < len; ++i)
    {
        if (buf[i] == '\n' && memcmp(buf + i - 3, "\r\n\r", 3) == 0)
            return i + 1;
    }

    return 0;
}

http_parse_result_t http_parse_request(const char *buf, const size_t len, http_request_t *req)
{
    memset(req, 0, sizeof(*req));

    const size_t head_len = find_head_end(buf, len < HTTP_MAX_HEAD ? len : HTTP_MAX_HEAD);
    if (head_len == 0)
        return len >= HTTP_MAX_HEAD ? HTTP_PARSE_HEAD_TOO_LARGE : HTTP_PARSE_INCOMPLETE;

    const char *pos = buf;
    const char *end = buf + head_len;
    http_slice_t line;

    if (next_line(&pos, end, &line) < 0)
        return HTTP_PARSE_BAD_REQUEST;

    http_parse_result_t result = parse_request_line(line, req);
    if (result != HTTP_PARSE_OK)
        return result;

    for (;;)
    {
        if (next_line(&pos, end, &line) < 0)
            return HTTP_PARSE_BAD_REQUEST;

        if (line.len == 0)
            break;

        result = parse_header(line, req);
        if (result != HTTP_PARSE_OK)
            return result;
    }

    result = parse_content_length(req);
    if (result != HTTP_PARSE_OK)
        return result;

    req->head_len = head_len;

    const size_t available = len - head_len;
    req->body = (http_slice_t){buf + head_len,
                               available < req->content_length ? available : (size_t)req->content_length};

    return HTTP_PARSE_OK;
}

const http_slice_t *http_find_header(const http_request_t *req, const char *name)
{
    for (size_t i = 0; i < req->header_count; ++i)
    {
        if (equals_nocase(req->headers[i].name, name))
            return &req->headers[i].value;
    }

    return NULL;
}

int http_parse_target(const http_slice_t target, http_target_t *out)
{
    if (target.len <= 7 || strncasecmp(target.ptr, "http://", 7) != 0)
        return -1;

    const char *p = target.ptr + 7;
    const char *end = target.ptr + target.len;

    const char *auth_end = p;
    while (auth_end < end && *auth_end != '/' && *auth_end != '?')
        ++auth_end;

    const char *host_end;

    if (p < auth_end && *p == '[')
    {
        ++p;
        host_end = memchr(p, ']', (size_t)(auth_end - p));
        if (!host_end)
            return -1;

        out->host = (http_slice_t){p, (size_t)(host_end - p)};
        ++host_end;
    }
    else
    {
        host_end = p;
        while (host_end < auth_end && *host_end != ':')
            ++host_end;

        out->host = (http_slice_t){p, (size_t)(host_end - p)};
    }

    if (out->host.len == 0 || memchr(out->host.ptr, '@', out->host.len))
        return -1;

    unsigned long port = 80;

    if (host_end < auth_end)
    {
        if (*host_end != ':')
            return -1;

        if (host_end + 1 < auth_end)
        {
            port = 0;
            for (const char *d = host_end + 1; d < auth_end; ++d)
            {
                if (!is_digit((unsigned char)*d))
                    return -1;

                port = port * 10 + (unsigned long)(*d - '0');
                if (port > 65535)
                    return -1;
            }

            if (port == 0)
                return -1;
        }
    }

    out->port = (uint16_t)port;
    // Note: for "http://host?q" the path is "?q", prepend '/' when forwarding
    out->path = auth_end < end ? (http_slice_t){auth_end, (size_t)(end - auth_end)}
                               : (http_slice_t){"/", 1};

    return 0;
}