#include "test_support.h"

struct LatexCase {
    const char* input;
    const char* plain;
};

static const LatexCase kExpressions[] = {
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

class Latex : public testing::TestWithParam<LatexCase> {};

TEST_P(Latex, PreservesMeaningAfterPrinting) {
    const auto& test = GetParam();
    SCOPED_TRACE(test.input);

    Result plain(DiffExpression(test.plain, "x"));
    Result parsed(DiffExpression(test.input, "x"));
    Result latex(DiffExpressionWithFormat(test.input, "x", DIFF_FORMAT_LATEX));

    ASSERT_NE(nullptr, plain);
    ASSERT_NE(nullptr, latex);
    EXPECT_STREQ(plain.get(), parsed.get());

    Result first(DiffExpression(plain.get(), "x"));
    Result second(DiffExpression(latex.get(), "x"));
    ASSERT_NE(nullptr, first);
    EXPECT_STREQ(first.get(), second.get()) << latex.get();
}

INSTANTIATE_TEST_SUITE_P(Backend, Latex, testing::ValuesIn(kExpressions));

static const char* const kInvalid[] = {
    "\\frac{x}", "\\frac{x}{}", "\\sqrt[3{x}", "\\sin", "\\bad{x}",
    "\\left]", "\\right(", "\\left(x)", "\\left[x\\right)", "{x]", "x_{", "\\", "\\sqrt[0]{x}"
};

class InvalidLatex : public testing::TestWithParam<const char*> {};

TEST_P(InvalidLatex, ReportsError) {
    Result result(DiffExpression(GetParam(), "x"));
    EXPECT_EQ(nullptr, result);
    EXPECT_NE(DIFF_OK, DiffGetLastError().code);
}

INSTANTIATE_TEST_SUITE_P(Frontend, InvalidLatex, testing::ValuesIn(kInvalid));

TEST(Printer, FormatsSquareRoot) {
    Result result(DiffExpressionWithFormat("sqrt(x)", nullptr, DIFF_FORMAT_LATEX));
    EXPECT_STREQ("\\frac{1}{2 \\cdot \\sqrt{x}}", result.get());
}

TEST(Printer, GroupsNestedPower) {
    Result result(DiffExpressionWithFormat("x*(a^b)^c", "x", DIFF_FORMAT_LATEX));
    EXPECT_STREQ("\\left(a^{b}\\right)^{c}", result.get());
}
