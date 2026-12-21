#include "backend/printer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

typedef struct {
    char*  data;
    size_t size;
} OutputBuffer;

static const char* const kOperationNames[] = {
#define OPERATION(op_id, op_name, op_enum)    \
    [op_enum] = op_name,

#include "ast/tokens/token_operations.inc"

#undef OPERATION
};

static void PrintNode(OutputBuffer* buffer, const DiffNode* node);
static void AppendString(OutputBuffer* buffer, const char* str);

char* PrintExpression(const DiffNode* root) {
    assert( root != NULL );

    OutputBuffer buffer = {0};
    PrintNode(&buffer, root);

    buffer.data = (char*)calloc(buffer.size + 1, sizeof(char));
    if (buffer.data == NULL) {
        return NULL;
    }

    buffer.size = 0;
    PrintNode(&buffer, root);

    return buffer.data;
}

static void PrintNode(OutputBuffer* buffer, const DiffNode* node) {
    assert( buffer != NULL );
    assert( node   != NULL );

    if (node->data.type == TOKEN_TYPE_CONSTANT) {
        char constant[64] = {0};
        const char* format = node->data.constant < 0.0 ? "(%.17g)" : "%.17g";

        snprintf(constant, sizeof(constant), format, node->data.constant);
        AppendString(buffer, constant);
        return;
    }

    if (node->data.type == TOKEN_TYPE_VARIABLE) {
        AppendString(buffer, node->data.variable);
        return;
    }

    const char* operation = kOperationNames[node->data.operation];
    if (node->left == NULL) {
        AppendString(buffer, operation);
    }

    AppendString(buffer, "(");

    if (node->left != NULL) {
        PrintNode(buffer, node->left);
        AppendString(buffer, operation);
    }

    PrintNode(buffer, node->right);
    AppendString(buffer, ")");
}

static void AppendString(OutputBuffer* buffer, const char* str) {
    assert( buffer != NULL );
    assert( str    != NULL );

    size_t str_size = strlen(str);
    if (buffer->data != NULL) {
        memcpy(buffer->data + buffer->size, str, str_size);
    }

    buffer->size += str_size;
}
