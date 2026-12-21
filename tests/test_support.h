#ifndef DIFF_TEST_SUPPORT_H
#define DIFF_TEST_SUPPORT_H

#include <cstdlib>
#include <memory>

#include <gtest/gtest.h>

extern "C" {
#include "differentiator/differentiator.h"
#include "frontend/parser.h"
}

struct FreeString {
    void operator()(char* str) const {
        std::free(str);
    }
};

struct DeleteTree {
    void operator()(DiffTree* tree) const {
        DiffTreeDtor(tree);
    }
};

using Result = std::unique_ptr<char, FreeString>;
using Tree   = std::unique_ptr<DiffTree, DeleteTree>;

#endif /* DIFF_TEST_SUPPORT_H */
