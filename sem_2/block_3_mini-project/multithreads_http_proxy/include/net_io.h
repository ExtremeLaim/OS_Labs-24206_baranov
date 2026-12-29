#ifndef HTTP_PROXY_NETIO_H
#define HTTP_PROXY_NETIO_H

#include <stddef.h>
#include <sys/types.h>

long long net_now_ms(void);

void net_keepalive(const int fd);

int net_wait(const int fd, const short events, const int stop_fd, const int watch_fd, const long long deadline);

ssize_t net_recv(const int fd, void *buf, const size_t size, const int stop_fd, const long long deadline);

int net_send_all(const int fd, const void *data, size_t len, const int stop_fd, const int idle_ms);

#endif // HTTP_PROXY_NETIO_H
