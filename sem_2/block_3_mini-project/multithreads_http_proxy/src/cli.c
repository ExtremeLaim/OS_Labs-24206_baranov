#include "cli.h"
#include "debugger.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#define SERVER_PORT 8080
#define SERVER_MAXPENDINGCONN 100
#define SERVER_MAXWORKERS 32
#define LIMIT_MAXWORKERS 10000
#define MIN_PORTNUMBER 1
#define MAX_PORTNUMBER 65535

static int parse_number(const char *str, long min, long max, long *out)
{
    char *end = NULL;

    errno = 0;
    const long value = strtol(str, &end, 10);
    if (errno != 0 || end == str || *end != '\0' || value < min || value > max)
        return -1;

    *out = value;
    return 0;
}

int args_parse(server_config_t *config, int argc, char *argv[])
{
    long port = SERVER_PORT;
    long max_pconn = SERVER_MAXPENDINGCONN;
    long max_workers = SERVER_MAXWORKERS;

    if (argc > 4)
    {
        fprintf(stderr, "Usage: %s [port [max_pending_conn [max_workers]]]\n", argv[0]);
        return -1;
    }

    if (argc >= 2 && parse_number(argv[1], MIN_PORTNUMBER, MAX_PORTNUMBER, &port) < 0)
    {
        DBG_ERR("cli", "Invalid port: %s\n", argv[1]);
        return -1;
    }

    if (argc >= 3 && parse_number(argv[2], 1, INT_MAX, &max_pconn) < 0)
    {
        DBG_ERR("cli", "Invalid max pending connections: %s\n", argv[2]);
        return -1;
    }

    if (argc >= 4 && parse_number(argv[3], 1, LIMIT_MAXWORKERS, &max_workers) < 0)
    {
        DBG_ERR("cli", "Invalid max workers: %s\n", argv[3]);
        return -1;
    }

    config->port = (uint16_t)port;
    config->max_pconn = (int)max_pconn;
    config->max_workers = (unsigned int)max_workers;

    return 0;
}
