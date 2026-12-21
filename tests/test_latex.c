#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "differentiator/differentiator.h"

typedef struct {
    const char* input;
    const char* plain;
} LatexTest;

static const LatexTest kTests[] = {
    {"\\left [\\left (x+1\\right )^{2}\\right ]", "(x+1)^2"},
    {"\\frac{1}{\\sqrt{x}}",           "1/sqrt(x)"},
    {"\\dfrac{x^{2}}{\\tfrac{1}{x}}",  "x^2/(1/x)"},
    {"\\sqrt[3]{x+1}",                 "(x+1)^(1/3)"},
    {"\\sin^2 x+\\cos^{2}{x}",         "sin(x)^2+cos(x)^2"},
    {"\\ln\\left(x^{2}+1\\right)",     "ln(x^2+1)"},
    {"\\sin 2x",                       "sin(2*x)"},
    {"\\sin x^2",                      "sin(x^2)"},
    {"\\log_{2}{x}",                   "ln(x)/ln(2)"},
    {"\\arcsin{x}",                    "asin(x)"},
    {"\\exp\\left[3x\\right]",         "exp(3*x)"},
    {"\\pi\\,x",                       "3.141592653589793*x"},
    {"x\\cdot x_{12}+x\\times y",      "x*x_12+x*y"},
    {"2\\pi x",                        "2*3.141592653589793*x"},
    {"x\\cdot\\theta",                 "x*theta"},
    {"x\\div\\mathrm{time\\_s}",       "x/time_s"},
    {"x\\left(x+1\\right)",            "x*(x+1)"},
    {"x\\cdot(2^{y})^{z}",             "x*(2^y)^z"},
    {"x\\cdot\\operatorname{arccot}(y)", "x*acot(y)"},
    {"x\\cdot\\frac{y}{z}^{2}",        "x*(y/z)^2"}
};

static bool CheckLatex(const LatexTest* test) {
    char* plain  = DiffExpression(test->plain, "x", 0);
    char* parsed = DiffExpression(test->input, "x", 0);
    char* latex  = DiffExpressionWithFormat(test->input, "x", 0, DIFF_FORMAT_LATEX);

    // Differentiate both outputs once more to check grouping and command boundaries.
    char* first  = DiffExpression(plain, "x", 0);
    char* second = DiffExpression(latex, "x", 0);

    bool passed =    plain != NULL && parsed != NULL && strcmp(plain, parsed) == 0
                  && first != NULL && second != NULL && strcmp(first, second) == 0;

    if (!passed) {
        fprintf(stderr, "Failed: %s -> %s\n", test->input, latex ? latex : "NULL");
    }

    free(plain);
    free(parsed);
    free(latex);
    free(first);
    free(second);

    return passed;
}

int main(void) {
    for (size_t i = 0; i < sizeof(kTests) / sizeof(kTests[0]); i++) {
        if (!CheckLatex(&kTests[i])) return 1;
    }

    const char* invalid[] = {
        "\\frac{x}", "\\frac{x}{}", "\\sqrt[3{x}", "\\sin", "\\bad{x}",
        "\\left]", "\\right(", "\\left(x)", "\\left[x\\right)", "{x]", "x_{", "\\", "\\sqrt[0]{x}"
    };

    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
        char* result = DiffExpression(invalid[i], "x", 0);
        if (result != NULL || DiffGetLastError().code == DIFF_OK) {
            fprintf(stderr, "Expected error: %s\n", invalid[i]);
            free(result);
            return 1;
        }
    }

    char* result = DiffExpressionWithFormat("sqrt(x)", NULL, 0, DIFF_FORMAT_LATEX);
    bool passed = result != NULL && strcmp(result, "\\frac{1}{2 \\cdot \\sqrt{x}}") == 0;
    free(result);
    if (!passed) return 1;

    result = DiffExpressionWithFormat("x", NULL, 0, (DiffFormat)42);
    free(result);

    return DiffGetLastError().code == DIFF_INVALID_FORMAT ? 0 : 1;
}
