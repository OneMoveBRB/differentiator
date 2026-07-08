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

#ifdef DEBUG
static const char* kDiffTreeDumpFile = "debug/diff_tree.txt";

static void DiffNodeDump(FILE* fp, DiffNode* node);
#endif /* DEBUG */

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

    if (node->data.type == TOKEN_TYPE_VARIABLE) {
        FREE(node->data.variable);
    }

    FREE(node);

    return NULL;
}

DiffTree* DiffTreeDtor(DiffTree* tree) {
    assert( tree != NULL );

    if (tree->size == 0) {
        FREE(tree);
        return NULL;
    }

    Stack* stack = StackCtor(0, sizeof(DiffNode*), "debug/DiffTreeDtorStack");
    assert( stack != NULL );

    StackPush(stack, &tree->root);

    while (stack->meta.size > 0) {
        DiffNode** node_ptr = (DiffNode**)StackPop(stack);
        DiffNode*  node     = *node_ptr;
        assert( node != NULL );

        if (node->left  != NULL) {
            StackPush(stack, &node->left);
        }
        if (node->right != NULL) {
            StackPush(stack, &node->right);
        }

        node = DiffNodeDtor(node);
        FREE(node_ptr);
    }

    stack = StackDtor(stack);

    FREE(tree);

    return NULL;
}

DiffNode* DiffTreeCopySubtree(DiffNode* node) {
    assert( node != NULL );

    return NULL;
}

#ifdef DEBUG
int DiffTreeDump(DiffTree* tree) {
    assert( tree != NULL );

    Stack* stack = StackCtor(0, sizeof(DiffNode*), "debug/DiffTreeDumpStack");
    assert( stack != NULL );

    StackPush(stack, &tree->root);

    FILE* fp = fopen(kDiffTreeDumpFile, "w");
    if (fp == NULL) {
        return 1;
    }

    fprintf(fp, "digraph Tree {\n\t");
    fprintf(fp, "rankdir=HR;\n\t");
    fprintf(fp, "node [shape=record, style=filled, fillcolor=lightblue];\n\t");
    fprintf(fp, "edge [fontsize=10,  color=black];\n\n\t");

    while (stack->meta.size > 0) {
        DiffNode** node_ptr = (DiffNode**)StackPop(stack);
        DiffNode*  node     = *node_ptr;
        assert( node != NULL );

        if (node->left  != NULL) {
            StackPush(stack, &node->left);
        }
        if (node->right != NULL) {
            StackPush(stack, &node->right);
        }

        DiffNodeDump(fp, node);

        FREE(node_ptr);
    }

    stack = StackDtor(stack);

    fprintf(fp, "\n}");

    fclose(fp);

    return 0;
}

static void DiffNodeDump(FILE* fp, DiffNode* node) {
    assert(  fp  != NULL );
    assert( node != NULL );

    switch (node->data.type) {
    case TOKEN_TYPE_OPERATION: {

#define OPERATION(op_id, op_name, op_enum)  \
    if (node->data.operation == op_enum) {                                          \
        fprintf(fp, "node%p [label=\"{{{<f0> %p "                                   \
                                    "| <f1> type = OPERATION "                      \
                                    "| <f2> data = %s}} "                           \
                                    "| {<f3> left: %p | <f4> right: %p}}\"];\n\t",  \
                    node, node, op_name, node->left, node->right);                  \
        fprintf(stderr, "%d %d %d\n", node->data.operation, op_enum, op_id);        \
    }

#include "../include/tokens/token_operations.inc"

#undef OPERATION

        break;
    }

    case TOKEN_TYPE_VARIABLE: {
        fprintf(fp, "node%p [label=\"{{{<f0> %p "
                                    "| <f1> type = VARIABLE "
                                    "| <f2> data = %s}} "
                                    "| { <f3> left: %p | <f4> right: %p}}\"];\n\t", 
                node, node, node->data.variable, node->left, node->right);
        break;
    }

    case TOKEN_TYPE_CONSTANT: {
        fprintf(fp, "node%p [label=\"{{{<f0> %p "
                                    "| <f1> type = NUMBER "
                                    "| <f2> data = %lg}} "
                                    "| { <f3> left: %p | <f4> right: %p}}\"];\n\t", 
                node, node, node->data.constant, node->left, node->right);
        break;
    }

    case TOKEN_TYPE_UNDEFINED:
    case TOKEN_TYPE_BRACKET:
    case TOKEN_TYPE_COMMA:
    case TOKEN_TYPE_NULL_TERMINATOR:

    default:
        assert(0);
    }

    if (node->left != NULL) {
        if (node->left->parent == node) {
            fprintf(fp, "node%p:f3 -> node%p [color=red, dir=both, arrowhead=normal];\n\t", 
                        node, node->left);
        } else {
            fprintf(fp, "node%p:f3 -> node%p [color=red, arrowhead=normal];\n\t", node, node->left);
            fprintf(fp, "node%p -> node%p:f3 [color=red, arrowhead=normal];\n\t", node->left, node);
        }
    }

    if (node->right != NULL) {
        if (node->right->parent == node) {
            fprintf(fp, "node%p:f4 -> node%p [color=green, dir=both, arrowhead=normal];\n\t", 
                        node, node->right);
        } else {
            fprintf(fp, "node%p:f4 -> node%p [color=green, arrowhead=normal];\n\t", node, node->right);
            fprintf(fp, "node%p -> node%p:f4 [color=green, arrowhead=normal];\n\t", node->right, node);
        }
    }

}
#endif /* DEBUG */

