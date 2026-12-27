#ifndef HTTP_PROXY_FORWARD_H
#define HTTP_PROXY_FORWARD_H

#include "http_parser.h"

#include <stddef.h>

#define FORWARD_HEAD_SIZE (HTTP_MAX_HEAD + 512)

/*
 * Build the head of the request for the origin server (the body is sent
 * separately). via is the name of this proxy for the Via header.
 *
 * Returns the length, or -1 if it does not fit.
 */
int forward_build_head(const http_request_t *req, const http_target_t *target,
                       const char *via, char *out, size_t size);

#endif // HTTP_PROXY_FORWARD_H
