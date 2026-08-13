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

    DYNARR_FREE(input_file_buffer);

    DiffTreeDump(tree);

    printf("Tree size: %zu\n", tree->size);

    tree = DiffTreeDtor(tree);

    return 0;
}
