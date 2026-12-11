#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "server.h"
#include "request.h"
#include "response.h"

#define PORT 8080
#define BUF_SIZE 8192

int main(void) {
    int listen_fd = server_start(PORT);
    if (listen_fd == -1) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }

    printf("Listening on port %d\n", PORT);

    while (1) {
        int client_fd = server_accept(listen_fd);
        if (client_fd == -1) {
            continue;
        }

        char buf[BUF_SIZE];
        int n = request_read(client_fd, buf, sizeof(buf));
        if (n > 0) {
            Request req;
            if (request_parse(buf, &req) == -1) {
                const char *msg = "400 Bad Request\n";
                response_send(client_fd, 400, "Bad Request",
                              "text/plain", msg, strlen(msg));
                printf("bad request\n");
            } else {
                printf("method=%s path=%s version=%s\n",
                       req.method, req.path, req.version);

                char body[1200];
                int len = snprintf(body, sizeof(body),
                                   "You asked for: %s\n", req.path);
                response_send(client_fd, 200, "OK",
                              "text/plain", body, (size_t)len);
            }
        }

        close(client_fd);
    }

    close(listen_fd);
    return 0;
}