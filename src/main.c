#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include "server.h"
#include "request.h"
#include "response.h"
#include "file.h"

#define PORT 8080
#define BUF_SIZE 8192
#define DOC_ROOT "www"

static void handle_client(int client_fd) {
    char buf[BUF_SIZE];
    int n = request_read(client_fd, buf, sizeof(buf));
    if (n <= 0) {
        return;
    }

    Request req;
    if (request_parse(buf, &req) == -1) {
        response_error(client_fd, 400, "Bad Request", DOC_ROOT);
        printf("bad request -> 400\n");
        return;
    }

    if (strcmp(req.method, "GET") != 0) {
        response_error(client_fd, 405, "Method Not Allowed", DOC_ROOT);
        printf("%s %s -> 405\n", req.method, req.path);
        return;
    }

    char filepath[FILE_PATH_MAX];
    int r = file_resolve(DOC_ROOT, req.path, filepath, sizeof(filepath));
    if (r == FILE_NOT_FOUND) {
        response_error(client_fd, 404, "Not Found", DOC_ROOT);
        printf("GET %s -> 404\n", req.path);
        return;
    }
    if (r == FILE_FORBIDDEN) {
        response_error(client_fd, 403, "Forbidden", DOC_ROOT);
        printf("GET %s -> 403\n", req.path);
        return;
    }
    if (r == FILE_BAD_PATH) {
        response_error(client_fd, 400, "Bad Request", DOC_ROOT);
        printf("GET %s -> 400\n", req.path);
        return;
    }
    if (r != FILE_OK) {
        response_error(client_fd, 500, "Internal Server Error", DOC_ROOT);
        printf("GET %s -> 500\n", req.path);
        return;
    }

    char *data = NULL;
    size_t len = 0;
    if (file_read(filepath, &data, &len) == -1) {
        response_error(client_fd, 500, "Internal Server Error", DOC_ROOT);
        printf("GET %s -> 500\n", req.path);
        return;
    }

    response_send(client_fd, 200, "OK", file_content_type(filepath), data, len);
    printf("GET %s -> 200\n", req.path);
    free(data);
}

/* runs in its own thread, one per client */
static void *client_thread(void *arg) {
    int client_fd = *(int *)arg;
    free(arg);                      /* we own this memory, release it */
    handle_client(client_fd);
    close(client_fd);
    return NULL;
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

        int *fd_ptr = malloc(sizeof(int));
        if (fd_ptr == NULL) {
            close(client_fd);
            continue;
        }
        *fd_ptr = client_fd;

        pthread_t tid;
        if (pthread_create(&tid, NULL, client_thread, fd_ptr) != 0) {
            perror("pthread_create");
            free(fd_ptr);
            close(client_fd);
            continue;
        }
        pthread_detach(tid);
    }

    close(listen_fd);
    return 0;
}