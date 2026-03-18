#ifndef CLIENT_NET_H
#define CLIENT_NET_H

int connect_to_server(const char *host, int port);
void disconnect_from_server(int sockfd);

#endif
