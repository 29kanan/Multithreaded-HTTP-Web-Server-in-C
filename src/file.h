#ifndef FILE_H
#define FILE_H

#include <stddef.h>

#define FILE_PATH_MAX 4096

/* result codes for file_resolve */
#define FILE_OK         0
#define FILE_NOT_FOUND  1   /* -> 404 */
#define FILE_FORBIDDEN  2   /* -> 403 */
#define FILE_BAD_PATH   3   /* -> 400 */
#define FILE_ERROR      4   /* -> 500 */

/* Turns a URL path into a real file path inside root.
   Writes it to out and returns FILE_OK, or returns an error code. */
int file_resolve(const char *root, const char *url_path, char *out, size_t out_size);

/* Returns a Content-Type string based on the file extension. */
const char *file_content_type(const char *path);

/* Reads the whole file into a malloc'd buffer.
   Returns 0 on success (caller must free *data), -1 on failure. */
int file_read(const char *path, char **data, size_t *len);

#endif