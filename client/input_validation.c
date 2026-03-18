#include "util.h"
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>

int read_positive_double(double *value, const char *prompt) {
    char input[100];
    
    printf("%s", prompt);
    if (fgets(input, sizeof(input), stdin) == NULL) {
        return -1;
    }
    
    // Remove newline
    input[strcspn(input, "\n")] = 0;
    
    // Check for empty input
    if (strlen(input) == 0) {
        return -1;
    }
    
    // Check for negative sign
    if (input[0] == '-') {
        printf("\nNegative values are not allowed.\n");
        return -1;
    }
    
    // Try to parse
    char *endptr;
    *value = strtod(input, &endptr);
    
    // Check if entire string was parsed
    if (*endptr != '\0') {
        printf("\nInvalid number format.\n");
        return -1;
    }
    
    // Check if positive
    if (*value <= 0) {
        printf("\nValue must be greater than zero.\n");
        return -1;
    }
    
    return 0;
}

int read_positive_int(int *value, const char *prompt) {
    char input[100];
    
    printf("%s", prompt);
    if (fgets(input, sizeof(input), stdin) == NULL) {
        return -1;
    }
    
    // Remove newline
    input[strcspn(input, "\n")] = 0;
    
    // Check for empty input
    if (strlen(input) == 0) {
        return -1;
    }
    
    // Check for negative sign
    if (input[0] == '-') {
        printf("\nNegative values are not allowed.\n");
        return -1;
    }
    
    // Try to parse
    char *endptr;
    long temp = strtol(input, &endptr, 10);
    
    // Check if entire string was parsed
    if (*endptr != '\0') {
        printf("\nInvalid number format.\n");
        return -1;
    }
    
    // Check if positive
    if (temp <= 0) {
        printf("\nValue must be greater than zero.\n");
        return -1;
    }
    
    *value = (int)temp;
    return 0;
}
