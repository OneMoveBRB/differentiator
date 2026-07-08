#include "../../include/diff_math/diff.h"

#include <stdio.h>
#include <assert.h>

#include "../../include/dsl.h"

DiffTree* DifferentiateTree(DiffTree* tree) {
    assert( tree != NULL );

    // return NULL;
}

DiffNode* DifferentiateNode(DiffNode* node) {
    assert( node != NULL );

    if (node->data.type == TOKEN_TYPE_VARIABLE) { return CONSTANT(1.0); }
    if (node->data.type == TOKEN_TYPE_CONSTANT) { return CONSTANT(0.0); }

    assert( node->data.type == TOKEN_TYPE_OPERATION );

    switch (node->data.operation) {
    case OPERATION_TYPE_ADD: 
        return ADD(dL, dR);
    
    default:
        break;
    }

    // return NULL;
}