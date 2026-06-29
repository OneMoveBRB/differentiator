#ifndef PARSER_H
#define PARSER_H

#include "tokens/token_def.h"

typedef enum {
    LEX_UNDEF   = 0,
    LEX_SUCCESS = 1,
    LEX_FAILURE = 2
} LexStatus;

Token* LexicalAnalysis(char* file_buffer);

#endif /* PARSER_H */
