#include "test_support.h"

extern "C" char* TryInvalidFormat(void);
extern "C" char* TryInvalidDump(void);

struct ApiCase {
    const char* expression;
    const char* expected;
};

static const ApiCase kExpressions[] = {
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
    {"x+",            nullptr},
    {"",              nullptr},
    {"x y",           nullptr},
    {"x+y",           nullptr},
    {"(x",            nullptr},
    {"unknown(x)",    nullptr},
    {"sin()",         nullptr},
    {"2**3",          nullptr},
    {"x@",            nullptr},
    {"x)",            nullptr},
    {"x/()",          nullptr},
};

class Expression : public testing::TestWithParam<ApiCase> {};

TEST_P(Expression, DifferentiatesOrRejectsInput) {
    const auto& test = GetParam();
    SCOPED_TRACE(test.expression);

    Result result(DiffExpression(test.expression, nullptr));
    EXPECT_STREQ(test.expected, result.get());
    EXPECT_EQ(test.expected != nullptr, DiffGetLastError().code == DIFF_OK);
}

INSTANTIATE_TEST_SUITE_P(Api, Expression, testing::ValuesIn(kExpressions));

struct PartialCase {
    const char*   input;
    const char*   variable;
    const char*   expected;
    DiffErrorCode code;
    size_t        position;
};

static const PartialCase kPartials[] = {
    {"x*y",          "x",     "y",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"x*y",          "y",     "x",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"x*y",          "z",     "0",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"x^2*y+sin(y)", "x",     "((2*x)*y)",         DIFF_OK,                 DIFF_NO_POSITION},
    {"x^2*y+sin(y)", "y",     "((x^2)+cos(y))",    DIFF_OK,                 DIFF_NO_POSITION},
    {"x/y",          "x",     "(1/y)",             DIFF_OK,                 DIFF_NO_POSITION},
    {"x^y",          "x",     "(y*(x^(y-1)))",     DIFF_OK,                 DIFF_NO_POSITION},
    {"x^y",          "y",     "((x^y)*ln(x))",     DIFF_OK,                 DIFF_NO_POSITION},
    {"x*x_1+X",      "x_1",   "x",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"x*X",          "X",     "x",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"x+y",          nullptr, nullptr,             DIFF_AMBIGUOUS_VARIABLE, 2               },
    {"x + 0*y",      "",      nullptr,             DIFF_AMBIGUOUS_VARIABLE, 6               },
    {"x + y +",      nullptr, nullptr,             DIFF_SYNTAX_ERROR,       7               },
    {"x$y",          "x",     nullptr,             DIFF_LEXICAL_ERROR,      1               },
    {"foo(x)",       "x",     nullptr,             DIFF_UNKNOWN_FUNCTION,   0               },
    {"sin(x",        "x",     nullptr,             DIFF_SYNTAX_ERROR,       5               },
    {"1e999",        nullptr, nullptr,             DIFF_RANGE_ERROR,        0               },
    {"   ",          nullptr, nullptr,             DIFF_INVALID_INPUT,      3               },
    {nullptr,        "x",     nullptr,             DIFF_INVALID_INPUT,      DIFF_NO_POSITION},
    {"x",            "sin",   nullptr,             DIFF_INVALID_VARIABLE,   DIFF_NO_POSITION},
    {"x",            "1x",    nullptr,             DIFF_INVALID_VARIABLE,   DIFF_NO_POSITION},
    {"x",            "x y",   nullptr,             DIFF_INVALID_VARIABLE,   DIFF_NO_POSITION},
    {"x/(y-y)",      "x",     nullptr,             DIFF_DOMAIN_ERROR,       DIFF_NO_POSITION},
    {"sqrt(-1)",     nullptr, nullptr,             DIFF_DOMAIN_ERROR,       DIFF_NO_POSITION},
    {"t^2",          "",      "(2*t)",             DIFF_OK,                 DIFF_NO_POSITION},
    {"t+t",          nullptr, "2",                 DIFF_OK,                 DIFF_NO_POSITION},
    {"42",           nullptr, "0",                 DIFF_OK,                 DIFF_NO_POSITION},
};

class Partial : public testing::TestWithParam<PartialCase> {};

TEST_P(Partial, ReturnsDerivativeAndDiagnostic) {
    const auto& test = GetParam();
    SCOPED_TRACE(test.input ? test.input : "NULL");

    Result result(DiffExpression(test.input, test.variable));
    DiffError error = DiffGetLastError();

    EXPECT_STREQ(test.expected, result.get());
    EXPECT_EQ(test.code, error.code);
    EXPECT_EQ(test.position, error.position);
    EXPECT_NE(nullptr, error.message);
}

INSTANTIATE_TEST_SUITE_P(Api, Partial, testing::ValuesIn(kPartials));

TEST(Api, EnforcesTokenLimit) {
    const size_t limit = 512;
    std::string input(limit - 1, '+');
    input += 'x';

    Result valid(DiffExpression(input.c_str(), nullptr));
    EXPECT_STREQ("1", valid.get());

    input.insert(0, "+");
    Result invalid(DiffExpression(input.c_str(), nullptr));
    EXPECT_EQ(nullptr, invalid);
    EXPECT_EQ(DIFF_TOKEN_LIMIT, DiffGetLastError().code);
    EXPECT_EQ(limit, DiffGetLastError().position);
}

TEST(Api, ClearsPreviousError) {
    Result invalid(DiffExpression("x+", nullptr));
    ASSERT_EQ(DIFF_SYNTAX_ERROR, DiffGetLastError().code);

    Result valid(DiffExpression("x", nullptr));
    EXPECT_STREQ("1", valid.get());
    EXPECT_EQ(DIFF_OK, DiffGetLastError().code);
    EXPECT_EQ(DIFF_NO_POSITION, DiffGetLastError().position);
}

TEST(Api, RejectsInvalidFormat) {
    Result result(TryInvalidFormat());
    EXPECT_EQ(nullptr, result);
    EXPECT_EQ(DIFF_INVALID_FORMAT, DiffGetLastError().code);
}

TEST(Api, RejectsInvalidDump) {
    Result result(TryInvalidDump());
    EXPECT_EQ(nullptr, result);
    EXPECT_EQ(DIFF_INVALID_DUMP, DiffGetLastError().code);
}
