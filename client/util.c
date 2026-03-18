#include "util.h"
#include <unistd.h>
#include <stdio.h>
#include <errno.h>

ssize_t read_all(int fd, void *buf, size_t count) {
    size_t total = 0;
    ssize_t n;
    char *ptr = (char *)buf;
    
    while (total < count) {
        n = read(fd, ptr + total, count - total);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) break;
        total += n;
    }
    return total;
}

ssize_t write_all(int fd, const void *buf, size_t count) {
    size_t total = 0;
    ssize_t n;
    const char *ptr = (const char *)buf;
    
    while (total < count) {
        n = write(fd, ptr + total, count - total);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        total += n;
    }
    return total;
}

void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void print_separator() {
    printf("================================================\n");
}

void display_session_timeout_info() {
    printf("\n Session Security:\n");
    printf("   Your session will expire after 30 minutes of inactivity.\n");
    printf("   Please logout when you're done for security.\n");
}
