#ifndef DIFFERENTIATOR_H
#define DIFFERENTIATOR_H

#include <stddef.h>

typedef enum {
    DIFF_OK                 = 0,
    DIFF_INVALID_INPUT      = 1,
    DIFF_INVALID_VARIABLE   = 2,
    DIFF_AMBIGUOUS_VARIABLE = 3,
    DIFF_LEXICAL_ERROR      = 4,
    DIFF_SYNTAX_ERROR       = 5,
    DIFF_UNKNOWN_FUNCTION   = 6,
    DIFF_TOKEN_LIMIT        = 7,
    DIFF_MEMORY_ERROR       = 8,
    DIFF_DOMAIN_ERROR       = 9,
    DIFF_RANGE_ERROR        = 10,
    DIFF_DUMP_ERROR         = 11,
    DIFF_INVALID_FORMAT     = 12,
    DIFF_INVALID_DUMP       = 13
} DiffErrorCode;

#define DIFF_NO_POSITION ((size_t)-1)

typedef struct {
    DiffErrorCode code;
    size_t        position;  // Zero-based byte offset in expression or DIFF_NO_POSITION.
    const char*   message;   // Static string, never freed by the caller.
} DiffError;

typedef enum {
    DIFF_FORMAT_TEXT  = 0,
    DIFF_FORMAT_LATEX = 1
} DiffFormat;

typedef enum {
    DIFF_DUMP_NONE           = -1,
    DIFF_DUMP_ALL            =  0,
    DIFF_DUMP_ORIGINAL       =  1,
    DIFF_DUMP_DIFFERENTIATED =  2,
    DIFF_DUMP_OPTIMIZED      =  3
} DiffDump;

/**
 * @brief Differentiates an expression with respect to the given variable.
 *
 * @param expression Expression string to differentiate.
 * @param variable   Name of the variable to differentiate with respect to.
 *                   If @c NULL or an empty string @c "" is passed, the only
 *                   variable in the expression is selected.
 *
 * @return String containing the differentiation result. 
 *         The returned buffer must be freed by the caller with @c free().
 *         Returns @c NULL on failure.
 * */
char* DiffExpression(const char* expression, const char* variable);

/**
 * @brief Differentiates an expression and formats the result in the given format.
 *
 * @param expression Expression string to differentiate.
 * @param variable   Name of the variable to differentiate with respect to.
 *                   If @c NULL or an empty string @c "" is passed, the only
 *                   variable in the expression is selected.
 * @param format     Output format of the result (see @ref DiffFormat).
 *
 * @return String containing the result in the requested format. 
 *         The returned buffer must be freed by the caller with @c free().
 *         Returns @c NULL on failure.
 *
 * @note LaTeX output is a math fragment without enclosing delimiters.
 * */
char* DiffExpressionWithFormat(const char* expression, const char* variable, DiffFormat format);

/**
 * @brief Differentiates an expression with selection of a specific DOT snapshot.
 *
 * @param expression Expression string to differentiate.
 * @param variable   Name of the variable to differentiate with respect to.
 *                   If @c NULL or an empty string @c "" is passed, the only
 *                   variable in the expression is selected.
 * @param format     Output format of the result (see @ref DiffFormat).
 * @param dump       Selected DOT snapshot to save (see @ref DiffDump).
 *                   Has an effect only in debug builds.
 *
 * @return String containing the result. The returned buffer must be freed by
 *         the caller with @c free().
 *         Returns @c NULL on failure.
 *
 * @note Selection of a specific DOT snapshot works only in debug builds.
 * */
char* DiffExpressionWithDump(const char* expression, const char* variable,
                             DiffFormat format, DiffDump dump);

/**
 * @brief Returns the last differentiation error in the current thread.
 *
 * @return Error code of the last differentiation call performed in the current
 *         thread (see @ref DiffError).
 *
 * @note Error state is stored separately for each thread.
 * */
DiffError DiffGetLastError(void);

#endif /* DIFFERENTIATOR_H */
