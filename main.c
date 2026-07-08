#include <stdio.h>
#include <assert.h>

#include "include/io.h"
#include "clibs/dyn_arr.h"
#include "include/parser.h"
#include "include/diff_tree.h"

static const char* gInputFile = NULL;

int main(int argc, char* argv[]) {
    if (argc == 2) {
        gInputFile = argv[1];
    }

    char* input_file_buffer = ReadFile(gInputFile);

    DiffTree* tree = ParseFileBuffer(input_file_buffer);

    // Token* tokens = LexicalAnalysis(input_file_buffer);
    // if (tokens == NULL) {
    //     fprintf(stderr, "no\n");
    // }

    // for (size_t i = 0; i < DYNARR_SIZE_U(tokens); i++) {
    //     printf("%d ", tokens[i].type);
    // }

    // DYNARR_DTOR(tokens, TokenDtor);

    DYNARR_FREE(input_file_buffer);

    DiffTreeDump(tree);

    tree = DiffTreeDtor(tree);

    return 0;
}
