#ifndef CLIENT_UTIL_H
#define CLIENT_UTIL_H


#include <sys/types.h>

ssize_t read_all(int fd, void *buf, size_t count);
ssize_t write_all(int fd, const void *buf, size_t count);
void clear_input_buffer();
void print_separator();
void display_session_timeout_info();
int read_positive_double(double *value, const char *prompt);
int read_positive_int(int *value, const char *prompt);



#endif
