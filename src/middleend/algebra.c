#include "middleend/algebra.h"

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>

#include "ast/dsl.h"

typedef struct {
    double    coefficient;
    DiffNode* factor;
} Term;

static bool IsOperation(const DiffNode* node, OperationType operation) {
    return node->data.type == TOKEN_TYPE_OPERATION && node->data.operation == operation;
}

static bool IsConstant(const DiffNode* node, double value) {
    return node->data.type == TOKEN_TYPE_CONSTANT && node->data.constant == value;
}

static bool EqualSubtrees(const DiffNode* left, const DiffNode* right) {
    if (left == NULL || right == NULL) return left == right;
    if (left->data.type != right->data.type) return false;

    switch (left->data.type) {
    case TOKEN_TYPE_CONSTANT:
        return left->data.constant == right->data.constant;

    case TOKEN_TYPE_VARIABLE:
        return strcmp(left->data.variable, right->data.variable) == 0;

    case TOKEN_TYPE_OPERATION:
        return    left->data.operation == right->data.operation
               && EqualSubtrees(left->left,  right->left)
               && EqualSubtrees(left->right, right->right);

    default:
        return false;
    }
}

static Term GetTerm(DiffNode* node) {
    if (IsOperation(node, OPERATION_TYPE_MUL)) {
        if (node->left->data.type == TOKEN_TYPE_CONSTANT) {
            return (Term){node->left->data.constant, node->right};
        }

        if (node->right->data.type == TOKEN_TYPE_CONSTANT) {
            return (Term){node->right->data.constant, node->left};
        }
    }

    if (IsOperation(node, OPERATION_TYPE_SUB) && IsConstant(node->left, 0.0)) {
        return (Term){-1.0, node->right};
    }

    return (Term){1.0, node};
}

static DiffNode* MakeTerm(double coefficient, DiffNode* factor) {
    if (!isfinite(coefficient)) return NULL;
    if (coefficient == 0.0) return CONSTANT(0.0);
    if (coefficient == 1.0) return DiffTreeCopySubtree(factor);

    return MUL(CONSTANT(coefficient), DiffTreeCopySubtree(factor));
}

static bool IsTrigSquare(const DiffNode* node, OperationType operation) {
    return    IsOperation(node, OPERATION_TYPE_POW)
           && IsConstant(node->right, 2.0)
           && IsOperation(node->left, operation);
}

static DiffNode* SimplifySum(DiffNode* node) {
    DiffNode* left  = node->left;
    DiffNode* right = node->right;

    if (node->data.operation == OPERATION_TYPE_ADD) {
        if (   (   (   IsTrigSquare(left,  OPERATION_TYPE_SIN)
                    && IsTrigSquare(right, OPERATION_TYPE_COS))
                || (   IsTrigSquare(left,  OPERATION_TYPE_COS)
                    && IsTrigSquare(right, OPERATION_TYPE_SIN)))
            && EqualSubtrees(left->left->right, right->left->right)) {
            return CONSTANT(1.0);
        }
    } else if (   IsConstant(left, 0.0)
               && IsOperation(right, OPERATION_TYPE_SUB)
               && IsConstant(right->left, 0.0)) {
        return DiffTreeCopySubtree(right->right);
    }

    Term lhs = GetTerm(left);
    Term rhs = GetTerm(right);
    if (!EqualSubtrees(lhs.factor, rhs.factor)) return NULL;

    if (node->data.operation == OPERATION_TYPE_SUB) {
        rhs.coefficient = -rhs.coefficient;
    }

    return MakeTerm(lhs.coefficient + rhs.coefficient, lhs.factor);
}

// Only combine positive integer powers within the exact integer range of double.
static bool IsIntegerPower(const DiffNode* node) {
    if (!IsOperation(node, OPERATION_TYPE_POW)) return false;
    if (node->right->data.type != TOKEN_TYPE_CONSTANT) return false;

    double exponent = node->right->data.constant;

    return exponent >= 1.0 && exponent < 0x1p53 && floor(exponent) == exponent;
}

static DiffNode* MakePower(DiffNode* base, double exponent) {
    if (exponent >= 0x1p53) return NULL;

    return POW(DiffTreeCopySubtree(base), CONSTANT(exponent));
}

static DiffNode* SimplifyProduct(DiffNode* node) {
    DiffNode* left  = node->left;
    DiffNode* right = node->right;

    if (left->data.type == TOKEN_TYPE_CONSTANT || right->data.type == TOKEN_TYPE_CONSTANT) {
        Term outer = GetTerm(node);
        Term inner = GetTerm(outer.factor);
        if (inner.factor == outer.factor) return NULL;

        double product = outer.coefficient * inner.coefficient;
        if (product == 0.0) return NULL;

        return MakeTerm(product, inner.factor);
    }

    Term lhs = GetTerm(left);
    Term rhs = GetTerm(right);

    double left_power  = 1.0;
    double right_power = 1.0;

    if (IsIntegerPower(lhs.factor)) {
        left_power = lhs.factor->right->data.constant;
        lhs.factor = lhs.factor->left;
    }

    if (IsIntegerPower(rhs.factor)) {
        right_power = rhs.factor->right->data.constant;
        rhs.factor  = rhs.factor->left;
    }

    if (!EqualSubtrees(lhs.factor, rhs.factor)) return NULL;

    double coefficient = lhs.coefficient * rhs.coefficient;
    if (!isfinite(coefficient) || coefficient == 0.0) return NULL;

    DiffNode* power = MakePower(lhs.factor, left_power + right_power);
    if (power == NULL || coefficient == 1.0) return power;

    return MUL(CONSTANT(coefficient), power);
}

DiffNode* SimplifyAlgebra(DiffNode* node) {
    assert( node != NULL );
    assert( node->data.type == TOKEN_TYPE_OPERATION );

    switch (node->data.operation) {
    case OPERATION_TYPE_ADD:
    case OPERATION_TYPE_SUB:
        return SimplifySum(node);

    case OPERATION_TYPE_MUL:
        return SimplifyProduct(node);

    case OPERATION_TYPE_POW:
        if (IsIntegerPower(node) && IsIntegerPower(node->left)) {
            return MakePower(node->left->left,
                             node->left->right->data.constant * node->right->data.constant);
        }
        break;

    default:
        break;
    }

    return NULL;
}
