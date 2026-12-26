#include "worker.h"

#include <unistd.h>
#include <sys/socket.h>
#include <errno.h>

#define CLIENT_BUF_SIZE 4096

int worker_serve(const int client_fd)
{
    char buf[CLIENT_BUF_SIZE];

    for (;;)
    {
        const ssize_t received = recv(client_fd, buf, sizeof(buf), 0);

        if (received == 0)
            return 0;

        if (received < 0)
        {
            if (errno == EINTR)
                continue;

            return -1;
        }
    }

    return 0;
}