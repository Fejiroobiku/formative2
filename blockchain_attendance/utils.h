#ifndef UTILS_H
#define UTILS_H

#include <time.h>

#define MAX_STRING_LEN 256
#define MAX_HASH_LEN 65
#define MAX_TX_ID_LEN 65
#define MAX_STUDENTS 100
#define MAX_BLOCKS 1000

// Helper function to get current timestamp
long get_current_timestamp(void);

// String copy with bounds checking
void safe_strcpy(char *dest, const char *src, size_t dest_size);

// String concatenation
void safe_strcat(char *dest, const char *src, size_t dest_size);

// Clear input buffer
void clear_input_buffer(void);

// Print separator line
void print_separator(char c, int width);

#endif