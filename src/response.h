#ifndef RESPONSE_H
#define RESPONSE_H

#include <stddef.h>

/* Sends a complete HTTP response: status line, headers and body.
   Returns 0 on success, -1 on failure. */
int response_send(int client_fd, int status, const char *reason,
                  const char *content_type, const char *body, size_t body_len);

#endif