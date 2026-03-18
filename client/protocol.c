#include "protocol.h"
#include "util.h"
#include <unistd.h>

int send_message(int sockfd, Message *msg) {
    return write_all(sockfd, msg, sizeof(Message));
}

int receive_response(int sockfd, Response *resp) {
    return read_all(sockfd, resp, sizeof(Response));
}
