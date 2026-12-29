#include "cli.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SERVER_PORT 80
#define SERVER_MAXPENDINGCONN 100
#define MIN_PORTNUMBER 1
#define MAX_PORTNUMBER 65535

static int parse_number(const char *str, long min, long max, long *out)
{
    char *end = NULL;

    errno = 0;
    const long value = strtol(str, &end, 10);
    if (errno != 0 || end == str || *end != '\0' || value < min || value > max) // man чекай
        return -1;

    *out = value;
    return 0;
}

static void print_usage(FILE *out, const char *name)
{
    fprintf(out,
            "Usage: %s [port [max_pending_conn]]\n"
            "       %s -h | --help\n"
            "\n"
            "Multithreaded HTTP/1.0 proxy.\n"
            "\n"
            "  port              port to listen on, (%d, %d) (default: %d)\n"
            "  max_pending_conn  length of the listen() queue (default: %d)\n"
            "  -h, --help        show this help and exit\n"
            "\n"
            "Example: %s 8080 curl -x http://127.0.0.1:8080 http://example.com/\n",
            name, name, MIN_PORTNUMBER, MAX_PORTNUMBER, SERVER_PORT, SERVER_MAXPENDINGCONN, name);
}

int args_parse(server_config_t *config, int argc, char *argv[])
{
    long port = SERVER_PORT;
    long max_pconn = SERVER_MAXPENDINGCONN;

    for (int i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0)
        {
            print_usage(stdout, argv[0]);
            return 1;
        }
    }

    if (argc > 3)
    {
        print_usage(stderr, argv[0]);
        return -1;
    }

    if (argc >= 2 && parse_number(argv[1], MIN_PORTNUMBER, MAX_PORTNUMBER, &port) < 0)
    {
        fprintf(stderr, "Invalid port: %s\n", argv[1]);
        return -1;
    }

    if (argc >= 3 && parse_number(argv[2], 1, INT_MAX, &max_pconn) < 0)
    {
        fprintf(stderr, "Invalid max pending connections: %s\n", argv[2]);
        return -1;
    }

    config->port = (uint16_t)port;
    config->max_pconn = (int)max_pconn;

    return 0;
}