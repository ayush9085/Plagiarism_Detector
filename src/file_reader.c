// file_reader.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "file_reader.h"

#define MAX_FILE_SIZE (5 * 1024 * 1024)   // 5 MB limit for safety

/* Check if file exists and is readable */
int file_exists_and_readable(const char *path) {
    if (path == NULL || strlen(path) == 0) return 0;

    FILE *f = fopen(path, "r");
    if (!f) return 0;

    fclose(f);
    return 1;
}

/* Get file size in bytes */
long file_size_bytes(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;

    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return -1;
    }

    long size = ftell(f);
    fclose(f);

    return size;
}

/* Read entire file into a malloc'd buffer */
char *read_file_text(const char *path) {
    if (!file_exists_and_readable(path)) {
        printf("Error: File '%s' does not exist or cannot be read.\n", path);
        return NULL;
    }

    long size = file_size_bytes(path);

    if (size < 0) {
        printf("Error: Could not determine file size for '%s'\n", path);
        return NULL;
    }

    if (size == 0) {
        printf("Warning: File '%s' is empty. Skipping.\n", path);
        return NULL;
    }

    if (size > MAX_FILE_SIZE) {
        printf("Error: File '%s' is too large (%ld bytes).\n", path, size);
        printf("Please provide a file smaller than %d bytes.\n", MAX_FILE_SIZE);
        return NULL;
    }

    FILE *f = fopen(path, "r");
    if (!f) {
        printf("Error: Could not open '%s' for reading.\n", path);
        return NULL;
    }

    char *buffer = (char *)malloc(size + 1);
    if (!buffer) {
        fclose(f);
        printf("Error: Memory allocation failed while reading '%s'.\n", path);
        return NULL;
    }

    size_t read_bytes = fread(buffer, 1, size, f);
    buffer[read_bytes] = '\0';

    fclose(f);
    return buffer;
}
