#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "differentiator/differentiator.h"

static bool CheckResult(char* result, const char* expected) {
    bool passed = result != NULL && strcmp(result, expected) == 0;
    free(result);

    return passed;
}

int main(void) {
    if (!CheckResult(DiffExpression("x*x", "x"), "(2*x)")) return 1;
    if (!CheckResult(DiffExpressionWithFormat("x*x", "x", DIFF_FORMAT_LATEX), "2 \\cdot x")) {
        return 1;
    }

    char* result = DiffExpressionWithDump("x*x", "x", DIFF_FORMAT_TEXT, (DiffDump)42);
    if (result != NULL || DiffGetLastError().code != DIFF_INVALID_DUMP) {
        free(result);
        return 1;
    }

    return 0;
}
