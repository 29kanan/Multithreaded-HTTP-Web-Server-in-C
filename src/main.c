#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "server.h"
#include "request.h"
#include "response.h"
#include "file.h"

#define PORT 8080
#define BUF_SIZE 8192
#define DOC_ROOT "www"

/* temporary: part 7 replaces this with proper error pages */
static void send_error(int fd, int status, const char *reason) {
    char body[128];
    int len = snprintf(body, sizeof(body), "%d %s\n", status, reason);
    response_send(fd, status, reason, "text/plain", body, (size_t)len);
}

static void handle_client(int client_fd) {
    char buf[BUF_SIZE];
    int n = request_read(client_fd, buf, sizeof(buf));
    if (n <= 0) {
        return;
    }

    Request req;
    if (request_parse(buf, &req) == -1) {
        send_error(client_fd, 400, "Bad Request");
        printf("bad request -> 400\n");
        return;
    }

    if (strcmp(req.method, "GET") != 0) {
        send_error(client_fd, 405, "Method Not Allowed");
        printf("%s %s -> 405\n", req.method, req.path);
        return;
    }

    char filepath[FILE_PATH_MAX];
    int r = file_resolve(DOC_ROOT, req.path, filepath, sizeof(filepath));
    if (r == FILE_NOT_FOUND) {
        send_error(client_fd, 404, "Not Found");
        printf("GET %s -> 404\n", req.path);
        return;
    }
    if (r == FILE_FORBIDDEN) {
        send_error(client_fd, 403, "Forbidden");
        printf("GET %s -> 403\n", req.path);
        return;
    }
    if (r == FILE_BAD_PATH) {
        send_error(client_fd, 400, "Bad Request");
        printf("GET %s -> 400\n", req.path);
        return;
    }
    if (r != FILE_OK) {
        send_error(client_fd, 500, "Internal Server Error");
        printf("GET %s -> 500\n", req.path);
        return;
    }

    char *data = NULL;
    size_t len = 0;
    if (file_read(filepath, &data, &len) == -1) {
        send_error(client_fd, 500, "Internal Server Error");
        printf("GET %s -> 500\n", req.path);
        return;
    }

    response_send(client_fd, 200, "OK", file_content_type(filepath), data, len);
    printf("GET %s -> 200\n", req.path);
    free(data);
}

int main(void) {
    int listen_fd = server_start(PORT);
    if (listen_fd == -1) {
        fprintf(stderr, "Failed to start server\n");
        return 1;
    }

    printf("Listening on port %d, serving ./%s\n", PORT, DOC_ROOT);

    while (1) {
        int client_fd = server_accept(listen_fd);
        if (client_fd == -1) {
            continue;
        }
        handle_client(client_fd);
        close(client_fd);
    }

    close(listen_fd);
    return 0;
}