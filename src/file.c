#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <limits.h>
#include <sys/stat.h>
#include "file.h"

int file_resolve(const char *root, const char *url_path, char *out, size_t out_size) {
    char path[1100];
    size_t len = strlen(url_path);

    /* 1. basic checks, then copy so we can edit it */
    if (url_path[0] != '/' || len >= sizeof(path) - 12) {
        return FILE_BAD_PATH;
    }
    memcpy(path, url_path, len + 1);

    /* 2. cut off a query string (?a=b) or fragment (#x) */
    char *cut = strpbrk(path, "?#");
    if (cut != NULL) {
        *cut = '\0';
    }

    /* 3. a path ending in '/' means "the index page" */
    len = strlen(path);
    if (path[len - 1] == '/') {
        strcat(path, "index.html");
    }

    /* 4. the true location of the website folder */
    char root_real[PATH_MAX];
    if (realpath(root, root_real) == NULL) {
        return FILE_ERROR;
    }

    /* 5. glue root + path together */
    char candidate[PATH_MAX];
    int c = snprintf(candidate, sizeof(candidate), "%s%s", root_real, path);
    if (c < 0 || (size_t)c >= sizeof(candidate)) {
        return FILE_BAD_PATH;
    }

    /* 6. resolve ".." and symlinks */
    char resolved[PATH_MAX];
    if (realpath(candidate, resolved) == NULL) {
        if (errno == ENOENT || errno == ENOTDIR) return FILE_NOT_FOUND;
        if (errno == EACCES) return FILE_FORBIDDEN;
        return FILE_ERROR;
    }

    /* 7. SECURITY CHECK: must still be inside the website folder */
    size_t rl = strlen(root_real);
    if (strncmp(resolved, root_real, rl) != 0 ||
        (resolved[rl] != '/' && resolved[rl] != '\0')) {
        return FILE_FORBIDDEN;
    }

    /* 8. must be a normal file, not a folder */
    struct stat st;
    if (stat(resolved, &st) == -1 || !S_ISREG(st.st_mode)) {
        return FILE_NOT_FOUND;
    }

    if (strlen(resolved) >= out_size) {
        return FILE_ERROR;
    }
    strcpy(out, resolved);
    return FILE_OK;
}

const char *file_content_type(const char *path) {
    static const struct { const char *ext; const char *type; } table[] = {
        { ".html", "text/html; charset=utf-8" },
        { ".htm",  "text/html; charset=utf-8" },
        { ".css",  "text/css; charset=utf-8" },
        { ".js",   "application/javascript; charset=utf-8" },
        { ".json", "application/json" },
        { ".txt",  "text/plain; charset=utf-8" },
        { ".png",  "image/png" },
        { ".jpg",  "image/jpeg" },
        { ".jpeg", "image/jpeg" },
        { ".gif",  "image/gif" },
        { ".svg",  "image/svg+xml" },
        { ".ico",  "image/x-icon" },
    };

    const char *base = strrchr(path, '/');
    base = (base != NULL) ? base + 1 : path;

    const char *dot = strrchr(base, '.');
    if (dot != NULL) {
        for (size_t i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
            if (strcasecmp(dot, table[i].ext) == 0) {
                return table[i].type;
            }
        }
    }
    return "application/octet-stream";
}

int file_read(const char *path, char **data, size_t *len) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) {
        return -1;
    }

    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
    long size = ftell(f);
    if (size < 0) { fclose(f); return -1; }
    rewind(f);

    char *buf = malloc((size_t)size + 1);
    if (buf == NULL) { fclose(f); return -1; }

    size_t got = fread(buf, 1, (size_t)size, f);
    fclose(f);
    if (got != (size_t)size) {
        free(buf);
        return -1;
    }

    *data = buf;
    *len = got;
    return 0;
}