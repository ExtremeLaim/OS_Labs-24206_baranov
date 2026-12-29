#ifndef HTTP_PROXY_CLI_H
#define HTTP_PROXY_CLI_H

#include <stdint.h>

typedef struct ServerConfig_
{
    uint16_t port;
    int max_pconn;
} server_config_t;

/* Return:
 * 0 - to run the server,
 * 1 - if help was printed,
 * -1 - on a bad argument. */
int args_parse(server_config_t *config, int argc, char *argv[]);

#endif // HTTP_PROXY_CLI_H
