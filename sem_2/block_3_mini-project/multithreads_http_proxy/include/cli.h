#ifndef HTTP_PROXY_CLI_H
#define HTTP_PROXY_CLI_H

#include <stdint.h>

typedef struct ServerConfig_
{
    uint16_t port;
    int max_pconn;
    unsigned int max_workers;
} server_config_t;

int args_parse(server_config_t *config, int argc, char *argv[]);

#endif // HTTP_PROXY_CLI_H
