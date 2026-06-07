#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

long get_current_timestamp(void) {
    return (long)time(NULL);
}

void safe_strcpy(char *dest, const char *src, size_t dest_size) {
    if (dest && src && dest_size > 0) {
        strncpy(dest, src, dest_size - 1);
        dest[dest_size - 1] = '\0';
    }
}

void safe_strcat(char *dest, const char *src, size_t dest_size) {
    if (dest && src && dest_size > 0) {
        size_t len = strlen(dest);
        if (len < dest_size - 1) {
            strncat(dest, src, dest_size - len - 1);
        }
    }
}

void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void print_separator(char c, int width) {
    for (int i = 0; i < width; i++) {
        putchar(c);
    }
    putchar('\n');
}