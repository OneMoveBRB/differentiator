#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "frontend/parser.h"
#include "middleend/optimizations.h"
#include "backend/printer.h"

static const char* const kTests[][2] = {
    {"x+x",                     "(2*x)"},
    {"2*x+x*3",                 "(5*x)"},
    {"2*x-x",                   "x"},
    {"sin(x)-sin(x)",           "0"},
    {"x+(-x)",                  "0"},
    {"-(-x)",                   "x"},
    {"3*(x*2)",                 "(6*x)"},
    {"x*x",                     "(x^2)"},
    {"x*x*x",                   "(x^3)"},
    {"x^2*x^3",                 "(x^5)"},
    {"(x^2)^3",                 "(x^6)"},
    {"(2*x)*(3*x)",             "(6*(x^2))"},
    {"(x+x)*(x+x)",             "(4*(x^2))"},
    {"sin(x)*sin(x)+cos(x)^2",  "1"},
    {"cos(2*x)^2+sin(x+x)^2",   "1"},
    {"sin(x)^2+cos(x^2)^2",     "((sin(x)^2)+(cos((x^2))^2))"},
    {"(x^2)^0.5",               "((x^2)^0.5)"},
    {"x^-1*x",                  "((x^(-1))*x)"},
    {"x/x",                     "(x/x)"},
    {"sin(x)-cos(x)",           "(sin(x)-cos(x))"},
    {"x^2+x^3",                 "((x^2)+(x^3))"},
    {"1e300*(1e300*x)",         "(1.0000000000000001e+300*(1.0000000000000001e+300*x))"}
};

static bool CheckSubtree(const DiffNode* node, const DiffNode* parent, size_t* size) {
    if (node == NULL) return true;
    if (node->parent != parent) return false;

    ++(*size);

    return CheckSubtree(node->left, node, size) && CheckSubtree(node->right, node, size);
}

static bool CheckOptimization(const char* input, const char* expected) {
    DiffTree* tree = ParseFileBuffer(input, false);
    if (tree == NULL) return false;

    bool passed = true;

    for (size_t i = 0; i < 2; i++) {
        OptimizeTree(tree);

        size_t size   = 0;
        char*  result = PrintExpression(tree->root);

        passed =    result != NULL && strcmp(result, expected) == 0
                 && CheckSubtree(tree->root, NULL, &size) && size == tree->size;

        if (!passed) {
            fprintf(stderr, "%s -> %s (expected %s)\n", input, result ? result : "NULL", expected);
        }

        free(result);
        if (!passed) break;
    }

    DiffTreeDtor(tree);

    return passed;
}

int main(void) {
    for (size_t i = 0; i < sizeof(kTests) / sizeof(kTests[0]); i++) {
        if (!CheckOptimization(kTests[i][0], kTests[i][1])) return 1;
    }

    return 0;
}
