#ifndef SERVER_H
#define SERVER_H

/* Creates a socket, binds it to the port and starts listening.
   Returns the listening socket's file descriptor, or -1 on failure. */
int server_start(int port);

int server_accept(int listen_fd);

#endif