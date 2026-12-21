#include <algorithm>
#include <cmath>
#include <cstring>

#include "test_support.h"

struct Point {
    double x;
    double y;
};

static const double kStep      = 1e-6;
static const double kTolerance = 1e-7;

static double Evaluate(const DiffNode* node, Point point) {
    if (node->data.type == TOKEN_TYPE_CONSTANT) return node->data.constant;
    if (node->data.type == TOKEN_TYPE_VARIABLE) {
        if (std::strcmp(node->data.variable, "x") == 0) return point.x;
        EXPECT_STREQ("y", node->data.variable);
        return point.y;
    }

    double a = node->left ? Evaluate(node->left, point) : 0.0;
    double b = Evaluate(node->right, point);

    switch (node->data.operation) {
    case OPERATION_TYPE_ADD:  return a + b;
    case OPERATION_TYPE_SUB:  return a - b;
    case OPERATION_TYPE_MUL:  return a * b;
    case OPERATION_TYPE_DIV:  return a / b;
    case OPERATION_TYPE_POW:  return std::pow(a, b);
    case OPERATION_TYPE_SQRT: return std::sqrt(b);
    case OPERATION_TYPE_LN:   return std::log(b);
    case OPERATION_TYPE_LOG:  return std::log10(b);
    case OPERATION_TYPE_EXP:  return std::exp(b);
    case OPERATION_TYPE_SIN:  return std::sin(b);
    case OPERATION_TYPE_COS:  return std::cos(b);
    case OPERATION_TYPE_TAN:  return std::tan(b);
    case OPERATION_TYPE_COT:  return 1 / std::tan(b);
    case OPERATION_TYPE_SINH: return std::sinh(b);
    case OPERATION_TYPE_COSH: return std::cosh(b);
    case OPERATION_TYPE_TANH: return std::tanh(b);
    case OPERATION_TYPE_COTH: return 1 / std::tanh(b);
    case OPERATION_TYPE_ASIN: return std::asin(b);
    case OPERATION_TYPE_ACOS: return std::acos(b);
    case OPERATION_TYPE_ATAN: return std::atan(b);
    case OPERATION_TYPE_ACOT: return std::atan2(1.0, b);
    default:
        ADD_FAILURE() << "Unsupported operation " << node->data.operation;
        return NAN;
    }
}

static const char* const kExpressions[] = {
    "sqrt(x^2)", "exp(x^2)", "ln(x^2)", "log(x^2)",
    "sin(x^2)", "cos(x^2)", "tan(x^2)", "cot(x^2)",
    "sinh(x^2)", "cosh(x^2)", "tanh(x^2)", "coth(x^2)",
    "asin(x^2)", "acos(x^2)", "atan(x^2)", "acot(x^2)",
    "x^x", "2^x", "x^-3", "(x+2)/(x-1)", "sin(x)*ln(x)", "x^3+2*x-5",
    "x*x*x", "3*x^2+2*x^2", "(2*x)*(3*x)", "sin(x)^2+cos(x)^2",
    "x^2*x^3", "(x^2)^3", "-(-sin(x))", "cos(x)-2*cos(x)"
};

static const char* const kPartials[] = {
    "x^y", "sin(x*y)+x^2*y", "x/y", "(x+y)^(x*y)", "ln(x+y)", "x*sqrt(y)"
};

static void CheckDerivative(const char* input, const char* variable,
                            std::initializer_list<Point> points) {
    SCOPED_TRACE(input);
    SCOPED_TRACE(variable ? variable : "auto");

    Result result(DiffExpression(input, variable));
    ASSERT_NE(nullptr, result) << DiffGetLastError().message;

    Tree original(ParseFileBuffer(input, false));
    Tree derivative(ParseFileBuffer(result.get(), false));
    ASSERT_NE(nullptr, original);
    ASSERT_NE(nullptr, derivative) << result.get();

    for (Point point : points) {
        Point plus  = point;
        Point minus = point;
        if (variable && variable[0] == 'y') {
            plus.y  += kStep;
            minus.y -= kStep;
        } else {
            plus.x  += kStep;
            minus.x -= kStep;
        }

        double delta    = Evaluate(original->root, plus) - Evaluate(original->root, minus);
        double expected = delta / (2 * kStep);
        double actual   = Evaluate(derivative->root, point);

        EXPECT_NEAR(expected, actual, kTolerance * std::max(1.0, std::abs(expected)))
            << result.get() << " at (" << point.x << ", " << point.y << ")";
    }
}

class Numerical : public testing::TestWithParam<const char*> {};

TEST_P(Numerical, MatchesCentralDifference) {
    CheckDerivative(GetParam(), nullptr, {{0.35, 0}, {0.6, 0}, {0.85, 0}});
}

INSTANTIATE_TEST_SUITE_P(Backend, Numerical, testing::ValuesIn(kExpressions));

class NumericalPartial : public testing::TestWithParam<const char*> {};

TEST_P(NumericalPartial, MatchesBothCentralDifferences) {
    for (const char* variable : {"x", "y"}) {
        CheckDerivative(GetParam(), variable, {{0.4, 1.3}, {1.15, 2.3}, {2.1, 0.5}});
    }
}

INSTANTIATE_TEST_SUITE_P(Backend, NumericalPartial, testing::ValuesIn(kPartials));
