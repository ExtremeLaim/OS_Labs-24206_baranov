#ifndef HTTP_PROXY_NETIO_H
#define HTTP_PROXY_NETIO_H

#include <stddef.h>
#include <sys/types.h>

long long net_now_ms(void);

int net_wait(const int fd, const short events, const long long deadline);

ssize_t net_recv(const int fd, char *buf, const size_t size, const long long deadline);

int net_send_all(const int fd, const char *data, size_t len);

#endif // HTTP_PROXY_NETIO_H
