#include <stdio.h>

#include "include/io.h"
#include "clibs/dyn_arr.h"

static const char* gInputFile = NULL;

int main(int argc, char* argv[]) {
    if (argc == 2) {
        gInputFile = argv[1];
    }

    char* input_file_buffer = ReadFile(gInputFile);

    DYNARR_FREE(input_file_buffer);

    return 0;
}