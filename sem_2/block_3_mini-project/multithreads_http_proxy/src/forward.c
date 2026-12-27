#include "forward.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

static int same_name(const http_slice_t a, const char *b, const size_t b_len)
{
    return a.len == b_len && strncasecmp(a.ptr, b, b_len) == 0;
}

// Is name one of the comma-separated options of any Connection header?
static int listed_in_connection(const http_request_t *req, const http_slice_t name)
{
    for (size_t i = 0; i < req->header_count; ++i)
    {
        if (!same_name(req->headers[i].name, "Connection", 10))
            continue;

        const char *p = req->headers[i].value.ptr;
        const char *end = p + req->headers[i].value.len;

        while (p < end)
        {
            while (p < end && (*p == ',' || *p == ' ' || *p == '\t'))
                ++p;

            const char *start = p;
            while (p < end && *p != ',' && *p != ' ' && *p != '\t')
                ++p;

            if (same_name(name, start, (size_t)(p - start)))
                return 1;
        }
    }

    return 0;
}

static int is_dropped(const http_request_t *req, const http_slice_t name)
{
    // Body framing must survive even if "Connection: Content-Length" is sent
    if (same_name(name, "Content-Length", 14))
        return 0;

    // Hop-by-hop headers, plus Host which is rebuilt from the target
    static const char *const dropped[] = {
        "Host", "Connection", "Proxy-Connection", "Keep-Alive", "Proxy-Authenticate",
        "Proxy-Authorization", "TE", "Trailer", "Transfer-Encoding", "Upgrade", "Expect"};

    for (size_t i = 0; i < sizeof(dropped) / sizeof(*dropped); ++i)
    {
        if (same_name(name, dropped[i], strlen(dropped[i])))
            return 1;
    }

    return listed_in_connection(req, name);
}

__attribute__((format(printf, 4, 5))) static int append(char *out, const size_t size, size_t *len, const char *format, ...)
{
    va_list args;

    va_start(args, format);
    const int n = vsnprintf(out + *len, size - *len, format, args);
    va_end(args);

    if (n < 0 || (size_t)n >= size - *len)
        return -1;

    *len += (size_t)n;
    return 0;
}

int forward_build_head(const http_request_t *req, const http_target_t *target, const char *via, char *out, const size_t size)
{
    size_t len = 0;
    const int ipv6 = memchr(target->host.ptr, ':', target->host.len) != NULL;

    // An origin server expects only the path, not the absolute URL
    if (append(out, size, &len, "%.*s %s%.*s HTTP/1.0\r\nHost: %s%.*s%s",
               (int)req->method.len, req->method.ptr,
               target->path.ptr[0] == '?' ? "/" : "",
               (int)target->path.len, target->path.ptr,
               ipv6 ? "[" : "", (int)target->host.len, target->host.ptr, ipv6 ? "]" : "") < 0)
        return -1;

    if (target->port != 80 && append(out, size, &len, ":%u", (unsigned)target->port) < 0)
        return -1;

    if (append(out, size, &len, "\r\n") < 0)
        return -1;

    for (size_t i = 0; i < req->header_count; ++i)
    {
        const http_header_t *h = &req->headers[i];

        if (is_dropped(req, h->name))
            continue;

        if (append(out, size, &len, "%.*s: %.*s\r\n",
                   (int)h->name.len, h->name.ptr, (int)h->value.len, h->value.ptr) < 0)
            return -1;
    }

    if (append(out, size, &len, "Connection: close\r\nVia: 1.%d %s\r\n\r\n",
               req->version_minor, via) < 0)
        return -1;

    return (int)len;
}
