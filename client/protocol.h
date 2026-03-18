#ifndef CLIENT_PROTOCOL_H
#define CLIENT_PROTOCOL_H

#include "../include/protocol.h"
#include "../include/config.h"

int send_message(int sockfd, Message *msg);
int receive_response(int sockfd, Response *resp);

#endif
