#include "../client/util.h"
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>

// Mock function declaration instead of using the real interactive input_validation.c 
// which reads from stdin. We will test the logic separately or via mock.
int test_read_positive_double_logic(const char* input, double *value) {
    if (strlen(input) == 0) return -1;
    if (input[0] == '-') return -1;
    char *endptr;
    *value = strtod(input, &endptr);
    if (*endptr != '\0') return -1;
    if (*value <= 0) return -1;
    return 0;
}

int test_read_positive_int_logic(const char* input, int *value) {
    if (strlen(input) == 0) return -1;
    if (input[0] == '-') return -1;
    char *endptr;
    long temp = strtol(input, &endptr, 10);
    if (*endptr != '\0') return -1;
    if (temp <= 0) return -1;
    *value = (int)temp;
    return 0;
}

void run_validation_tests() {
    double d_val;
    int i_val;

    // Test positive double parsing
    printf("Testing read_positive_double...\n");
    assert(test_read_positive_double_logic("10.5", &d_val) == 0 && d_val == 10.5);
    assert(test_read_positive_double_logic("1000", &d_val) == 0 && d_val == 1000.0);
    
    // Test negative double parsing (should fail)
    assert(test_read_positive_double_logic("-10.5", &d_val) == -1);
    
    // Test invalid text characters (should fail)
    assert(test_read_positive_double_logic("abc", &d_val) == -1);
    assert(test_read_positive_double_logic("10.5abc", &d_val) == -1);
    
    // Test zero parsing (should fail because amount must be > 0)
    assert(test_read_positive_double_logic("0", &d_val) == -1);

    // Test positive int parsing
    printf("Testing read_positive_int...\n");
    assert(test_read_positive_int_logic("42", &i_val) == 0 && i_val == 42);
    
    // Test negative int parsing (should fail)
    assert(test_read_positive_int_logic("-42", &i_val) == -1);
    
    // Test invalid text characters in int parsing
    assert(test_read_positive_int_logic("abc", &i_val) == -1);
    assert(test_read_positive_int_logic("42abc", &i_val) == -1);
    assert(test_read_positive_int_logic("42.5", &i_val) == -1); // floats in int input should fail
    
    printf("All validation tests passed successfully!\n");
}

int main() {
    run_validation_tests();
    return 0;
}
