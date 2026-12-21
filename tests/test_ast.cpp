#include "test_support.h"

extern "C" {
#include "backend/printer.h"
#include "common/error.h"
#include "middleend/optimizations.h"
}

static size_t CheckSubtree(const DiffNode* node, const DiffNode* parent) {
    if (node == nullptr) return 0;

    EXPECT_EQ(parent, node->parent);
    return 1 + CheckSubtree(node->left, node) + CheckSubtree(node->right, node);
}

struct ParserCase {
    const char* input;
    const char* expected;
    size_t      tree_size;
};

static const ParserCase kParserCases[] = {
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
    {"sin(x,2)",     nullptr,         0},
    {"(x+2",         nullptr,         0},
    {"x^",           nullptr,         0},
    {"x+@",          nullptr,         0},
    {"sin(x",        nullptr,         0},
    {"x y",          nullptr,         0},
    {"  \t",         nullptr,         0}
};

class Parser : public testing::TestWithParam<ParserCase> {};

TEST_P(Parser, BuildsExpectedTree) {
    const auto& test = GetParam();
    SCOPED_TRACE(test.input);
    DiffClearError();

    Tree tree(ParseFileBuffer(test.input, false));
    if (test.expected == nullptr) {
        EXPECT_EQ(nullptr, tree);
        EXPECT_NE(DIFF_OK, DiffGetLastError().code);
        return;
    }

    ASSERT_NE(nullptr, tree);
    EXPECT_EQ(test.tree_size, tree->size);
    EXPECT_EQ(tree->size, CheckSubtree(tree->root, nullptr));
    Result result(PrintExpression(tree->root));
    EXPECT_STREQ(test.expected, result.get());
}

INSTANTIATE_TEST_SUITE_P(Frontend, Parser, testing::ValuesIn(kParserCases));

struct OptimizationCase {
    const char* input;
    const char* expected;
};

static const OptimizationCase kOptimizations[] = {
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

class Optimization : public testing::TestWithParam<OptimizationCase> {};

TEST_P(Optimization, PreservesTreeAndIsIdempotent) {
    const auto& test = GetParam();
    SCOPED_TRACE(test.input);
    DiffClearError();

    Tree tree(ParseFileBuffer(test.input, false));
    ASSERT_NE(nullptr, tree);

    for (int pass = 1; pass <= 2; ++pass) {
        SCOPED_TRACE(pass);
        OptimizeTree(tree.get());
        ASSERT_EQ(DIFF_OK, DiffGetLastError().code);
        EXPECT_EQ(tree->size, CheckSubtree(tree->root, nullptr));

        Result result(PrintExpression(tree->root));
        EXPECT_STREQ(test.expected, result.get());
    }
}

INSTANTIATE_TEST_SUITE_P(MiddleEnd, Optimization, testing::ValuesIn(kOptimizations));
