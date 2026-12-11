#include <stdio.h>
#include <errno.h>
#include <sys/socket.h>
#include "response.h"

/* send() may send fewer bytes than asked, so keep going until all are sent */
static int send_all(int fd, const char *data, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(fd, data + sent, len - sent, MSG_NOSIGNAL);
        if (n == -1) {
            if (errno == EINTR) {
                continue;       /* interrupted by a signal, just retry */
            }
            return -1;
        }
        sent += (size_t)n;
    }
    return 0;
}

int response_send(int client_fd, int status, const char *reason,
                  const char *content_type, const char *body, size_t body_len) {
    char header[512];
    int h = snprintf(header, sizeof(header),
                     "HTTP/1.1 %d %s\r\n"
                     "Content-Type: %s\r\n"
                     "Content-Length: %zu\r\n"
                     "Connection: close\r\n"
                     "\r\n",
                     status, reason, content_type, body_len);
    if (h < 0 || (size_t)h >= sizeof(header)) {
        return -1;
    }

    if (send_all(client_fd, header, (size_t)h) == -1) {
        return -1;
    }
    if (body_len > 0 && send_all(client_fd, body, body_len) == -1) {
        return -1;
    }
    return 0;
}