#include "backend/differentiation.h"

#include <math.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>

#include "ast/dsl.h"

static const double kDecimalLogBase = 10.0;

static DiffNode* DifferentiateNode(DiffNode* node, const char* variable);

static bool DependsOn(const DiffNode* node, const char* variable) {
    if (node == NULL) return false;

    if (node->data.type == TOKEN_TYPE_VARIABLE) {
        return variable == NULL || strcmp(node->data.variable, variable) == 0;
    }

    return DependsOn(node->left, variable) || DependsOn(node->right, variable);
}

DiffTree* DifferentiateTree(DiffTree* tree, const char* variable) {
    assert( tree != NULL );

    DiffTree* new_tree = DiffTreeCtor();
    if (new_tree == NULL) {
        return NULL;
    }

    new_tree->root = DifferentiateNode(tree->root, variable);
    if (new_tree->root == NULL) return DiffTreeDtor(new_tree);

    DiffTreeUpdateSize(new_tree);

    return new_tree;
}

static DiffNode* DifferentiateNode(DiffNode* node, const char* variable) {
    if (node == NULL) return NULL;

    if (node->data.type == TOKEN_TYPE_VARIABLE) {
        return CONSTANT(DependsOn(node, variable) ? 1.0 : 0.0);
    }
    if (node->data.type == TOKEN_TYPE_CONSTANT || !DependsOn(node, variable)) {
        return CONSTANT(0.0);
    }

    assert( node->data.type == TOKEN_TYPE_OPERATION );

    switch (node->data.operation) {
    case OPERATION_TYPE_ADD:
        return ADD(dL, dR);

    case OPERATION_TYPE_SUB:
        return SUB(dL, dR);

    case OPERATION_TYPE_MUL:
        return ADD(MUL(dL, cR), MUL(cL, dR));

    case OPERATION_TYPE_DIV:
        if (!DependsOn(node->right, variable)) {
            return DIV(dL, cR);
        }

        return DIV(SUB(MUL(dL, cR), MUL(cL, dR)), POW(cR, CONSTANT(2.0)));

    case OPERATION_TYPE_POW:
        if (node->right->data.type == TOKEN_TYPE_CONSTANT) {
            double n = node->right->data.constant;
            if (n == 0.0) return CONSTANT(0.0);
            return MUL(MUL(CONSTANT(n), POW(cL, CONSTANT(n - 1.0))), dL);
        }

        if (!DependsOn(node->right, variable)) {
            return MUL(MUL(cR, POW(cL, SUB(cR, CONSTANT(1.0)))), dL);
        }

        if (!DependsOn(node->left, variable)) {
            return MUL(MUL(POW(cL, cR), LN(cL)), dR);
        }

        return MUL(POW(cL, cR), ADD(MUL(dR, LN(cL)), MUL(DIV(cR, cL), dL)));

    case OPERATION_TYPE_EXP:
        return MUL(UNARY_OPERATION(cR, OPERATION_TYPE_EXP), dR);

    case OPERATION_TYPE_SQRT:
        return DIV(dR, MUL(CONSTANT(2.0), SQRT(cR)));

    case OPERATION_TYPE_LN:
        return DIV(dR, cR);

    case OPERATION_TYPE_LOG:
        return DIV(dR, MUL(cR, CONSTANT(log(kDecimalLogBase))));

    case OPERATION_TYPE_SIN:
        return MUL(COS(cR), dR);

    case OPERATION_TYPE_COS:
        return SUB(CONSTANT(0.0), MUL(SIN(cR), dR));

    case OPERATION_TYPE_TAN:
        return DIV(dR, POW(COS(cR), CONSTANT(2.0)));

    case OPERATION_TYPE_COT:
        return SUB(CONSTANT(0.0), DIV(dR, POW(SIN(cR), CONSTANT(2.0))));

    case OPERATION_TYPE_SINH:
        return MUL(COSH(cR), dR);

    case OPERATION_TYPE_COSH:
        return MUL(SINH(cR), dR);

    case OPERATION_TYPE_TANH:
        return DIV(dR, POW(COSH(cR), CONSTANT(2.0)));

    case OPERATION_TYPE_COTH:
        return SUB(CONSTANT(0.0), DIV(dR, POW(SINH(cR), CONSTANT(2.0))));

    case OPERATION_TYPE_ASIN:
        return DIV(dR, SQRT(SUB(CONSTANT(1.0), POW(cR, CONSTANT(2.0)))));

    case OPERATION_TYPE_ACOS:
        return SUB(CONSTANT(0.0), DIV(dR, SQRT(SUB(CONSTANT(1.0), POW(cR, CONSTANT(2.0))))));

    case OPERATION_TYPE_ATAN:
        return DIV(dR, ADD(CONSTANT(1.0), POW(cR, CONSTANT(2.0))));

    case OPERATION_TYPE_ACOT:
        return SUB(CONSTANT(0.0), DIV(dR, ADD(CONSTANT(1.0), POW(cR, CONSTANT(2.0)))));

    default:
        assert(0);
    }

    assert(0);

    return NULL;
}
