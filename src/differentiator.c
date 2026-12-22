#include "differentiator/differentiator.h"

#include "common/error.h"
#include "frontend/lexer.h"
#include "frontend/parser.h"
#include "middleend/optimizations.h"
#include "backend/differentiation.h"
#include "backend/printer.h"
#include "debug/dump.h"

char* DiffExpression(const char* expression, const char* variable) {
    return DiffExpressionWithFormat(expression, variable, DIFF_FORMAT_TEXT);
}

char* DiffExpressionWithFormat(const char* expression, const char* variable, DiffFormat format) {
    return DiffExpressionWithDump(expression, variable, format, DIFF_DUMP_NONE);
}

char* DiffExpressionWithDump(const char* expression, const char* variable,
                             DiffFormat format, DiffDump dump) {
    DiffClearError();

    if (dump < DIFF_DUMP_NONE || dump > DIFF_DUMP_OPTIMIZED) {
        DiffSetError(DIFF_INVALID_DUMP, DIFF_NO_POSITION, "Invalid dump number");
        return NULL;
    }

    if (format != DIFF_FORMAT_TEXT && format != DIFF_FORMAT_LATEX) {
        DiffSetError(DIFF_INVALID_FORMAT, DIFF_NO_POSITION, "Unknown output format");
        return NULL;
    }

    if (expression == NULL) {
        DiffSetError(DIFF_INVALID_INPUT, DIFF_NO_POSITION, "Input is NULL");
        return NULL;
    }

    if (variable != NULL && variable[0] == '\0') variable = NULL;
    if (variable != NULL && !IsVariableName(variable)) {
        DiffSetError(DIFF_INVALID_VARIABLE, DIFF_NO_POSITION, "Invalid or reserved variable name");
        return NULL;
    }

    DiffTree* tree      = ParseFileBuffer(expression, variable == NULL);
    DiffTree* diff_tree = NULL;
    char*     result    = NULL;

    if (tree == NULL) return NULL;
    if (DIFF_TREE_DUMP(dump, DIFF_DUMP_ORIGINAL, tree, "original.dot")) goto dump_error;

    OptimizeTree(tree);
    if (DiffGetLastError().code != DIFF_OK) goto cleanup;

    diff_tree = DifferentiateTree(tree, variable);
    if (diff_tree == NULL) goto cleanup;
    if (DIFF_TREE_DUMP(dump, DIFF_DUMP_DIFFERENTIATED, diff_tree, "differentiated.dot")) {
        goto dump_error;
    }

    OptimizeTree(diff_tree);
    if (DiffGetLastError().code != DIFF_OK) goto cleanup;
    if (DIFF_TREE_DUMP(dump, DIFF_DUMP_OPTIMIZED, diff_tree, "optimized.dot")) goto dump_error;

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
