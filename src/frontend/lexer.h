#ifndef LEXER_H
#define LEXER_H

#include <stdbool.h>

#include "ast/tokens/token_def.h"

bool   IsVariableName(const char* name);
Token* LexicalAnalysis(const char* file_buffer);
void   DestroyTokens(Token* tokens);

#endif /* LEXER_H */
