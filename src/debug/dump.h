#ifndef DUMP_H
#define DUMP_H

#ifdef DIFF_DEBUG
#include "ast/diff_tree.h"

int DiffTreeDump(DiffTree* tree, const char* path);

#define DIFF_TREE_DUMP(enabled, tree, path) ((enabled) && DiffTreeDump((tree), (path)))
#else
#define DIFF_TREE_DUMP(enabled, tree, path) ((void)(enabled), 0)
#endif /* DIFF_DEBUG */

#endif /* DUMP_H */
