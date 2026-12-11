#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include "request.h"

int request_read(int client_fd, char *buf, size_t size) {
    size_t total = 0;

    while (total < size - 1) {
        ssize_t n = recv(client_fd, buf + total, size - 1 - total, 0);
        if (n == -1) {
            perror("recv");
            return -1;
        }
        if (n == 0) {
            break;              /* client closed the connection */
        }

        total += (size_t)n;
        buf[total] = '\0';      /* keep it a valid C string */

        if (strstr(buf, "\r\n\r\n") != NULL) {
            break;              /* headers are complete */
        }
    }

    buf[total] = '\0';
    return (int)total;
}

int request_parse(const char *buf, Request *req) {
    /* 1. find the end of the first line */
    const char *eol = strstr(buf, "\r\n");
    if (eol == NULL) {
        return -1;
    }

    /* 2. copy only that line into a small buffer */
    char line[1200];
    size_t len = (size_t)(eol - buf);
    if (len >= sizeof(line)) {
        return -1;
    }
    memcpy(line, buf, len);
    line[len] = '\0';

    /* 3. split it into three words, with length limits */
    if (sscanf(line, "%7s %1023s %15s", req->method, req->path, req->version) != 3) {
        return -1;
    }

    /* 4. the version must start with "HTTP/" */
    if (strncmp(req->version, "HTTP/", 5) != 0) {
        return -1;
    }

    return 0;
}