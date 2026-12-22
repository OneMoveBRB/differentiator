#include "differentiator/differentiator.h"

// Out-of-range enum conversions would be undefined in C++.
char* TryInvalidFormat(void) {
    return DiffExpressionWithFormat("x", NULL, (DiffFormat)42);
}

char* TryInvalidDump(void) {
    return DiffExpressionWithDump("x", NULL, DIFF_FORMAT_TEXT, (DiffDump)42);
}
