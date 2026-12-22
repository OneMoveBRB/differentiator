#include "ast/diff_tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <assert.h>

#include "common/error.h"

#define FREE(ptr)          \
    do {                   \
        free(ptr);         \
        ptr = NULL;        \
    } while (0);

#define va_arg_enum(type) ((type)va_arg(args, int))

DiffTree* DiffTreeCtor(void) {
    DiffTree* tree = (DiffTree*)calloc(1, sizeof(DiffTree));
    if (tree == NULL) {
        DiffSetError(DIFF_MEMORY_ERROR, DIFF_NO_POSITION, "Cannot allocate expression tree");
        return NULL;
    }

    return tree;
}

DiffTree* DiffTreeDtor(DiffTree* tree) {
    if (tree == NULL) return NULL;

    DiffTreeDeleteSubtree(tree->root);

    FREE(tree);

    return NULL;
}

DiffNode* DiffNodeCtor(DiffNode* left, DiffNode* right, DiffNode* parent,
                       TokenType token_type, ...) {
    DiffNode* node = (DiffNode*)calloc(1, sizeof(DiffNode));
    if (node == NULL) {
        DiffSetError(DIFF_MEMORY_ERROR, DIFF_NO_POSITION, "Cannot allocate expression tree");
        DiffTreeDeleteSubtree(left);
        DiffTreeDeleteSubtree(right);
        return NULL;
    }

    va_list args;
    va_start(args, token_type);

    switch (token_type) {
    case TOKEN_TYPE_OPERATION: {
        node->data.type = TOKEN_TYPE_OPERATION;
        node->data.operation = va_arg_enum(OperationType);
        if (right == NULL || (left == NULL && node->data.operation <= OPERATION_TYPE_POW)) {
            va_end(args);
            DiffTreeDeleteSubtree(left);
            DiffTreeDeleteSubtree(right);
            free(node);
            return NULL;
        }
        break;
    }

    case TOKEN_TYPE_VARIABLE: {
        node->data.type = TOKEN_TYPE_VARIABLE;
        const char* name = va_arg(args, const char*);
        node->data.variable = malloc(strlen(name) + 1);
        if (node->data.variable == NULL) {
            DiffSetError(DIFF_MEMORY_ERROR, DIFF_NO_POSITION, "Cannot allocate expression tree");
            va_end(args);
            free(node);
            return NULL;
        }
        strcpy(node->data.variable, name);
        break;
    }

    case TOKEN_TYPE_CONSTANT: {
        node->data.type = TOKEN_TYPE_CONSTANT;
        node->data.constant = va_arg(args, double);
        break;
    }

    case TOKEN_TYPE_UNDEFINED:
    case TOKEN_TYPE_BRACKET:
    case TOKEN_TYPE_COMMA:

    default:
        assert(0);
    }

    va_end(args);

    if (left  != NULL) left->parent  = node;
    if (right != NULL) right->parent = node;

    node->left = left;
    node->right = right;
    node->parent = parent;

    return node;
}

DiffNode* DiffNodeDtor(DiffNode* node) {
    if (node == NULL) return NULL;

    if (node->data.type == TOKEN_TYPE_VARIABLE) {
        FREE(node->data.variable);
    }

    FREE(node);

    return NULL;
}

DiffNode* DiffTreeDeleteSubtree(DiffNode* node) {
    if (node == NULL) return NULL;

    DiffTreeDeleteSubtree(node->left);
    DiffTreeDeleteSubtree(node->right);

    return DiffNodeDtor(node);
}

DiffNode* DiffTreeCopySubtree(DiffNode* node) {
    if (node == NULL) return NULL;

    Token token = node->data;
    if (token.type == TOKEN_TYPE_VARIABLE) {
        return DiffNodeCtor(NULL, NULL, NULL, token.type, (const char*)token.variable);
    }

    if (token.type == TOKEN_TYPE_CONSTANT) {
        return DiffNodeCtor(NULL, NULL, NULL, token.type, token.constant);
    }

    DiffNode* left  = DiffTreeCopySubtree(node->left);
    DiffNode* right = DiffTreeCopySubtree(node->right);

    return DiffNodeCtor(left, right, NULL, token.type, (int)token.operation);
}

static size_t UpdateSubtree(DiffNode* node, DiffNode* parent) {
    if (node == NULL) return 0;

    node->parent = parent;

    return 1 + UpdateSubtree(node->left, node) + UpdateSubtree(node->right, node);
}

void DiffTreeUpdateSize(DiffTree* tree) {
    assert( tree != NULL );

    tree->size = UpdateSubtree(tree->root, NULL);
}

bool DiffTreeEqualSubtrees(const DiffNode* left, const DiffNode* right) {
    if (left == NULL || right == NULL) return left == right;
    if (left->data.type != right->data.type) return false;

    switch (left->data.type) {
    case TOKEN_TYPE_CONSTANT:
        return left->data.constant == right->data.constant;

    case TOKEN_TYPE_VARIABLE:
        return strcmp(left->data.variable, right->data.variable) == 0;

    case TOKEN_TYPE_OPERATION:
        return    left->data.operation == right->data.operation
               && DiffTreeEqualSubtrees(left->left,  right->left)
               && DiffTreeEqualSubtrees(left->right, right->right);

    default:
        return false;
    }
}
