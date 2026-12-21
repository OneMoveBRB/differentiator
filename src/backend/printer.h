#ifndef PRINTER_H
#define PRINTER_H

#include "ast/diff_tree.h"
#include "differentiator/differentiator.h"

char* PrintExpression(const DiffNode* root);

char* PrintExpressionWithFormat(const DiffNode* root, DiffFormat format);

#endif /* PRINTER_H */
