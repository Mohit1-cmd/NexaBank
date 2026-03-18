#include "protocol.h"
#include <unistd.h>
#include <string.h>
#include <errno.h>

static ssize_t write_full(int fd, const void *buf, size_t n) {
    size_t nleft = n;
    const char *ptr = buf;
    ssize_t nwritten;

    while (nleft > 0) {
        if ((nwritten = write(fd, ptr, nleft)) <= 0) {
            if (nwritten < 0 && errno == EINTR)
                nwritten = 0;       // and call write() again
            else
                return -1;          // error
        }
        nleft -= nwritten;
        ptr   += nwritten;
    }
    return n;
}

static ssize_t read_full(int fd, void *buf, size_t n) {
    size_t nleft = n;
    char *ptr = buf;
    ssize_t nread;

    while (nleft > 0) {
        if ((nread = read(fd, ptr, nleft)) < 0) {
            if (errno == EINTR)
                nread = 0;          // and call read() again
            else
                return -1;
        } else if (nread == 0)
            break;                  // EOF

        nleft -= nread;
        ptr   += nread;
    }
    return n - nleft;               // return >= 0
}

int send_message(int fd, Message *msg) {
    return write_full(fd, msg, sizeof(Message)) == sizeof(Message) ? 0 : -1;
}

int receive_message(int fd, Message *msg) {
    return read_full(fd, msg, sizeof(Message)) == sizeof(Message) ? 0 : -1;
}

int send_response(int fd, Response *resp) {
    return write_full(fd, resp, sizeof(Response)) == sizeof(Response) ? 0 : -1;
}

int receive_response(int fd, Response *resp) {
    return read_full(fd, resp, sizeof(Response)) == sizeof(Response) ? 0 : -1;
}
