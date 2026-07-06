#include "../include/diff_tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <assert.h>

#include "../clibs/stack/include/stack.h"

#define FREE(ptr)           \
    do {                    \
        free(ptr);          \
        ptr = NULL;         \
    } while (0);            \

#define va_arg_enum(type) ((type)va_arg(args, int))

DiffTree* DiffTreeCtor() {
    DiffTree* tree = (DiffTree*)calloc(1, sizeof(DiffTree));
    if (tree == NULL) {
        return NULL;
    }

    return tree;
}

DiffNode* DiffNodeCtor(DiffNode* left, DiffNode* right, DiffNode* parent, TokenType token_type, ...) {
    DiffNode* node = (DiffNode*)calloc(1, sizeof(DiffNode));
    if (node == NULL) {
        return NULL;
    }

    va_list args;
    va_start(args, token_type);

    switch (token_type) {
    case TOKEN_TYPE_OPERATION: {
        node->data.type = TOKEN_TYPE_OPERATION;
        node->data.operation = va_arg_enum(OperationType);
        break;
    }
    
    case TOKEN_TYPE_VARIABLE: {
        node->data.type = TOKEN_TYPE_VARIABLE;
        node->data.variable = strdup(va_arg(args, const char*));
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
        break;
    }

    // memcpy(&node->data, data, sizeof(Token));

    node->left = left;
    node->right = right;
    node->parent = parent;

    return node;
}

DiffNode* DiffNodeDtor(DiffNode* node) {
    if (node == NULL) return NULL;

    FREE(node);

    return NULL;
}

DiffTree* DiffTreeDtor(DiffTree* tree) {
    assert( tree != NULL );

    if (tree->size == 0) {
        FREE(tree);
        return NULL;
    }

    Stack* stack = StackCtor(0, sizeof(DiffNode*), "DiffTreeDtorStack");
    assert( stack != NULL );

    StackPush(stack, &tree->root);

    while (stack->meta.size > 0) {
        DiffNode* node = *(DiffNode**)StackPop(stack);
        assert( node != NULL );

        if (node->left  != NULL) {
            StackPush(stack, &node->left);
        }
        if (node->right != NULL) {
            StackPush(stack, &node->right);
        }

        node = DiffNodeDtor(node);
    }

    stack = StackDtor(stack);

    FREE(tree);

    return NULL;
}
