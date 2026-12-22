#ifndef ALGEBRA_H
#define ALGEBRA_H

#include "ast/diff_tree.h"

// Returns an independent replacement or NULL if the rule does not apply.
DiffNode* SimplifyAlgebra(DiffNode* node);

#endif /* ALGEBRA_H */
