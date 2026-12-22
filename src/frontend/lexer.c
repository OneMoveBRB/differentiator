#include "frontend/lexer.h"

#include <math.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <assert.h>

#include "common/error.h"
#include "ast/tokens/token_def.h"
#include "dyn_arr/dyn_arr.h"

#define SKIP_SPACES(file_buffer, offset) \
    while (isspace((unsigned char)file_buffer[offset])) { ++offset; }

typedef enum {
    LEX_UNDEF   = 0,
    LEX_SUCCESS = 1,
    LEX_FAILURE = 2
} LexStatus;

static const size_t kMaxTokens = 512;
static const double kPi        = 3.14159265358979323846;

typedef struct {
    const char*   name;
    OperationType operation;
} Command;

static const Command kCommands[] = {
#define OPERATION(op_id, op_name, op_enum) {op_name, op_enum},
#include "ast/tokens/token_operations.inc"
#undef OPERATION
    {"arcsin", OPERATION_TYPE_ASIN},
    {"arccos", OPERATION_TYPE_ACOS},
    {"arctan", OPERATION_TYPE_ATAN},
    {"arccot", OPERATION_TYPE_ACOT}
};

static const char* const kGreekNames[] = {
#define GREEK(name) name,
#include "ast/tokens/greek.inc"
#undef GREEK
};

static LexStatus LexParseBrackets(const char* file_buffer, size_t* offset, Token** tokens);
static LexStatus LexParseOperations(const char* file_buffer, size_t* offset, Token** tokens);
static LexStatus LexParseVariable(const char* file_buffer, size_t* offset, Token** tokens);
static LexStatus LexParseConstant(const char* file_buffer, size_t* offset, Token** tokens);
static LexStatus LexParseComma(const char* file_buffer, size_t* offset, Token** tokens);
static LexStatus LexParseCommand(const char* input, size_t* offset, Token** tokens);

static inline void TokenDtor(Token* token);

bool IsVariableName(const char* name) {
    if (!isalpha((unsigned char)name[0]) && name[0] != '_') return false;

    for (size_t i = 1; name[i] != '\0'; i++) {
        if (!isalnum((unsigned char)name[i]) && name[i] != '_') return false;
    }

#define OPERATION(op_id, op_name, op_enum)                                  \
    if (op_id != 0 && strcmp(name, op_name) == 0) return false;

#include "ast/tokens/token_operations.inc"

#undef OPERATION

    return true;
}

Token* LexicalAnalysis(const char* file_buffer) {
    assert( file_buffer != NULL );

    size_t offset = 0;
    Token* tokens = NULL;

    LexStatus status = LEX_UNDEF;
    while (file_buffer[offset] != '\0') {
        SKIP_SPACES(file_buffer, offset);

        if (file_buffer[offset] == '\0') break;
        if (DYNARR_SIZE_U(tokens) >= kMaxTokens) {
            DiffSetError(DIFF_TOKEN_LIMIT, offset, "Expression exceeds 512 tokens");
            DestroyTokens(tokens);
            return NULL;
        }

        if (!DYNARR_MAY_BE_GROW(tokens, 1)) {
            DiffSetError(DIFF_MEMORY_ERROR, offset, "Cannot grow token array");
            DestroyTokens(tokens);
            return NULL;
        }

        if (file_buffer[offset] == '\\') {
            if (LexParseCommand(file_buffer, &offset, &tokens) != LEX_SUCCESS) {
                DestroyTokens(tokens);
                return NULL;
            }
            continue;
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

        DiffSetError(DIFF_LEXICAL_ERROR, offset, "Invalid character or number");
        DestroyTokens(tokens);
        return NULL;
    }

    if (!DYNARR_PUSH(tokens, ((Token){TOKEN_TYPE_NULL_TERMINATOR, {0}, offset}))) {
        DiffSetError(DIFF_MEMORY_ERROR, offset, "Cannot append end token");
        DestroyTokens(tokens);
        return NULL;
    }

    return tokens;
}

static bool Match(const char* start, size_t size, const char* name) {
    return strlen(name) == size && memcmp(start, name, size) == 0;
}

static BracketType GetBracketType(const char* command, size_t size, char symbol) {
#define BRACKET(br_id, br_command, br_symbol, br_enum)                        \
    if (symbol == br_symbol && Match(command, size, br_command)) {            \
        return br_enum;                                                       \
    }

#include "ast/tokens/token_brackets.inc"

#undef BRACKET

    return BRACKET_TYPE_UNDEF;
}

// ----------------------------------- Text ------------------------------------

static LexStatus LexParseBrackets(const char* file_buffer, size_t* offset, Token** tokens) {
    assert( file_buffer != NULL );

    BracketType bracket = GetBracketType("", 0, file_buffer[*offset]);
    if (bracket == BRACKET_TYPE_UNDEF) return LEX_FAILURE;

    Token token = {TOKEN_TYPE_BRACKET, {.bracket = bracket}, *offset};
    if (!DYNARR_PUSH(*tokens, token)) return LEX_FAILURE;

    ++(*offset);

    return LEX_SUCCESS;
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
        op_token = (Token){TOKEN_TYPE_OPERATION, {.operation = op_enum}, *offset};              \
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

    size_t prefix_size = offset_iter - offset_begin;
    size_t index_size  = 0;

    if (file_buffer[offset_iter - 1] == '_' && file_buffer[offset_iter] == '{') {
        size_t index_begin = ++offset_iter;
        while (isalnum((unsigned char)file_buffer[offset_iter])) ++offset_iter;

        index_size = offset_iter - index_begin;
        if (index_size == 0 || file_buffer[offset_iter] != '}') {
            DiffSetError(DIFF_SYNTAX_ERROR, offset_iter, "Invalid variable subscript");
            return LEX_FAILURE;
        }
        ++offset_iter;
    }

    size_t name_size = prefix_size + index_size;
    char*  variable  = (char*)calloc(name_size + 1, sizeof(char));
    if (variable == NULL) {
        DiffSetError(DIFF_MEMORY_ERROR, *offset, "Cannot allocate identifier");
        return LEX_FAILURE;
    }

    memcpy(variable, file_buffer + offset_begin, prefix_size);
    if (index_size != 0) {
        memcpy(variable + prefix_size, file_buffer + offset_begin + prefix_size + 1, index_size);
    }

    if (!DYNARR_PUSH(*tokens, ((Token){TOKEN_TYPE_VARIABLE, {.variable = variable}, *offset}))) {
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
    errno = 0;
    double constant = strtod(file_buffer + offset_begin, &end_of_constant_str);
    if (!isfinite(constant) || (errno == ERANGE && constant == 0.0)) {
        DiffSetError(DIFF_RANGE_ERROR, *offset, "Number out of range");
        return LEX_FAILURE;
    }

    if (end_of_constant_str == file_buffer + offset_begin) {
        return LEX_FAILURE;
    }

    if (!DYNARR_PUSH(*tokens, ((Token){TOKEN_TYPE_CONSTANT, {.constant = constant}, *offset}))) {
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

    if (!DYNARR_PUSH(*tokens, ((Token){TOKEN_TYPE_COMMA, {0}, *offset}))) {
        return LEX_FAILURE;
    }

    ++(*offset);

    return LEX_SUCCESS;
}

// ----------------------------------- LaTeX -----------------------------------

static LexStatus ReadIdentifier(const char* input, size_t* offset, Token* token) {
    if (input[*offset] != '{') return LEX_FAILURE;

    const char* start = input + *offset + 1;
    const char* end   = strchr(start, '}');
    if (end == NULL) return LEX_FAILURE;

    char* name = (char*)calloc((size_t)(end - start) + 1, sizeof(char));
    if (name == NULL) {
        DiffSetError(DIFF_MEMORY_ERROR, *offset, "Cannot allocate identifier");
        return LEX_FAILURE;
    }

    size_t size = 0;
    for (const char* p = start; p < end; p++) {
        if (*p == '\\' && p[1] == '_') ++p;
        name[size++] = *p;
    }

    if (!IsVariableName(name)) {
        free(name);
        return LEX_FAILURE;
    }

    token->type     = TOKEN_TYPE_VARIABLE;
    token->variable = name;
    *offset = (size_t)(end - input) + 1;

    return LEX_SUCCESS;
}

static LexStatus LexParseCommand(const char* input, size_t* offset, Token** tokens) {
    size_t position = (*offset)++;
    if (input[*offset] != '\0' && strchr(",;:! ", input[*offset]) != NULL) {
        ++(*offset);
        return LEX_SUCCESS;
    }

    const char* start = input + *offset;
    while (isalpha((unsigned char)input[*offset])) ++(*offset);
    size_t size = *offset - position - 1;

    Token token = {.position = position};

    if (Match(start, size, "cdot") || Match(start, size, "times") || Match(start, size, "div")) {
        token.type      = TOKEN_TYPE_OPERATION;
        token.operation = Match(start, size, "div") ? OPERATION_TYPE_DIV : OPERATION_TYPE_MUL;
    } else if (   Match(start, size, "frac")
               || Match(start, size, "dfrac")
               || Match(start, size, "tfrac")) {
        token.type = TOKEN_TYPE_FRACTION;
    } else if (Match(start, size, "pi")) {
        token.type     = TOKEN_TYPE_PI;
        token.constant = kPi;
    } else if (Match(start, size, "left") || Match(start, size, "right")) {
        while (isspace((unsigned char)input[*offset])) ++(*offset);
        token.type    = TOKEN_TYPE_BRACKET;
        token.bracket = GetBracketType(start, size, input[*offset]);
        if (token.bracket == BRACKET_TYPE_UNDEF) {
            DiffSetError(DIFF_SYNTAX_ERROR, *offset, "Expected delimiter after sizing command");
            return LEX_FAILURE;
        }
        ++(*offset);
    } else if (Match(start, size, "mathrm")) {
        if (ReadIdentifier(input, offset, &token) != LEX_SUCCESS) {
            DiffSetError(DIFF_SYNTAX_ERROR, position, "Invalid identifier in mathrm");
            return LEX_FAILURE;
        }
    } else {
        bool named = Match(start, size, "operatorname");
        if (named && input[*offset] == '{') {
            start = input + ++(*offset);
            while (isalpha((unsigned char)input[*offset])) ++(*offset);
            size = (size_t)(input + *offset - start);
            if (input[*offset] != '}') {
                DiffSetError(DIFF_SYNTAX_ERROR, *offset, "Expected closing brace");
                return LEX_FAILURE;
            }
            ++(*offset);
        }

        for (size_t i = 0; i < sizeof(kCommands) / sizeof(kCommands[0]); i++) {
            if (kCommands[i].operation <= OPERATION_TYPE_POW) continue;
            if (!Match(start, size, kCommands[i].name)) continue;

            token.type      = TOKEN_TYPE_FUNCTION;
            token.operation = kCommands[i].operation;
            break;
        }

        if (!named && token.type == TOKEN_TYPE_UNDEFINED) {
            for (size_t i = 0; i < sizeof(kGreekNames) / sizeof(kGreekNames[0]); i++) {
                if (!Match(start, size, kGreekNames[i])) continue;

                token.type     = TOKEN_TYPE_VARIABLE;
                token.variable = (char*)calloc(size + 1, sizeof(char));
                if (token.variable == NULL) {
                    DiffSetError(DIFF_MEMORY_ERROR, position, "Cannot allocate Greek identifier");
                    return LEX_FAILURE;
                }
                memcpy(token.variable, start, size);
                break;
            }
        }

        if (token.type == TOKEN_TYPE_UNDEFINED) {
            DiffSetError(DIFF_UNKNOWN_FUNCTION, position, "Unknown LaTeX command");
            return LEX_FAILURE;
        }

        if (   token.type      == TOKEN_TYPE_FUNCTION
            && token.operation == OPERATION_TYPE_LOG
            && input[*offset]  == '_') {
            ++(*offset);
            token.type = TOKEN_TYPE_LOG_BASE;
        }
    }

    if (!DYNARR_PUSH(*tokens, token)) {
        if (token.type == TOKEN_TYPE_VARIABLE) free(token.variable);
        DiffSetError(DIFF_MEMORY_ERROR, position, "Cannot append command");
        return LEX_FAILURE;
    }

    return LEX_SUCCESS;
}

// ---------------------------------- Cleanup ----------------------------------

static inline void TokenDtor(Token* token) {
    assert( token != NULL );

    if (token->type == TOKEN_TYPE_VARIABLE) {
        free(token->variable);
    }
}

void DestroyTokens(Token* tokens) {
    DYNARR_DTOR(tokens, TokenDtor);
}
