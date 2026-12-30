#pragma once

#include <string.h>
#include "common/dynarr.h"
#include "frontend/token.h"



typedef enum cora_ast_operator_t : uint8_t {
    cora_ast_op_dud,
    cora_ast_op_numify,
    cora_ast_op_neg,
    cora_ast_op_neg_log,
    cora_ast_op_void,
    cora_ast_op_typeof,
    cora_ast_op_new,
    cora_ast_op_delete,
    cora_ast_op_instanceof,
    cora_ast_op_mod,
    cora_ast_op_mul,
    cora_ast_op_div,
    cora_ast_op_add,
    cora_ast_op_sub,
    cora_ast_op_bit_shl,
    cora_ast_op_bit_shr,
    cora_ast_op_lt,
    cora_ast_op_lte,
    cora_ast_op_gt,
    cora_ast_op_gte,
    cora_ast_op_eq,
    cora_ast_op_ne,
    cora_ast_op_bit_and,
    cora_ast_op_bit_xor,
    cora_ast_op_bit_or,
    cora_ast_op_log_and,
    cora_ast_op_log_or,
    cora_ast_op_assign,
    cora_ast_op_comp_mod,
    cora_ast_op_comp_mul,
    cora_ast_op_comp_div,
    cora_ast_op_comp_add,
    cora_ast_op_comp_sub
} JSOperator;

typedef enum cora_ast_node_tag_t : uint8_t {
    cora_ast_primary,
    cora_ast_object,
    cora_ast_array,
    cora_ast_access,
    cora_ast_call,
    cora_ast_unary_prefix,
    cora_ast_unary_postfix,
    cora_ast_binary,
    cora_ast_conjunction,   // `&&`
    cora_ast_disjunction,   // `||`
    cora_ast_assignment,
    cora_ast_block,
    cora_ast_function,
    cora_ast_var,
    cora_ast_ifs,
    cora_ast_switch,
    cora_ast_while,
    cora_ast_for,
    cora_ast_abator,
    cora_ast_return,
    cora_ast_expr_stmt
} JSAstTag;

typedef struct cora_ast_node_t JSAstNode;
typedef JSAstNode* JSAstPtr;

typedef struct cora_ast_primary_t {
    Token t;    // literal token
} JSPrimary;

typedef struct cora_ast_partial_access_t {
    union {
        Token t;        // static key of property name
        JSAstPtr d;     // dynamic key
    };
    bool is_named;
} JSPartialAccess;

typedef struct cora_ast_access_t {
    DynArray accesses;  // JSPartialAccess[]
    JSAstPtr target;    // accessed object
} JSAccess;

typedef struct cora_ast_call_t {
    DynArray args;      // JSAstPtr[] of argument exprs
    JSAstPtr callee;    // attempted callee expr
} JSCall;

// todo: make more variant types for expressions, statements...

typedef struct cora_ast_prefix_t {
    JSAstPtr expr;
    JSOperator op;
} JSPrefix;

typedef struct cora_ast_postfix_t {
    JSAstPtr expr;
    JSOperator op;
} JSPostfix;

typedef struct cora_ast_binary_t {
    JSAstPtr lhs;
    JSAstPtr rhs;
    JSOperator op;  // arithmetic or comparison operator
} JSBinary;

typedef struct cora_ast_conjunction_t {
    JSAstPtr lhs;
    JSAstPtr rhs;
} JSConjunction;

typedef struct cora_ast_disjunction_t {
    JSAstPtr lhs;
    JSAstPtr rhs;
} JSDisjunction;

typedef struct cora_ast_assignment_t {
    JSAstPtr lhs;
    JSAstPtr rhs;
    JSOperator op; // assignment or compound assignment operator
} JSAssignment;

typedef struct cora_ast_block_t {
    DynArray stmts;
} JSBlock;

typedef struct cora_ast_function_t {
    DynArray params;    // Token[] for parameter names
    Token name;         // callable function name
    JSAstPtr body;      // block statement ptr
} JSFunctionDecl;

typedef struct cora_ast_var_binding_t {
    Token name;
    JSAstPtr initializer;
} JSVarBinding;

typedef struct cora_ast_vars_t {
    DynArray bindings;  // JSVarBinding[]
} JSVars;

typedef struct cora_ast_ifs_t {
    JSAstPtr cond;      // checking expression
    JSAstPtr t_body;    // if body stmt
    JSAstPtr f_body;    // else body stmt
} JSIfs;

typedef struct cora_ast_while_t {
    JSAstPtr cond;
    JSAstPtr body;
} JSWhile;

typedef struct cora_ast_abator_t {
    bool is_break;
} JSAbator;

typedef struct cora_ast_return_t {
    JSAstPtr result;
} JSReturn;

typedef struct cora_ast_expr_stmt_t {
    JSAstPtr expr;
} JSExprStmt;

typedef struct cora_ast_node_t {
    union {
        JSPrimary prim;
        JSAccess acc;
        JSCall call;
        JSPrefix pre;
        JSPostfix post;
        JSBinary bin;
        JSConjunction conj;
        JSDisjunction disj;
        JSAssignment ass;
        JSBlock block;
        JSFunctionDecl func;
        JSVars vars;
        JSIfs ifs;
        JSWhile wloop;
        JSAbator aba;
        JSReturn ret;
        JSExprStmt exp;
    } data;
    JSAstTag tag;
} JSAstNode;

void ast_var_binding_del(void* p);

[[nodiscard]]
CORA_INLINE JSAstPtr cora_ast_ptr_new(JSAstNode node) {
    JSAstPtr temp_p = malloc(sizeof(node));

    if (temp_p != nullptr) {
        memcpy(temp_p, &node, sizeof(node));
    }

    return temp_p;
};

void cora_ast_ptr_del(void* p);

// JS syntactical unit
typedef struct cora_ast_tu_t {
    DynArray roots;     // JSAstPtr[] for top-level statements
    Str source;
} JSTU;

void cora_jstu_del(JSTU* tu);
