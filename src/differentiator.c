#include "differentiator/differentiator.h"

#include "common/error.h"
#include "frontend/lexer.h"
#include "frontend/parser.h"
#include "middleend/optimizations.h"
#include "backend/differentiation.h"
#include "backend/printer.h"
#include "debug/dump.h"

char* DiffExpression(const char* input, const char* variable, int dumps) {
    return DiffExpressionWithFormat(input, variable, dumps, DIFF_FORMAT_TEXT);
}

char* DiffExpressionWithFormat(const char* input, const char* variable, int dumps, DiffFormat format) {
    DiffClearError();

    if (format != DIFF_FORMAT_TEXT && format != DIFF_FORMAT_LATEX) {
        DiffSetError(DIFF_INVALID_FORMAT, DIFF_NO_POSITION, "Unknown output format");
        return NULL;
    }

    if (input == NULL) {
        DiffSetError(DIFF_INVALID_INPUT, DIFF_NO_POSITION, "Input is NULL");
        return NULL;
    }

    if (variable != NULL && variable[0] == '\0') variable = NULL;
    if (variable != NULL && !IsVariableName(variable)) {
        DiffSetError(DIFF_INVALID_VARIABLE, DIFF_NO_POSITION, "Invalid or reserved variable name");
        return NULL;
    }

    DiffTree* tree      = ParseFileBuffer(input, variable == NULL);
    DiffTree* diff_tree = NULL;
    char*     result    = NULL;

    if (tree == NULL) return NULL;
    if (DIFF_TREE_DUMP(dumps, tree, "original.dot")) goto dump_error;

    OptimizeTree(tree);
    if (DiffGetLastError().code != DIFF_OK) goto cleanup;

    diff_tree = DifferentiateTree(tree, variable);
    if (diff_tree == NULL) goto cleanup;
    if (DIFF_TREE_DUMP(dumps, diff_tree, "differentiated.dot")) goto dump_error;

    OptimizeTree(diff_tree);
    if (DiffGetLastError().code != DIFF_OK) goto cleanup;
    if (DIFF_TREE_DUMP(dumps, diff_tree, "optimized.dot")) goto dump_error;

    result = PrintExpressionWithFormat(diff_tree->root, format);
    if (result == NULL) {
        DiffSetError(DIFF_MEMORY_ERROR, DIFF_NO_POSITION, "Cannot allocate output string");
    }

    goto cleanup;

dump_error:
    DiffSetError(DIFF_DUMP_ERROR, DIFF_NO_POSITION, "Cannot write DOT file");

cleanup:
    DiffTreeDtor(tree);
    DiffTreeDtor(diff_tree);

    return result;
}
