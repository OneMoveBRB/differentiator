#include "debug/dump.h"

#include <stdio.h>
#include <assert.h>

#define PTR_FMT(ptr) ((void*)(ptr))

static void DiffNodeDump(FILE* fp, DiffNode* node) {
    assert( fp != NULL );
    assert( node != NULL );

    switch (node->data.type) {
    case TOKEN_TYPE_OPERATION: {

#define OPERATION(op_id, op_name, op_enum)                                                         \
    if (node->data.operation == op_enum) {                                                         \
        fprintf(fp,                                                                                \
                "node%p [label=\"{{{<f0> %p "                                                      \
                "| <f1> type = OPERATION "                                                         \
                "| <f2> data = %s}} "                                                              \
                "| {<f3> left: %p | <f4> right: %p}}\"];\n\t",                                     \
                PTR_FMT(node), PTR_FMT(node), op_name, PTR_FMT(node->left), PTR_FMT(node->right)); \
    }

#include "ast/tokens/token_operations.inc"

#undef OPERATION

        break;
    }

    case TOKEN_TYPE_VARIABLE: {
        fprintf(fp,
                "node%p [label=\"{{{<f0> %p "
                "| <f1> type = VARIABLE "
                "| <f2> data = %s}} "
                "| { <f3> left: %p | <f4> right: %p}}\"];\n\t",
                PTR_FMT(node), PTR_FMT(node), node->data.variable, PTR_FMT(node->left),
                PTR_FMT(node->right));
        break;
    }

    case TOKEN_TYPE_CONSTANT: {
        fprintf(fp,
                "node%p [label=\"{{{<f0> %p "
                "| <f1> type = NUMBER "
                "| <f2> data = %lg}} "
                "| { <f3> left: %p | <f4> right: %p}}\"];\n\t",
                PTR_FMT(node), PTR_FMT(node), node->data.constant, PTR_FMT(node->left),
                PTR_FMT(node->right));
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
                    PTR_FMT(node), PTR_FMT(node->left));
        } else {
            fprintf(fp, "node%p:f3 -> node%p [color=red, arrowhead=normal];\n\t", PTR_FMT(node),
                    PTR_FMT(node->left));
            fprintf(fp, "node%p -> node%p:f3 [color=red, arrowhead=normal];\n\t",
                    PTR_FMT(node->left), PTR_FMT(node));
        }
    }

    if (node->right != NULL) {
        if (node->right->parent == node) {
            fprintf(fp, "node%p:f4 -> node%p [color=green, dir=both, arrowhead=normal];\n\t",
                    PTR_FMT(node), PTR_FMT(node->right));
        } else {
            fprintf(fp, "node%p:f4 -> node%p [color=green, arrowhead=normal];\n\t", PTR_FMT(node),
                    PTR_FMT(node->right));
            fprintf(fp, "node%p -> node%p:f4 [color=green, arrowhead=normal];\n\t",
                    PTR_FMT(node->right), PTR_FMT(node));
        }
    }
}

static void DumpSubtree(FILE* fp, DiffNode* node) {
    if (node == NULL) return;

    DiffNodeDump(fp, node);
    DumpSubtree(fp, node->left);
    DumpSubtree(fp, node->right);
}

int DiffTreeDump(DiffTree* tree, const char* path) {
    FILE* fp = fopen(path, "w");
    if (fp == NULL) return 1;

    fputs("digraph Tree { node [shape=record, style=filled, fillcolor=lightblue];\n", fp);
    DumpSubtree(fp, tree->root);
    fputs("}\n", fp);

    int failed = ferror(fp);
    return fclose(fp) != 0 || failed;
}
