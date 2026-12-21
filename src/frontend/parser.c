#include "frontend/parser.h"

#include <assert.h>
#include <string.h>

#include "frontend/lexer.h"
#include "common/error.h"
#include "ast/dsl.h"
#include "dyn_arr/dyn_arr.h"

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

DiffTree* ParseFileBuffer(const char* file_buffer, bool single_variable) {
    assert( file_buffer != NULL );

    Token* tokens = LexicalAnalysis(file_buffer);
    if (tokens == NULL) {
        return NULL;
    }

    DiffTree* tree = SyntacticAnalysis(tokens);

    if (tree != NULL && single_variable) {
        const char* variable = NULL;
        for (size_t i = 0; i < DYNARR_SIZE_U(tokens); i++) {
            if (tokens[i].type != TOKEN_TYPE_VARIABLE) continue;

            if (variable == NULL) {
                variable = tokens[i].variable;
            } else if (strcmp(variable, tokens[i].variable) != 0) {
                DiffSetError(DIFF_AMBIGUOUS_VARIABLE, tokens[i].position,
                             "Multiple variables, specify the differentiation variable");
                tree = DiffTreeDtor(tree);
                break;
            }
        }
    }

    DestroyTokens(tokens);

    return tree;
}

// ----------------------------------- Syntax -----------------------------------

static DiffTree* SyntacticAnalysis(Token* tokens) {
    assert( tokens != NULL );

    if (tokens[0].type == TOKEN_TYPE_NULL_TERMINATOR) {
        DiffSetError(DIFF_INVALID_INPUT, tokens[0].position, "Empty expression");
        return NULL;
    }

    DiffTree* tree = DiffTreeCtor();
    if (tree == NULL) {
        return NULL;
    }

    size_t tokens_idx = 0;

    tree->root = GetAddSub(tokens, &tokens_idx);
    if (tree->root == NULL || tokens[tokens_idx].type != TOKEN_TYPE_NULL_TERMINATOR) {
        DiffSetError(DIFF_SYNTAX_ERROR, tokens[tokens_idx].position, "Unexpected token");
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

static bool IsBracket(Token token, BracketType bracket) {
    return token.type == TOKEN_TYPE_BRACKET && token.bracket == bracket;
}

static bool IsOpening(Token token) {
    return    IsBracket(token, BRACKET_TYPE_OPEN)
           || IsBracket(token, BRACKET_TYPE_BRACE_OPEN)
           || IsBracket(token, BRACKET_TYPE_SQUARE_OPEN)
           || IsBracket(token, BRACKET_TYPE_LEFT_ROUND)
           || IsBracket(token, BRACKET_TYPE_LEFT_SQUARE);
}

static bool ImplicitProduct(Token previous, Token next) {
    if (   next.type == TOKEN_TYPE_PI
        || next.type == TOKEN_TYPE_FRACTION
        || next.type == TOKEN_TYPE_FUNCTION
        || next.type == TOKEN_TYPE_LOG_BASE) return true;

    if (IsBracket(next, BRACKET_TYPE_LEFT_ROUND) || IsBracket(next, BRACKET_TYPE_LEFT_SQUARE)) {
        return true;
    }

    if (previous.type != TOKEN_TYPE_CONSTANT && previous.type != TOKEN_TYPE_PI
        && previous.type != TOKEN_TYPE_BRACKET) return false;

    return    IsOpening(next) || next.type == TOKEN_TYPE_VARIABLE
           || (next.type == TOKEN_TYPE_OPERATION && next.operation > OPERATION_TYPE_POW);
}

static DiffNode* GetMulDiv(Token* tokens, size_t* tokens_idx) {
    assert( tokens != NULL );

    size_t cur_token_idx = *tokens_idx;

    DiffNode* res_node = GetUnary(tokens, &cur_token_idx);
    if (res_node == NULL) return NULL;

    DiffNode*     right_node = NULL;
    OperationType operation  = OPERATION_TYPE_UNDEF;
    while (true) {
        Token next = tokens[cur_token_idx];
        if (   next.type == TOKEN_TYPE_OPERATION
            && (next.operation == OPERATION_TYPE_MUL || next.operation == OPERATION_TYPE_DIV)) {
            operation = next.operation;
            cur_token_idx = NextTokenIdx(cur_token_idx);
        } else if (ImplicitProduct(tokens[cur_token_idx - 1], next)) {
            operation = OPERATION_TYPE_MUL;
        } else {
            break;
        }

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

static DiffNode* GetGroup(Token* tokens, size_t* tokens_idx) {
    size_t cur_token_idx = *tokens_idx;
    Token  open          = tokens[cur_token_idx];

    BracketType close = BRACKET_TYPE_CLOSE;
    if (IsBracket(open, BRACKET_TYPE_LEFT_ROUND))  close = BRACKET_TYPE_RIGHT_ROUND;
    if (IsBracket(open, BRACKET_TYPE_LEFT_SQUARE)) close = BRACKET_TYPE_RIGHT_SQUARE;
    if (IsBracket(open, BRACKET_TYPE_BRACE_OPEN))  close = BRACKET_TYPE_BRACE_CLOSE;
    if (IsBracket(open, BRACKET_TYPE_SQUARE_OPEN)) close = BRACKET_TYPE_SQUARE_CLOSE;

    cur_token_idx = NextTokenIdx(cur_token_idx);
    DiffNode* res_node = GetAddSub(tokens, &cur_token_idx);
    if (res_node == NULL) return NULL;

    if (!IsBracket(tokens[cur_token_idx], close)) {
        DiffSetError(DIFF_SYNTAX_ERROR, tokens[cur_token_idx].position,
                     "Missing or mismatched closing delimiter");
        return DiffTreeDeleteSubtree(res_node);
    }

    *tokens_idx = NextTokenIdx(cur_token_idx);

    return res_node;
}

static DiffNode* GetBracedArgument(Token* tokens, size_t* tokens_idx) {
    if (!IsBracket(tokens[*tokens_idx], BRACKET_TYPE_BRACE_OPEN)) {
        DiffSetError(DIFF_SYNTAX_ERROR, tokens[*tokens_idx].position,
                     "Expected argument in braces");
        return NULL;
    }

    return GetGroup(tokens, tokens_idx);
}

static DiffNode* GetFraction(Token* tokens, size_t* tokens_idx) {
    size_t cur_token_idx = NextTokenIdx(*tokens_idx);

    DiffNode* numerator = GetBracedArgument(tokens, &cur_token_idx);
    if (numerator == NULL) return NULL;

    DiffNode* denominator = GetBracedArgument(tokens, &cur_token_idx);
    if (denominator == NULL) return DiffTreeDeleteSubtree(numerator);

    *tokens_idx = cur_token_idx;

    return DIV(numerator, denominator);
}

static DiffNode* GetPrimary(Token* tokens, size_t* tokens_idx) {
    assert( tokens != NULL );

    Token token = tokens[*tokens_idx];
    if (IsOpening(token)) return GetGroup(tokens, tokens_idx);

    switch (token.type) {
    case TOKEN_TYPE_PI:
    case TOKEN_TYPE_CONSTANT:
        return GetConst(tokens, tokens_idx);

    case TOKEN_TYPE_VARIABLE:
        return GetVar(tokens, tokens_idx);

    case TOKEN_TYPE_FRACTION:
        return GetFraction(tokens, tokens_idx);

    case TOKEN_TYPE_OPERATION:
        if (token.operation > OPERATION_TYPE_POW) return GetFunc(tokens, tokens_idx);
        break;

    case TOKEN_TYPE_FUNCTION:
    case TOKEN_TYPE_LOG_BASE:
        return GetFunc(tokens, tokens_idx);

    default:
        break;
    }

    DiffSetError(DIFF_SYNTAX_ERROR, token.position, "Expected number, variable, function or group");
    return NULL;
}

static DiffNode* GetFunc(Token* tokens, size_t* token_idx) {
    assert( tokens != NULL );

    Token  function      = tokens[*token_idx];
    size_t cur_token_idx = NextTokenIdx(*token_idx);
    Token  next          = tokens[cur_token_idx];

    bool indexed_root =    function.type == TOKEN_TYPE_FUNCTION
                        && function.operation == OPERATION_TYPE_SQRT
                        && IsBracket(next, BRACKET_TYPE_SQUARE_OPEN);

    DiffNode* parameter = NULL;
    if (indexed_root || function.type == TOKEN_TYPE_LOG_BASE) {
        parameter = GetPrimary(tokens, &cur_token_idx);
        if (parameter == NULL) return NULL;
    } else if (   function.type == TOKEN_TYPE_FUNCTION
               && next.type == TOKEN_TYPE_OPERATION && next.operation == OPERATION_TYPE_POW) {
        cur_token_idx = NextTokenIdx(cur_token_idx);
        parameter = GetPrimary(tokens, &cur_token_idx);
        if (parameter == NULL) return NULL;
    }

    DiffNode* expr_node = NULL;
    if (indexed_root) {
        expr_node = GetBracedArgument(tokens, &cur_token_idx);
    } else if (IsOpening(tokens[cur_token_idx])) {
        expr_node = GetGroup(tokens, &cur_token_idx);
    } else if (function.type != TOKEN_TYPE_OPERATION) {
        bool coefficient = tokens[cur_token_idx].type == TOKEN_TYPE_CONSTANT;
        expr_node = GetUnary(tokens, &cur_token_idx);
        if (expr_node != NULL && coefficient && tokens[cur_token_idx].type == TOKEN_TYPE_VARIABLE) {
            DiffNode* factor = GetPow(tokens, &cur_token_idx);
            expr_node = MUL(expr_node, factor);
        }
    } else {
        DiffSetError(DIFF_SYNTAX_ERROR, tokens[cur_token_idx].position,
                     "Expected function argument in parentheses");
    }

    if (expr_node == NULL) return DiffTreeDeleteSubtree(parameter);

    *token_idx = cur_token_idx;

    if (indexed_root) return POW(expr_node, DIV(CONSTANT(1.0), parameter));
    if (function.type == TOKEN_TYPE_LOG_BASE) return DIV(LN(expr_node), LN(parameter));

    DiffNode* result = UNARY_OPERATION(expr_node, (int)function.operation);
    if (parameter != NULL) return POW(result, parameter);

    return result;
}

static DiffNode* GetVar(Token* tokens, size_t* token_idx) {
    assert( tokens != NULL );

    size_t cur_token_idx = *token_idx;

    if (tokens[cur_token_idx].type != TOKEN_TYPE_VARIABLE) {
        return NULL;
    }

    if (   tokens[cur_token_idx + 1].type    == TOKEN_TYPE_BRACKET
        && tokens[cur_token_idx + 1].bracket == BRACKET_TYPE_OPEN) {
        DiffSetError(DIFF_UNKNOWN_FUNCTION, tokens[cur_token_idx].position, "Unknown function");
        return NULL;
    }

    ++(*token_idx);
    return VARIABLE(tokens[cur_token_idx].variable);
}

static DiffNode* GetConst(Token* tokens, size_t* token_idx) {
    assert( tokens != NULL );

    size_t cur_token_idx = *token_idx;

    if (   tokens[cur_token_idx].type != TOKEN_TYPE_CONSTANT
        && tokens[cur_token_idx].type != TOKEN_TYPE_PI) {
        return NULL;
    }

    ++(*token_idx);
    return CONSTANT(tokens[cur_token_idx].constant);
}

static inline size_t NextTokenIdx(size_t token_idx) {
    return token_idx + 1;
}

