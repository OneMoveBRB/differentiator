#ifndef DIFFERENTIATOR_H
#define DIFFERENTIATOR_H

#include <stddef.h>

typedef enum {
    DIFF_OK = 0,
    DIFF_INVALID_INPUT,
    DIFF_INVALID_VARIABLE,
    DIFF_AMBIGUOUS_VARIABLE,
    DIFF_LEXICAL_ERROR,
    DIFF_SYNTAX_ERROR,
    DIFF_UNKNOWN_FUNCTION,
    DIFF_TOKEN_LIMIT,
    DIFF_MEMORY_ERROR,
    DIFF_DOMAIN_ERROR,
    DIFF_RANGE_ERROR,
    DIFF_DUMP_ERROR,
    DIFF_INVALID_FORMAT,
    DIFF_INVALID_DUMP
} DiffErrorCode;

#define DIFF_NO_POSITION ((size_t)-1)

typedef struct {
    DiffErrorCode code;
    size_t        position;  // Zero-based byte offset in expression or DIFF_NO_POSITION.
    const char*   message;   // Static string, never freed by the caller.
} DiffError;

typedef enum {
    DIFF_FORMAT_TEXT,
    DIFF_FORMAT_LATEX
} DiffFormat;

typedef enum {
    DIFF_DUMP_NONE           = -1,
    DIFF_DUMP_ALL            =  0,
    DIFF_DUMP_ORIGINAL       =  1,
    DIFF_DUMP_DIFFERENTIATED =  2,
    DIFF_DUMP_OPTIMIZED      =  3
} DiffDump;

char* DiffExpression(const char* expression, const char* variable);

char* DiffExpressionWithFormat(const char* expression, const char* variable, DiffFormat format);

char* DiffExpressionWithDump(const char* expression, const char* variable,
                             DiffFormat format, DiffDump dump);

DiffError DiffGetLastError(void);

#endif /* DIFFERENTIATOR_H */
