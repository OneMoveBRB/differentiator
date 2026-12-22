#ifndef TOKEN_DEF_H
#define TOKEN_DEF_H

#include <stddef.h>

typedef enum {
#define TOKEN_TYPE(token_id, token_enum)       \
    token_enum = token_id,

#include "token_types.inc"

#undef TOKEN_TYPE
} TokenType;

typedef enum {
#define OPERATION(op_id, op_name, op_enum)       \
    op_enum = op_id,

#include "token_operations.inc"

#undef OPERATION
} OperationType;

typedef enum {
#define BRACKET(br_id, br_command, br_symbol, br_enum) \
    br_enum = br_id,

#include "token_brackets.inc"

#undef BRACKET
} BracketType;

typedef struct {
    TokenType type;
    union {
        char*         variable;
        double        constant;
        OperationType operation;
        BracketType   bracket;
    };
    size_t position;
} Token;

#endif /* TOKEN_DEF_H */
