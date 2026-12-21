#include "backend/printer.h"

#include <stdio.h>
#include <float.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

enum {
    NUMBER_BUFFER_SIZE = 64,
    POWER_BUFFER_SIZE  = 32
};

typedef enum {
    PRECEDENCE_NONE    = 0,
    PRECEDENCE_SUM     = 1,
    PRECEDENCE_PRODUCT = 2,
    PRECEDENCE_POWER   = 3,
    PRECEDENCE_ATOM    = 4
} Precedence;

typedef struct {
    char*  data;
    size_t size;
} OutputBuffer;

static const int kNumberPrecision = DBL_DECIMAL_DIG;

static const char* const kOperationNames[] = {
#define OPERATION(op_id, op_name, op_enum)    \
    [op_enum] = op_name,

#include "ast/tokens/token_operations.inc"

#undef OPERATION
};

static void PrintNode(OutputBuffer* buffer, const DiffNode* node);
static void AppendString(OutputBuffer* buffer, const char* str);
static void PrintLatexNode(OutputBuffer* buffer, const DiffNode* node, Precedence minimum);

char* PrintExpression(const DiffNode* root) {
    return PrintExpressionWithFormat(root, DIFF_FORMAT_TEXT);
}

static void RenderExpression(OutputBuffer* buffer, const DiffNode* root, DiffFormat format) {
    if (format == DIFF_FORMAT_LATEX) {
        PrintLatexNode(buffer, root, PRECEDENCE_NONE);
    } else {
        PrintNode(buffer, root);
    }
}

char* PrintExpressionWithFormat(const DiffNode* root, DiffFormat format) {
    assert( root != NULL );

    OutputBuffer buffer = {0};
    RenderExpression(&buffer, root, format);

    buffer.data = (char*)calloc(buffer.size + 1, sizeof(char));
    if (buffer.data == NULL) {
        return NULL;
    }

    buffer.size = 0;
    RenderExpression(&buffer, root, format);

    return buffer.data;
}

static void PrintNode(OutputBuffer* buffer, const DiffNode* node) {
    assert( buffer != NULL );
    assert( node   != NULL );

    if (node->data.type == TOKEN_TYPE_CONSTANT) {
        char constant[NUMBER_BUFFER_SIZE] = {0};
        const char* format = node->data.constant < 0.0 ? "(%.*g)" : "%.*g";

        snprintf(constant, sizeof(constant), format, kNumberPrecision, node->data.constant);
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

// ----------------------------------- LaTeX -----------------------------------

static void PrintLatexVariable(OutputBuffer* buffer, const char* name) {
    if (name[1] == '\0' && name[0] != '_') {
        AppendString(buffer, name);
        return;
    }

#define GREEK(symbol)                         \
    if (strcmp(name, symbol) == 0) {          \
        AppendString(buffer, "\\" symbol);    \
        return;                               \
    }

#include "ast/tokens/greek.inc"

#undef GREEK

    if (name[0] != '_' && name[1] == '_' && name[2] != '\0' && strchr(name + 2, '_') == NULL) {
        char symbol[2] = {name[0], '\0'};
        AppendString(buffer, symbol);
        AppendString(buffer, "_{");
        AppendString(buffer, name + 2);
        AppendString(buffer, "}");
        return;
    }

    AppendString(buffer, "\\mathrm{");
    for (size_t i = 0; name[i] != '\0'; i++) {
        char symbol[2] = {name[i], '\0'};
        if (name[i] == '_') AppendString(buffer, "\\");
        AppendString(buffer, symbol);
    }
    AppendString(buffer, "}");
}

static void PrintLatexNumber(OutputBuffer* buffer, double value, Precedence minimum) {
    char number[NUMBER_BUFFER_SIZE] = {0};
    snprintf(number, sizeof(number), "%.*g", kNumberPrecision, value);

    char* exponent = strchr(number, 'e');
    bool  brackets =    (number[0] == '-' && minimum >= PRECEDENCE_PRODUCT)
                     || (exponent != NULL && minimum >= PRECEDENCE_POWER);

    if (brackets) AppendString(buffer, "\\left(");
    if (exponent == NULL) {
        AppendString(buffer, number);
    } else {
        *exponent = '\0';
        AppendString(buffer, number);

        char power[POWER_BUFFER_SIZE] = {0};
        snprintf(power, sizeof(power), " \\cdot 10^{%d}", atoi(exponent + 1));
        AppendString(buffer, power);
    }
    if (brackets) AppendString(buffer, "\\right)");
}

static void PrintLatexFunction(OutputBuffer* buffer, const DiffNode* node) {
    OperationType operation = node->data.operation;

    if (operation == OPERATION_TYPE_SQRT) {
        AppendString(buffer, "\\sqrt{");
        PrintLatexNode(buffer, node->right, PRECEDENCE_NONE);
        AppendString(buffer, "}");
        return;
    }

    switch (operation) {
    case OPERATION_TYPE_ASIN: AppendString(buffer, "\\arcsin"); break;
    case OPERATION_TYPE_ACOS: AppendString(buffer, "\\arccos"); break;
    case OPERATION_TYPE_ATAN: AppendString(buffer, "\\arctan"); break;
    case OPERATION_TYPE_ACOT: AppendString(buffer, "\\operatorname{arccot}"); break;

    default:
        AppendString(buffer, "\\");
        AppendString(buffer, kOperationNames[operation]);
        break;
    }

    AppendString(buffer, "\\left(");
    PrintLatexNode(buffer, node->right, PRECEDENCE_NONE);
    AppendString(buffer, "\\right)");
}

static void PrintLatexNode(OutputBuffer* buffer, const DiffNode* node, Precedence minimum) {
    if (node->data.type == TOKEN_TYPE_VARIABLE) {
        PrintLatexVariable(buffer, node->data.variable);
        return;
    }

    if (node->data.type == TOKEN_TYPE_CONSTANT) {
        PrintLatexNumber(buffer, node->data.constant, minimum);
        return;
    }

    OperationType operation = node->data.operation;
    if (node->left == NULL) {
        PrintLatexFunction(buffer, node);
        return;
    }

    if (operation == OPERATION_TYPE_DIV) {
        AppendString(buffer, "\\frac{");
        PrintLatexNode(buffer, node->left, PRECEDENCE_NONE);
        AppendString(buffer, "}{");
        PrintLatexNode(buffer, node->right, PRECEDENCE_NONE);
        AppendString(buffer, "}");
        return;
    }

    Precedence priority = PRECEDENCE_SUM;
    if (operation == OPERATION_TYPE_MUL) priority = PRECEDENCE_PRODUCT;
    if (operation == OPERATION_TYPE_POW) priority = PRECEDENCE_POWER;

    bool brackets = priority < minimum;
    if (brackets) AppendString(buffer, "\\left(");

    if (operation == OPERATION_TYPE_POW) {
        PrintLatexNode(buffer, node->left, PRECEDENCE_ATOM);
        AppendString(buffer, "^{");
        PrintLatexNode(buffer, node->right, PRECEDENCE_NONE);
        AppendString(buffer, "}");

    } else if (   operation == OPERATION_TYPE_SUB
               && node->left->data.type == TOKEN_TYPE_CONSTANT
               && node->left->data.constant == 0.0) {
        AppendString(buffer, "-");
        PrintLatexNode(buffer, node->right, PRECEDENCE_PRODUCT);

    } else {
        PrintLatexNode(buffer, node->left, priority);

        if (operation == OPERATION_TYPE_MUL) {
            AppendString(buffer, " \\cdot ");
        } else {
            AppendString(buffer, operation == OPERATION_TYPE_ADD ? " + " : " - ");
        }

        Precedence right = operation == OPERATION_TYPE_MUL ? PRECEDENCE_POWER : PRECEDENCE_PRODUCT;
        PrintLatexNode(buffer, node->right, right);
    }

    if (brackets) AppendString(buffer, "\\right)");
}
