#ifndef SERVER_H
#define SERVER_H

int start_server(int port);
void handle_client(int client_fd, const char *client_ip);

#endif
