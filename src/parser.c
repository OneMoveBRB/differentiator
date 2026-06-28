#include "../include/parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "../include/tokens/token_def.h"
#include "../clibs/dyn_arr.h"

#define MIN(a, b) (((a) > (b)) ? (b) : (a))

// ------------------------- Lexer -------------------------

static LexStatus LexParseOperations(const char* cur_file_buffer, size_t* cur_file_buffer_size, 
                                    Token* tokens);

Token* LexicalAnalysis(const char* file_buffer) {
    assert( file_buffer != NULL );

    Token* tokens = NULL;
    const char* cur_file_buffer = file_buffer;
    size_t cur_file_buffer_size = DYNARR_CAP(file_buffer);

    LexStatus status = LEX_UNDEF;
    while (*file_buffer != '\0') {
        LexParseOperations(cur_file_buffer, cur_file_buffer_size, tokens);
    }
    
}

static LexStatus LexParseOperations(const char* cur_file_buffer, size_t* cur_file_buffer_size, 
                                    Token* tokens) {
    assert( cur_file_buffer != NULL );

// FIXME - вынести strlen(op_name) за глобу здесь (size = strlen) > ... && strncmp(..., strlen)
#define OPERATION(op_id, op_name, op_enum)                                                      \
    if (strncmp(cur_file_buffer, op_name, MIN(strlen(op_name), *cur_file_buffer_size)) == 0) {  \
        DYNARR_PUSH(tokens, ((Token){TOKEN_TYPE_OPERATION, .operation = op_enum}));             \
        *cur_file_buffer_size -= strlen(op_name);                                               \
        cur_file_buffer += strlen(op_name);                                                     \
        return LEX_SUCCESS;                                                                     \
    }

#include "../include/tokens/token_operations.inc"

#undef OPERATION

    return LEX_FAILURE;
}
