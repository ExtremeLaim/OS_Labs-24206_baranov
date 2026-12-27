#ifndef HTTP_PROXY_CLIENT_H
#define HTTP_PROXY_CLIENT_H

#include <stdint.h>

/*
 * Resolve host and connect to the first address that answers.
 *
 * Returns a non-blocking socket, or -1 with errno set.
 */
int upstream_connect(const char *host, uint16_t port, int stop_fd, int timeout_ms); // maybe rename to upstream??

#endif // HTTP_PROXY_CLIENT_H
