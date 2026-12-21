#ifndef DIFFERENTIATION_H
#define DIFFERENTIATION_H

#include "ast/diff_tree.h"

DiffTree* DifferentiateTree(DiffTree* tree, const char* variable);

#endif /* DIFFERENTIATION_H */
