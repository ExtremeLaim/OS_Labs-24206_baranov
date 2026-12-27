#ifndef HTTP_PROXY_WORKER_H
#define HTTP_PROXY_WORKER_H

int worker_serve(int client_fd, int stop_fd);

#endif // HTTP_PROXY_WORKER_H