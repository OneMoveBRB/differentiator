#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "differentiator/differentiator.h"

enum { MAX_FILE_SIZE = 64 * 1024 };

static bool ReadFile(const char* file_name, char* file_buffer);

int main(int argc, char* argv[]) {
    bool dump_tree = argc > 1 && strcmp(argv[1], "--dump") == 0;
    int  input_idx = dump_tree ? 2 : 1;
    bool read_expr = argc > input_idx && strcmp(argv[input_idx], "-e") == 0;

    if (read_expr) ++input_idx;
    if (argc != input_idx + 1) {
        fprintf(stderr, "Usage: diff [--dump] FILE | diff [--dump] -e EXPR\n");
        return 2;
    }

    char file_buffer[MAX_FILE_SIZE + 1] = {0};
    const char* input = argv[input_idx];

    if (!read_expr) {
        if (!ReadFile(input, file_buffer)) return 1;
        input = file_buffer;
    }

    char* result = DiffExpression(input, dump_tree);
    if (result == NULL) {
        fprintf(stderr, "Cannot differentiate: check expression, limits and dump permissions\n");
        return 1;
    }

    printf("%s\n", result);
    free(result);

    return 0;
}

static bool ReadFile(const char* file_name, char* file_buffer) {
    FILE* fp = fopen(file_name, "rb");
    if (fp == NULL) {
        perror(file_name);
        return false;
    }

    size_t read_cnt = fread(file_buffer, sizeof(char), MAX_FILE_SIZE + 1, fp);
    bool   read_err = ferror(fp) != 0;
    fclose(fp);

    if (read_err || read_cnt > MAX_FILE_SIZE || memchr(file_buffer, '\0', read_cnt) != NULL) {
        fprintf(stderr, "Expected text file up to 64 KiB\n");
        return false;
    }

    file_buffer[read_cnt] = '\0';

    return true;
}
