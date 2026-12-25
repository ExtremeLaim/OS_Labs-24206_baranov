#include "accept_error.h"

#include <errno.h>

accept_error_t check_accept_error(const int err)
{
    switch (err)
    {
    case EAGAIN: // same as EWOULDBLOCK
    case ECONNABORTED:
    case EINTR:
    case ENOBUFS:
    case ENOMEM:
    case EMFILE:
    case ENFILE:
        return ACCEPT_ERROR_RETRY;

    default:
        return ACCEPT_ERROR_FATAL;
    }
}