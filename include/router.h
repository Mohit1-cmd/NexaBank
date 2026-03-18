#ifndef ROUTER_H
#define ROUTER_H

#include "protocol.h"

void route_message(Message *msg, Response *resp, int client_fd);

#endif
