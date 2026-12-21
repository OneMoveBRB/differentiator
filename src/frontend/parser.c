#include "frontend/parser.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <assert.h>

#include "ast/dsl.h"
#include "ast/tokens/token_def.h"
#include "dyn_arr/dyn_arr.h"

#define SKIP_SPACES(file_buffer, offset)                \
    while (isspace((unsigned char)file_buffer[offset])) { ++offset; }

static const size_t kMaxTokens = 512;

static Token*    LexicalAnalysis(const char* file_buffer);
static LexStatus LexParseBrackets(const char* file_buffer, size_t* offset, Token** tokens);
static LexStatus LexParseOperations(const char* file_buffer, size_t* offset, Token** tokens);
static LexStatus LexParseVariable(const char* file_buffer, size_t* offset, Token** tokens);
static LexStatus LexParseConstant(const char* file_buffer, size_t* offset, Token** tokens);
static LexStatus LexParseComma(const char* file_buffer, size_t* offset, Token** tokens);

static DiffTree* SyntacticAnalysis(Token* tokens);
static DiffNode* GetAddSub(Token* tokens, size_t* tokens_idx);
static DiffNode* GetMulDiv(Token* tokens, size_t* tokens_idx);
static DiffNode* GetUnary(Token* tokens, size_t* tokens_idx);
static DiffNode* GetPow(Token* tokens, size_t* tokens_idx);
static DiffNode* GetPrimary(Token* tokens, size_t* tokens_idx);
static DiffNode* GetFunc(Token* tokens, size_t* token_idx);
static DiffNode* GetVar(Token* tokens, size_t* token_idx);
static DiffNode* GetConst(Token* tokens, size_t* token_idx);
static inline size_t NextTokenIdx(size_t token_idx);
static inline void TokenDtor(Token* token);

DiffTree* ParseFileBuffer(const char* file_buffer) {
    assert( file_buffer != NULL );

    Token* tokens = LexicalAnalysis(file_buffer);
    if (tokens == NULL) {
        return NULL;
    }

    DiffTree* tree = SyntacticAnalysis(tokens);

    DYNARR_DTOR(tokens, TokenDtor);

    return tree;
}

// ----------------------------------- Lexer -----------------------------------

static Token* LexicalAnalysis(const char* file_buffer) {
    assert( file_buffer != NULL );

    size_t offset = 0;
    Token* tokens = NULL;

    LexStatus status = LEX_UNDEF;
    while (file_buffer[offset] != '\0') {
        SKIP_SPACES(file_buffer, offset);

        if (file_buffer[offset] == '\0') break;
        if (DYNARR_SIZE_U(tokens) >= kMaxTokens) {
            DYNARR_DTOR(tokens, TokenDtor);
            return NULL;
        }

        if (!DYNARR_MAY_BE_GROW(tokens, 1)) {
            DYNARR_DTOR(tokens, TokenDtor);
            return NULL;
        }

        status = LexParseBrackets(file_buffer, &offset, &tokens);
        if (status == LEX_SUCCESS) continue;

        status = LexParseOperations(file_buffer, &offset, &tokens);
        if (status == LEX_SUCCESS) continue;

        status = LexParseVariable(file_buffer, &offset, &tokens);
        if (status == LEX_SUCCESS) continue;

        status = LexParseConstant(file_buffer, &offset, &tokens);
        if (status == LEX_SUCCESS) continue;

        status = LexParseComma(file_buffer, &offset, &tokens);
        if (status == LEX_SUCCESS) continue;

        DYNARR_DTOR(tokens, TokenDtor);
        return NULL;
    }

    if (!DYNARR_PUSH(tokens, ((Token){TOKEN_TYPE_NULL_TERMINATOR, {0}}))) {
        DYNARR_DTOR(tokens, TokenDtor);
        return NULL;
    }

    return tokens;
}

static LexStatus LexParseBrackets(const char* file_buffer, size_t* offset, Token** tokens) {
    assert( file_buffer != NULL );

    Token  br_token     = {0};
    size_t br_name_size = 0;

#define BRACKET(br_id, br_name, br_enum)                                                        \
    br_name_size = strlen(br_name);                                                             \
    if (   br_id != 0                                                                           \
        && strncmp(&file_buffer[*offset], br_name, br_name_size) == 0) {                        \
        br_token = (Token){TOKEN_TYPE_BRACKET, {.bracket = br_enum}};                           \
        if (!DYNARR_PUSH(*tokens, br_token)) return LEX_FAILURE;                                \
        *offset += br_name_size;                                                                \
        return LEX_SUCCESS;                                                                     \
    }

#include "ast/tokens/token_brackets.inc"

#undef BRACKET

    return LEX_FAILURE;
}

static LexStatus LexParseOperations(const char* file_buffer, size_t* offset, Token** tokens) {
    assert( file_buffer != NULL );

    Token  op_token     = {0};
    size_t op_name_size = 0;

#define OPERATION(op_id, op_name, op_enum)                                                      \
    op_name_size = strlen(op_name);                                                             \
    if (   op_id != 0                                                                           \
        && strncmp(&file_buffer[*offset], op_name, op_name_size) == 0                           \
        && (!isalpha((unsigned char)op_name[0])                                                 \
            || (!isalnum((unsigned char)file_buffer[*offset + op_name_size])                    \
                && file_buffer[*offset + op_name_size] != '_'))) {                              \
        op_token = (Token){TOKEN_TYPE_OPERATION, {.operation = op_enum}};                       \
        if (!DYNARR_PUSH(*tokens, op_token)) return LEX_FAILURE;                                \
        *offset += op_name_size;                                                                \
        return LEX_SUCCESS;                                                                     \
    }

#include "ast/tokens/token_operations.inc"

#undef OPERATION

    return LEX_FAILURE;
}

static LexStatus LexParseVariable(const char* file_buffer, size_t* offset, Token** tokens) {
    assert( file_buffer != NULL );

    size_t offset_begin = *offset;
    size_t offset_iter  = offset_begin;

    if (!isalpha((unsigned char)file_buffer[offset_iter]) && file_buffer[offset_iter] != '_') {
        return LEX_FAILURE;
    }

    ++offset_iter;

    while (isalnum((unsigned char)file_buffer[offset_iter]) || file_buffer[offset_iter] == '_') {
        ++offset_iter;
    }

    size_t name_size = offset_iter - offset_begin;
    char*  variable  = (char*)calloc(name_size + 1, sizeof(char));
    if (variable == NULL) {
        return LEX_FAILURE;
    }

    memcpy(variable, file_buffer + offset_begin, name_size);

    if (!DYNARR_PUSH(*tokens, ((Token){TOKEN_TYPE_VARIABLE, {.variable = variable}}))) {
        free(variable);
        return LEX_FAILURE;
    }

    *offset = offset_iter;

    return LEX_SUCCESS;
}

static LexStatus LexParseConstant(const char* file_buffer, size_t* offset, Token** tokens) {
    assert( file_buffer != NULL );

    size_t offset_begin = *offset;

    if (!isdigit((unsigned char)file_buffer[offset_begin]) && file_buffer[offset_begin] != '.') {
        return LEX_FAILURE;
    }

    char*  end_of_constant_str = NULL;
    double constant            = strtod(file_buffer + offset_begin, &end_of_constant_str);
    if (end_of_constant_str == file_buffer + offset_begin || !isfinite(constant)) {
        return LEX_FAILURE;
    }

    if (!DYNARR_PUSH(*tokens, ((Token){TOKEN_TYPE_CONSTANT, {.constant = constant}}))) {
        return LEX_FAILURE;
    }

    *offset = (size_t)(end_of_constant_str - file_buffer);

    return LEX_SUCCESS;
}

static LexStatus LexParseComma(const char* file_buffer, size_t* offset, Token** tokens) {
    assert( file_buffer != NULL );

    if (file_buffer[*offset] != ',') {
        return LEX_FAILURE;
    }

    if (!DYNARR_PUSH(*tokens, ((Token){TOKEN_TYPE_COMMA, {0}}))) {
        return LEX_FAILURE;
    }

    ++(*offset);

    return LEX_SUCCESS;
}

// ----------------------------------- Syntax -----------------------------------

static DiffTree* SyntacticAnalysis(Token* tokens) {
    assert( tokens != NULL );

    const char* variable = NULL;
    for (size_t i = 0; i < DYNARR_SIZE_U(tokens); i++) {
        if (tokens[i].type != TOKEN_TYPE_VARIABLE) continue;

        if (variable == NULL) {
            variable = tokens[i].variable;
        } else if (strcmp(variable, tokens[i].variable) != 0) {
            return NULL;
        }
    }

    DiffTree* tree = DiffTreeCtor();
    if (tree == NULL) {
        return NULL;
    }

    size_t tokens_idx = 0;

    tree->root = GetAddSub(tokens, &tokens_idx);
    if (tree->root == NULL || tokens[tokens_idx].type != TOKEN_TYPE_NULL_TERMINATOR) {
        return DiffTreeDtor(tree);
    }

    DiffTreeUpdateSize(tree);

    return tree;
}

static DiffNode* GetAddSub(Token* tokens, size_t* tokens_idx) {
    assert( tokens != NULL );

    size_t cur_token_idx = *tokens_idx;

    DiffNode* res_node = GetMulDiv(tokens, &cur_token_idx);
    if (res_node == NULL) return NULL;

    DiffNode*     right_node = NULL;
    OperationType operation  = OPERATION_TYPE_UNDEF;
    while (tokens[cur_token_idx].type                         == TOKEN_TYPE_OPERATION
            && ((operation = tokens[cur_token_idx].operation) == OPERATION_TYPE_ADD
                ||                                  operation == OPERATION_TYPE_SUB)) {

        cur_token_idx = NextTokenIdx(cur_token_idx);
        right_node = GetMulDiv(tokens, &cur_token_idx);
        if (right_node == NULL) return DiffTreeDeleteSubtree(res_node);

        res_node = BINARY_OPERATION(res_node, right_node, (int)operation);
        if (res_node == NULL) return NULL;
    }

    *tokens_idx = cur_token_idx;

    return res_node;
}

static DiffNode* GetMulDiv(Token* tokens, size_t* tokens_idx) {
    assert( tokens != NULL );

    size_t cur_token_idx = *tokens_idx;

    DiffNode* res_node = GetUnary(tokens, &cur_token_idx);
    if (res_node == NULL) return NULL;

    DiffNode*     right_node = NULL;
    OperationType operation  = OPERATION_TYPE_UNDEF;
    while (tokens[cur_token_idx].type                         == TOKEN_TYPE_OPERATION
            && ((operation = tokens[cur_token_idx].operation) == OPERATION_TYPE_MUL
                ||                                  operation == OPERATION_TYPE_DIV)) {

        cur_token_idx = NextTokenIdx(cur_token_idx);
        right_node = GetUnary(tokens, &cur_token_idx);
        if (right_node == NULL) return DiffTreeDeleteSubtree(res_node);

        res_node = BINARY_OPERATION(res_node, right_node, (int)operation);
        if (res_node == NULL) return NULL;
    }

    *tokens_idx = cur_token_idx;

    return res_node;
}

static DiffNode* GetUnary(Token* tokens, size_t* tokens_idx) {
    assert( tokens != NULL );

    size_t cur_token_idx = *tokens_idx;
    if (   tokens[cur_token_idx].type != TOKEN_TYPE_OPERATION
        || (   tokens[cur_token_idx].operation != OPERATION_TYPE_ADD
            && tokens[cur_token_idx].operation != OPERATION_TYPE_SUB)) {
        return GetPow(tokens, tokens_idx);
    }

    OperationType operation = tokens[cur_token_idx].operation;
    cur_token_idx = NextTokenIdx(cur_token_idx);

    DiffNode* res_node = GetUnary(tokens, &cur_token_idx);
    if (res_node == NULL) return NULL;

    *tokens_idx = cur_token_idx;

    if (operation == OPERATION_TYPE_SUB) {
        return SUB(CONSTANT(0.0), res_node);
    }

    return res_node;
}

static DiffNode* GetPow(Token* tokens, size_t* tokens_idx) {
    assert( tokens != NULL );

    size_t cur_token_idx = *tokens_idx;

    DiffNode* res_node = GetPrimary(tokens, &cur_token_idx);
    if (res_node == NULL) return NULL;

    DiffNode* power_node = NULL;
    if (   tokens[cur_token_idx].type      == TOKEN_TYPE_OPERATION
        && tokens[cur_token_idx].operation == OPERATION_TYPE_POW) {
        cur_token_idx = NextTokenIdx(cur_token_idx);
        power_node = GetUnary(tokens, &cur_token_idx);
        if (power_node == NULL) return DiffTreeDeleteSubtree(res_node);

        res_node = POW(res_node, power_node);
    }

    *tokens_idx = cur_token_idx;

    return res_node;
}

static DiffNode* GetPrimary(Token* tokens, size_t* tokens_idx) {
    assert( tokens != NULL );

    DiffNode* res_node = NULL;
    if ((res_node = GetConst(tokens, tokens_idx)) != NULL) {
        return res_node;
    }

    if ((res_node = GetFunc(tokens, tokens_idx)) != NULL) {
        return res_node;
    }

    if ((res_node = GetVar(tokens, tokens_idx)) != NULL) {
        return res_node;
    }

    size_t cur_token_idx = *tokens_idx;

    if (   tokens[cur_token_idx].type    == TOKEN_TYPE_BRACKET
        && tokens[cur_token_idx].bracket == BRACKET_TYPE_OPEN) {
        cur_token_idx = NextTokenIdx(cur_token_idx);
    } else {
        return NULL;
    }

    res_node = GetAddSub(tokens, &cur_token_idx);
    if (res_node == NULL) return NULL;

    if (   tokens[cur_token_idx].type    == TOKEN_TYPE_BRACKET
        && tokens[cur_token_idx].bracket == BRACKET_TYPE_CLOSE) {
        cur_token_idx = NextTokenIdx(cur_token_idx);
    } else {
        return DiffTreeDeleteSubtree(res_node);
    }

    *tokens_idx = cur_token_idx;

    return res_node;
}

static DiffNode* GetFunc(Token* tokens, size_t* token_idx) {
    assert( tokens != NULL );

    size_t cur_token_idx = *token_idx;

    if (tokens[cur_token_idx].type != TOKEN_TYPE_OPERATION) {
        return NULL;
    }

    OperationType operation = tokens[cur_token_idx].operation;

    if (   operation == OPERATION_TYPE_ADD
        || operation == OPERATION_TYPE_SUB
        || operation == OPERATION_TYPE_MUL
        || operation == OPERATION_TYPE_DIV
        || operation == OPERATION_TYPE_POW) {
        return NULL;
    }

    cur_token_idx = NextTokenIdx(cur_token_idx);

    DiffNode* expr_node = NULL;
    if (   tokens[cur_token_idx].type    == TOKEN_TYPE_BRACKET
        && tokens[cur_token_idx].bracket == BRACKET_TYPE_OPEN) {
        cur_token_idx = NextTokenIdx(cur_token_idx);
    } else {
        return NULL;
    }

    expr_node = GetAddSub(tokens, &cur_token_idx);
    if (expr_node == NULL) return NULL;

    if (   tokens[cur_token_idx].type    == TOKEN_TYPE_BRACKET
        && tokens[cur_token_idx].bracket == BRACKET_TYPE_CLOSE) {
        cur_token_idx = NextTokenIdx(cur_token_idx);
    } else {
        return DiffTreeDeleteSubtree(expr_node);
    }

    *token_idx = cur_token_idx;

    return UNARY_OPERATION(expr_node, (int)operation);
}

static DiffNode* GetVar(Token* tokens, size_t* token_idx) {
    assert( tokens != NULL );

    size_t cur_token_idx = *token_idx;

    if (tokens[cur_token_idx].type != TOKEN_TYPE_VARIABLE) {
        return NULL;
    }

    ++(*token_idx);
    return VARIABLE(tokens[cur_token_idx].variable);
}

static DiffNode* GetConst(Token* tokens, size_t* token_idx) {
    assert( tokens != NULL );

    size_t cur_token_idx = *token_idx;

    if (tokens[cur_token_idx].type != TOKEN_TYPE_CONSTANT) {
        return NULL;
    }

    ++(*token_idx);
    return CONSTANT(tokens[cur_token_idx].constant);
}

static inline size_t NextTokenIdx(size_t token_idx) {
    return token_idx + 1;
}

static inline void TokenDtor(Token* token) {
    assert( token != NULL );

    if (token->type == TOKEN_TYPE_VARIABLE) {
        free(token->variable);
    }
}
