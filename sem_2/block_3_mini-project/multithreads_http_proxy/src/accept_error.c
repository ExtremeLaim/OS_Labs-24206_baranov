#include "accept_error.h"

#include <errno.h>

accept_error_t check_accept_error(const int err)
{
    if (err == EAGAIN || err == EWOULDBLOCK)
        return ACCEPT_ERROR_RETRY;

    switch (err)
    {
    case EINTR:
    case EPERM:
    case ECONNABORTED:
    case ENETDOWN:
    case EPROTO:
    case ENOPROTOOPT:
    case EHOSTDOWN:
    case ENONET:
    case EHOSTUNREACH:
    case EOPNOTSUPP:
    case ENETUNREACH:
        return ACCEPT_ERROR_RETRY;

    case ENOBUFS:
    case ENOMEM:
    case EMFILE:
    case ENFILE:
        return ACCEPT_ERROR_WAITRET;

    default:
        return ACCEPT_ERROR_FATAL;
    }
}
