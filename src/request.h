#ifndef REQUEST_H
#define REQUEST_H

#include <stddef.h>

#define METHOD_MAX  8
#define PATH_MAX_LEN 1024
#define VERSION_MAX 16

typedef struct {
    char method[METHOD_MAX];
    char path[PATH_MAX_LEN];
    char version[VERSION_MAX];
} Request;

/* Reads from the client until the end of the headers (\r\n\r\n),
   the buffer is full, or the connection closes.
   Returns the number of bytes read, or -1 on error. */
int request_read(int client_fd, char *buf, size_t size);

/* Parses the first line of the request into req.
   Returns 0 on success, -1 if the request is malformed. */
int request_parse(const char *buf, Request *req);

#endif