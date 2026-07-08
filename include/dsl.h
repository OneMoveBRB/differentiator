#ifndef DSL_H
#define DSL_H

#define dL DifferentiateNode(node->left)
#define dR DifferentiateNode(node->right)
#define cL DiffTreeCopySubtree(node->left)
#define cR DiffTreeCopySubtree(node->right)

#define CONSTANT(x) \
    DiffNodeCtor(NULL, NULL, NULL, TOKEN_TYPE_CONSTANT, x)

#define VARIABLE(x) \
    DiffNodeCtor(NULL, NULL, NULL, TOKEN_TYPE_VARIABLE, x)

#define UNARY_OPERATION(right, x) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, x)

#define BINARY_OPERATION(left, right, x) \
    DiffNodeCtor(left, right, NULL, TOKEN_TYPE_OPERATION, x)

#define ADD(left, right) \
    BINARY_OPERATION(left, right, OPERATION_TYPE_ADD)

#define SUB(left, right) \
    BINARY_OPERATION(left, right, OPERATION_TYPE_SUB)

#define MUL(left, right) \
    BINARY_OPERATION(left, right, OPERATION_TYPE_MUL)

#define DIV(left, right) \
    BINARY_OPERATION(left, right, OPERATION_TYPE_DIV)

#define POW(left, right) \
    BINARY_OPERATION(left, right, OPERATION_TYPE_POW)

#define SQRT(right) \
    UNARY_OPERATION(right, OPERATION_TYPE_SQRT)

#define LN(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_LN)

#define SIN(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_SIN)

#define COS(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_COS)

#define TAN(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_TAN)

#define COT(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_COT)

#define SINH(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_SINH)

#define COSH(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_COSH)

#define TANH(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_TANH)

#define COTH(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_COTH)

#define ASIN(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_ASIN)

#define ACOS(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_ACOS)

#define ATAN(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_ATAN)

#define ACOT(right) \
	UNARY_OPERATION(right, OPERATION_TYPE_ACOT)

#endif /* DSL_H */

/*
OPERATION(  0 , "U"   , OPERATION_TYPE_UNDEF )
OPERATION(  1 , "+"   , OPERATION_TYPE_ADD   )
OPERATION(  2 , "-"   , OPERATION_TYPE_SUB   )
OPERATION(  3 , "*"   , OPERATION_TYPE_MUL   )
OPERATION(  4 , "/"   , OPERATION_TYPE_DIV   )
OPERATION(  5 , "^"   , OPERATION_TYPE_POW   )
OPERATION(  6 , "sqrt", OPERATION_TYPE_SQRT  )
OPERATION(  7 , "ln"  , OPERATION_TYPE_LN    )
OPERATION(  8 , "log" , OPERATION_TYPE_LOG   )
OPERATION(  9 , "sin" , OPERATION_TYPE_SIN   )
OPERATION( 10 , "cos" , OPERATION_TYPE_COS   )
OPERATION( 11 , "tan" , OPERATION_TYPE_TAN   )
OPERATION( 12 , "cot" , OPERATION_TYPE_COT   )
OPERATION( 13 , "sinh", OPERATION_TYPE_SINH  )
OPERATION( 14 , "cosh", OPERATION_TYPE_COSH  )
OPERATION( 15 , "tanh", OPERATION_TYPE_TANH  )
OPERATION( 16 , "coth", OPERATION_TYPE_COTH  )
OPERATION( 17 , "asin", OPERATION_TYPE_ASIN  )
OPERATION( 18 , "acos", OPERATION_TYPE_ACOS  )
OPERATION( 19 , "atan", OPERATION_TYPE_ATAN  )
OPERATION( 20 , "acot", OPERATION_TYPE_ACOT  )
*/

/*!SECTION
#define MUL(left, right) \
    DiffNodeCtor(left, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_MUL)

#define DIV(left, right) \
    DiffNodeCtor(left, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_DIV)

#define POW(left, right) \
    DiffNodeCtor(left, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_POW)

#define SQRT(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_SQRT)

#define LN(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_LN)

#define SIN(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_SIN)

#define COS(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_COS)

#define TAN(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_TAN)

#define COT(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_COT)

#define SINH(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_SINH)

#define COSH(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_COSH)

#define TANH(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_TANH)

#define COTH(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_COTH)

#define ASIN(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_ASIN)

#define ACOS(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_ACOS)

#define ATAN(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_ATAN)

#define ACOT(right) \
    DiffNodeCtor(NULL, right, NULL, TOKEN_TYPE_OPERATION, OPERATION_TYPE_ACOT)

*/