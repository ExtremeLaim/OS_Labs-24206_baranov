#ifndef HTTP_PROXY_WORKER_H
#define HTTP_PROXY_WORKER_H

/*
 * Create a detached worker thread for client connection.
 *
 * Returns:
 *   0 - success, makes cliients owner
 *  -1 - error
 */
int worker_start(int client_fd);

#endif // HTTP_PROXY_WORKER_H