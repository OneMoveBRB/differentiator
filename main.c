#include <stdio.h>
#include <assert.h>

#include "include/io.h"
#include "clibs/dyn_arr.h"
#include "include/parser.h"

static const char* gInputFile = NULL;

static void TokenDtor(Token* token);

int main(int argc, char* argv[]) {
    if (argc == 2) {
        gInputFile = argv[1];
    }

    char* input_file_buffer = ReadFile(gInputFile);

    Token* tokens = LexicalAnalysis(input_file_buffer);
    if (tokens == NULL) {
        fprintf(stderr, "no\n");
    }

    for (size_t i = 0; i < DYNARR_SIZE_U(tokens); i++) {
        printf("%d ", tokens[i].type);
        // switch (tokens[i].type) {
        // case TOKEN_TYPE_CONSTANT:
        //     printf("%lg\n", tokens[i].constant);
        //     break;

        // case TOKEN_TYPE_VARIABLE:
        //     printf("%s\n", tokens[i].variable);
        //     break;

        // case TOKEN_TYPE_OPERATION:
        //     printf("%d\n", tokens[i].operation);
        //     break;

        // case TOKEN_TYPE_COMMA:
        //     printf(",\n");
        //     break;
        
        // default:
        //     break;
        // }
    }

    DYNARR_DTOR(tokens, TokenDtor);

    DYNARR_FREE(input_file_buffer);

    return 0;
}

static void TokenDtor(Token* token) {
    assert( token != NULL );

    if (token->type == TOKEN_TYPE_VARIABLE) {
        free(token->variable);
    }
}