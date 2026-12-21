#ifndef DUMP_H
#define DUMP_H

#ifdef DIFF_DEBUG
#include "ast/diff_tree.h"

int DiffTreeDump(DiffTree* tree, const char* path);

#define DIFF_TREE_DUMP(selection, stage, tree, path)             \
    (((selection) == DIFF_DUMP_ALL || (selection) == (stage))    \
        && DiffTreeDump((tree), (path)))
#else
#define DIFF_TREE_DUMP(selection, stage, tree, path) ((void)(selection), 0)
#endif /* DIFF_DEBUG */

#endif /* DUMP_H */
