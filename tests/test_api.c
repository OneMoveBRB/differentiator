#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "differentiator/differentiator.h"

static const char* const kTests[][2] = {
    {"x^3 + sin(x)",  "((3*(x^2))+cos(x))"},
    {"2^3^2*x",       "512"},
    {"-x^2",          "(0-(2*x))"},
    {"cosh(t)",       "sinh(t)"},
    {"1e-9*x",        "1.0000000000000001e-09"},
    {"2+3",           "0"},
    {"x^-2",          "((-2)*(x^(-3)))"},
    {"sin(x^2)",      "(cos((x^2))*(2*x))"},
    {"x*x*x",         "(3*(x^2))"},
    {"3*x^2+2*x^2",   "(10*x)"},
    {"(2*x)*(3*x)",   "(12*x)"},
    {"sin(x)^2+cos(x)^2", "0"},
    {"x+",            NULL},
    {"",              NULL},
    {"x y",           NULL},
    {"x+y",           NULL},
    {"(x",            NULL},
    {"unknown(x)",    NULL},
    {"sin()",         NULL},
    {"2**3",          NULL},
    {"x@",            NULL},
    {"x)",            NULL},
    {"x/()",          NULL},
};

int main(void) {
    for (size_t i = 0; i < sizeof(kTests) / sizeof(kTests[0]); i++) {
        const char* input    = kTests[i][0];
        const char* expected = kTests[i][1];
        char*       result   = DiffExpression(input, NULL, 0);

        if (   (expected == NULL && result != NULL)
            || (expected != NULL && (result == NULL || strcmp(expected, result) != 0))) {
            fprintf(stderr, "Failed: %s -> %s\n", input, result ? result : "NULL");
            free(result);
            return 1;
        }

        free(result);
    }

    return 0;
}
