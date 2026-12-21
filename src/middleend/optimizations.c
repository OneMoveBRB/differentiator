#include "middleend/optimizations.h"

#include <math.h>
#include <stdbool.h>
#include <assert.h>

#include "common/error.h"
#include "ast/dsl.h"
#include "middleend/algebra.h"

#define IS_EQUAL(ptr, val) (ptr->data.type == TOKEN_TYPE_CONSTANT && ptr->data.constant == (val))

static DiffNode* DiffNodeOptimization(DiffNode* node, bool* changed);
static DiffNode* FoldConstants(DiffNode* node);

void OptimizeTree(DiffTree* tree) {
    assert( tree != NULL );

    bool changed = false;

    do {
        changed = false;
        tree->root = DiffNodeOptimization(tree->root, &changed);
    } while (changed);

    DiffTreeUpdateSize(tree);
}

static DiffNode* DiffNodeOptimization(DiffNode* node, bool* changed) {
    assert( node != NULL );

    if (node->data.type != TOKEN_TYPE_OPERATION) {
        return node;
    }

    TokenType left_type = TOKEN_TYPE_UNDEFINED;
    TokenType right_type = TOKEN_TYPE_UNDEFINED;

    if (node->left != NULL) {
        node->left = DiffNodeOptimization(node->left, changed);
        left_type = node->left->data.type;
    }

    if (node->right != NULL) {
        node->right = DiffNodeOptimization(node->right, changed);
        right_type = node->right->data.type;
    }

    OperationType operation = node->data.operation;
    if (   (   operation == OPERATION_TYPE_DIV
            || operation == OPERATION_TYPE_COT
            || operation == OPERATION_TYPE_COTH)
        && IS_EQUAL(node->right, 0.0)) {
        DiffSetError(DIFF_DOMAIN_ERROR, DIFF_NO_POSITION, "Division by zero");
        return node;
    }

    if ((left_type == TOKEN_TYPE_UNDEFINED || left_type == TOKEN_TYPE_CONSTANT) &&
        right_type == TOKEN_TYPE_CONSTANT) {
        DiffNode* result = FoldConstants(node);
        if (result == NULL) return node;
        if (!isfinite(result->data.constant)) {
            if (isnan(result->data.constant) || node->data.operation == OPERATION_TYPE_LN
                || node->data.operation == OPERATION_TYPE_LOG || IS_EQUAL(node->right, 0.0)
                || (node->left != NULL && IS_EQUAL(node->left, 0.0))) {
                DiffSetError(DIFF_DOMAIN_ERROR, DIFF_NO_POSITION, "Undefined constant expression");
            } else {
                DiffSetError(DIFF_RANGE_ERROR, DIFF_NO_POSITION,
                             "Constant expression out of range");
            }

            DiffNodeDtor(result);
            return node;
        }

        *changed = true;
        DiffTreeDeleteSubtree(node);
        return result;
    }

    DiffNode* left  = node->left;
    DiffNode* right = node->right;

    if (left == NULL) return node;

    DiffNode* result = NULL;

    switch (node->data.operation) {
    case OPERATION_TYPE_ADD:
        if (IS_EQUAL(left, 0.0)) result = right;
        else if (IS_EQUAL(right, 0.0)) result = left;
        break;

    case OPERATION_TYPE_SUB:
        if (IS_EQUAL(right, 0.0)) result = left;
        break;

    case OPERATION_TYPE_MUL:
        if (IS_EQUAL(left, 0.0) || IS_EQUAL(right, 1.0)) result = left;
        else if (IS_EQUAL(right, 0.0) || IS_EQUAL(left, 1.0)) result = right;
        break;

    case OPERATION_TYPE_DIV:
        if (IS_EQUAL(left, 0.0) || IS_EQUAL(right, 1.0)) result = left;
        break;

    case OPERATION_TYPE_POW:
        if (IS_EQUAL(right, 0.0)) result = CONSTANT(1.0);
        else if (IS_EQUAL(left, 1.0) || IS_EQUAL(right, 1.0)) result = left;
        break;
    default:
        break;
    }

    if (result == NULL) {
        result = SimplifyAlgebra(node);
    }

    if (result == NULL) return node;

    *changed = true;

    if (result == left) node->left = NULL;
    if (result == right) node->right = NULL;

    result->parent = node->parent;
    DiffTreeDeleteSubtree(node);
    return result;
}

static DiffNode* FoldConstants(DiffNode* node) {
    assert( node != NULL );

    double left_const = 0.0;
    double right_const = node->right->data.constant;

    if (node->left != NULL) {
        left_const = node->left->data.constant;
    }

    switch (node->data.operation) {
    case OPERATION_TYPE_ADD:
        return CONSTANT(left_const + right_const);

    case OPERATION_TYPE_SUB:
        return CONSTANT(left_const - right_const);

    case OPERATION_TYPE_MUL:
        return CONSTANT(left_const * right_const);

    case OPERATION_TYPE_DIV:
        return CONSTANT(left_const / right_const);

    case OPERATION_TYPE_POW:
        return CONSTANT(pow(left_const, right_const));

    case OPERATION_TYPE_EXP:
        return CONSTANT(exp(right_const));

    case OPERATION_TYPE_SQRT:
        return CONSTANT(sqrt(right_const));

    case OPERATION_TYPE_LN:
        return CONSTANT(log(right_const));

    case OPERATION_TYPE_LOG:
        return CONSTANT(log10(right_const));

    case OPERATION_TYPE_SIN:
        return CONSTANT(sin(right_const));

    case OPERATION_TYPE_COS:
        return CONSTANT(cos(right_const));

    case OPERATION_TYPE_TAN:
        return CONSTANT(tan(right_const));

    case OPERATION_TYPE_COT:
        return CONSTANT(1.0 / tan(right_const));

    case OPERATION_TYPE_SINH:
        return CONSTANT(sinh(right_const));

    case OPERATION_TYPE_COSH:
        return CONSTANT(cosh(right_const));

    case OPERATION_TYPE_TANH:
        return CONSTANT(tanh(right_const));

    case OPERATION_TYPE_COTH:
        return CONSTANT(1.0 / tanh(right_const));

    case OPERATION_TYPE_ASIN:
        return CONSTANT(asin(right_const));

    case OPERATION_TYPE_ACOS:
        return CONSTANT(acos(right_const));

    case OPERATION_TYPE_ATAN:
        return CONSTANT(atan(right_const));

    case OPERATION_TYPE_ACOT:
        return CONSTANT(atan2(1.0, right_const));

    case OPERATION_TYPE_UNDEF:

    default:
        assert(0);
    }

    assert(0);

    return node;
}
