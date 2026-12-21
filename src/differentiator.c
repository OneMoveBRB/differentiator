#include "differentiator/differentiator.h"

#include "frontend/parser.h"
#include "middleend/optimizations.h"
#include "backend/differentiation.h"
#include "backend/printer.h"
#include "debug/dump.h"

char* DiffExpression(const char* input, int dumps) {
    if (input == NULL) return NULL;

    DiffTree* tree      = ParseFileBuffer(input);
    DiffTree* diff_tree = NULL;
    char*     result    = NULL;

    if (tree == NULL) return NULL;
    if (dumps && DiffTreeDump(tree, "original.dot")) goto cleanup;

    OptimizeTree(tree);

    diff_tree = DifferentiateTree(tree);
    if (diff_tree == NULL) goto cleanup;
    if (dumps && DiffTreeDump(diff_tree, "differentiated.dot")) goto cleanup;

    OptimizeTree(diff_tree);
    if (dumps && DiffTreeDump(diff_tree, "optimized.dot")) goto cleanup;

    result = PrintExpression(diff_tree->root);

cleanup:
    DiffTreeDtor(tree);
    DiffTreeDtor(diff_tree);

    return result;
}
