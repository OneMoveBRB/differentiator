#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "differentiator/differentiator.h"

enum { MAX_FILE_SIZE = 64 * 1024 };

static bool ReadFile(const char* file_name, char* file_buffer);

int main(int argc, char* argv[]) {
    DiffFormat format = DIFF_FORMAT_TEXT;

    bool dump_tree = false;
    bool read_expr = false;

    const char* variable = NULL;
    const char* input    = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--dump") == 0 && !dump_tree) {
            dump_tree = true;
        } else if (strcmp(argv[i], "--latex") == 0 && format == DIFF_FORMAT_TEXT) {
            format = DIFF_FORMAT_LATEX;
        } else if (strcmp(argv[i], "--var") == 0 && variable == NULL && i + 1 < argc) {
            variable = argv[++i];
        } else if (strcmp(argv[i], "-e") == 0 && input == NULL && i + 1 < argc) {
            read_expr = true;
            input = argv[++i];
        } else if (argv[i][0] != '-' && input == NULL) {
            input = argv[i];
        } else {
            goto usage;
        }
    }

    if (input == NULL) goto usage;

    char file_buffer[MAX_FILE_SIZE + 1] = {0};

    if (!read_expr) {
        if (!ReadFile(input, file_buffer)) return 1;
        input = file_buffer;
    }

    char* result = DiffExpressionWithFormat(input, variable, dump_tree, format);
    if (result == NULL) {
        DiffError error = DiffGetLastError();
        fprintf(stderr, "%s", error.message);
        if (error.position != DIFF_NO_POSITION) {
            fprintf(stderr, " (byte %zu)", error.position);
        }
        if (error.code == DIFF_AMBIGUOUS_VARIABLE) {
            fprintf(stderr, ". Use --var NAME");
        }
        fprintf(stderr, "\n");
        return 1;
    }

    printf("%s\n", result);
    free(result);

    return 0;

usage:
    fprintf(stderr, "Usage: diff [--latex] [--dump] [--var NAME] (FILE | -e EXPR)\n");
    return 2;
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
