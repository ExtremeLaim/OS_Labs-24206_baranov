#ifndef HTTP_PROXY_ACCEPTERROR_H
#define HTTP_PROXY_ACCEPTERROR_H

typedef enum AcceptError_
{
    ACCEPT_ERROR_RETRY,
    ACCEPT_ERROR_WAITRET,
    ACCEPT_ERROR_FATAL
} accept_error_t;

accept_error_t check_accept_error(const int err);

#endif // HTTP_PROXY_ACCEPTERROR_H
