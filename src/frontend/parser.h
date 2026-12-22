#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>

#include "ast/diff_tree.h"

DiffTree* ParseFileBuffer(const char* file_buffer, bool single_variable);

#endif /* PARSER_H */
