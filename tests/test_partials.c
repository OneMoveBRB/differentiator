#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "differentiator/differentiator.h"

typedef struct {
    const char*   input;
    const char*   variable;
    const char*   expected;
    DiffErrorCode code;
    size_t        position;
} PartialTest;

static const PartialTest kTests[] = {
    {"x*y",          "x",    "y",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"x*y",          "y",    "x",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"x*y",          "z",    "0",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"x^2*y+sin(y)", "x",    "((2*x)*y)",         DIFF_OK,                 DIFF_NO_POSITION},
    {"x^2*y+sin(y)", "y",    "((x^2)+cos(y))",    DIFF_OK,                 DIFF_NO_POSITION},
    {"x/y",          "x",    "(1/y)",             DIFF_OK,                 DIFF_NO_POSITION},
    {"x^y",          "x",    "(y*(x^(y-1)))",     DIFF_OK,                 DIFF_NO_POSITION},
    {"x^y",          "y",    "((x^y)*ln(x))",     DIFF_OK,                 DIFF_NO_POSITION},
    {"x*x_1+X",      "x_1",  "x",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"x*X",          "X",    "x",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"x+y",          NULL,   NULL,                DIFF_AMBIGUOUS_VARIABLE, 2},
    {"x + 0*y",      "",     NULL,                DIFF_AMBIGUOUS_VARIABLE, 6},
    {"x + y +",      NULL,   NULL,                DIFF_SYNTAX_ERROR,       7},
    {"x$y",          "x",    NULL,                DIFF_LEXICAL_ERROR,      1},
    {"foo(x)",       "x",    NULL,                DIFF_UNKNOWN_FUNCTION,   0},
    {"sin(x",        "x",    NULL,                DIFF_SYNTAX_ERROR,       5},
    {"1e999",        NULL,   NULL,                DIFF_RANGE_ERROR,        0},
    {"   ",          NULL,   NULL,                DIFF_INVALID_INPUT,      3},
    {NULL,           "x",    NULL,                DIFF_INVALID_INPUT,      DIFF_NO_POSITION},
    {"x",            "sin",  NULL,                DIFF_INVALID_VARIABLE,   DIFF_NO_POSITION},
    {"x",            "1x",   NULL,                DIFF_INVALID_VARIABLE,   DIFF_NO_POSITION},
    {"x",            "x y",  NULL,                DIFF_INVALID_VARIABLE,   DIFF_NO_POSITION},
    {"x/(y-y)",      "x",    NULL,                DIFF_DOMAIN_ERROR,       DIFF_NO_POSITION},
    {"sqrt(-1)",     NULL,   NULL,                DIFF_DOMAIN_ERROR,       DIFF_NO_POSITION},
    {"t^2",          "",     "(2*t)",             DIFF_OK,                 DIFF_NO_POSITION},
    {"t+t",          NULL,   "2",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"42",           NULL,   "0",                 DIFF_OK,                 DIFF_NO_POSITION},
};

static bool CheckPartial(const PartialTest* test) {
    char*     result = DiffExpression(test->input, test->variable, 0);
    DiffError error  = DiffGetLastError();

    bool passed =    error.code     == test->code
                  && error.position == test->position
                  && error.message  != NULL;

    if (test->expected == NULL) {
        passed = passed && result == NULL;
    } else {
        passed = passed && result != NULL && strcmp(result, test->expected) == 0;
    }

    if (!passed) {
        fprintf(stderr, "%s -> %s (%s, %zu)\n", test->input ? test->input : "NULL",
                result ? result : "NULL", error.message, error.position);
    }

    free(result);

    return passed;
}

int main(void) {
    for (size_t i = 0; i < sizeof(kTests) / sizeof(kTests[0]); i++) {
        if (!CheckPartial(&kTests[i])) return 1;
    }

    char input[514] = {0};
    memset(input, '+', 512);
    input[512] = 'x';

    PartialTest limit = {input, NULL, NULL, DIFF_TOKEN_LIMIT, 512};

    return CheckPartial(&limit) ? 0 : 1;
}
