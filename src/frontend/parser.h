#ifndef PARSER_H
#define PARSER_H

#include "ast/diff_tree.h"

typedef enum {
    LEX_UNDEF   = 0,
    LEX_SUCCESS = 1,
    LEX_FAILURE = 2
} LexStatus;

DiffTree* ParseFileBuffer(const char* file_buffer);

#endif /* PARSER_H */
