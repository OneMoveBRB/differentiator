#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "frontend/parser.h"
#include "backend/printer.h"

typedef struct {
    const char* input;
    const char* expected;
    size_t      tree_size;
} ParserTest;

static const ParserTest kTests[] = {
    {"x + 2 * 3",    "(x+(2*3))",     5},
    {"(x + 2) * 3",  "((x+2)*3)",     5},
    {"x-2-3",        "((x-2)-3)",     5},
    {"x/2/3",        "((x/2)/3)",     5},
    {"x^2^3",        "(x^(2^3))",     5},
    {"-x^2",         "(0-(x^2))",     5},
    {"(-x)^2",       "((0-x)^2)",     5},
    {"x^-2",         "(x^(0-2))",     5},
    {"--x",          "(0-(0-x))",     5},
    {"sinh(cos(x))", "sinh(cos(x))",  3},
    {"sin_x+sin_x",  "(sin_x+sin_x)", 3},
    {"cosh2",        "cosh2",         1},
    {"U",            "U",             1},
    {" .5e1*x \n",   "(5*x)",         3},
    {"sin(x,2)",     NULL,            0},
    {"(x+2",         NULL,            0},
    {"x^",           NULL,            0},
    {"x+@",          NULL,            0},
    {"sin(x",        NULL,            0},
    {"x y",          NULL,            0},
    {"  \t",         NULL,            0}
};

static bool CheckTree(const ParserTest* test) {
    DiffTree* tree = ParseFileBuffer(test->input, false);
    if (tree == NULL) return test->expected == NULL;

    char* result = PrintExpression(tree->root);
    bool  passed =    test->expected != NULL
                   && result         != NULL
                   && tree->size     == test->tree_size
                   && strcmp(result, test->expected) == 0;

    free(result);
    DiffTreeDtor(tree);

    return passed;
}

int main(void) {
    for (size_t i = 0; i < sizeof(kTests) / sizeof(kTests[0]); i++) {
        if (!CheckTree(&kTests[i])) {
            fprintf(stderr, "Parser test failed: %s\n", kTests[i].input);
            return 1;
        }
    }

    return 0;
}
