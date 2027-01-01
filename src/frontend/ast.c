#include "frontend/ast.h"



void ast_primary_del(void* p);
void ast_object_del(void* p);
void ast_array_del(void* p);
void ast_access_del(void* p);
void ast_call_del(void* p);
void ast_unary_prefix_del(void* p);
void ast_unary_postfix_del(void* p);
void ast_binary_del(void* p);
void ast_conjunction_del(void* p);
void ast_disjunction_del(void* p);
void ast_assignment_del(void* p);
void ast_block_del(void* p);
void ast_function_del(void* p);
void ast_var_del(void* p);
void ast_ifs_del(void* p);
void ast_switch_del(void* p);
void ast_while_del(void* p);
void ast_for_del(void* p);
void ast_abator_del(void *p);
void ast_return_del(void* p);
void ast_expr_stmt_del(void* p);

static const cora_deleter_t ast_deleters[] = {
    ast_primary_del,
    ast_object_del,
    ast_array_del,
    ast_access_del,
    ast_call_del,
    ast_unary_prefix_del,
    ast_unary_postfix_del,
    ast_binary_del,
    ast_conjunction_del,
    ast_disjunction_del,
    ast_assignment_del,
    ast_block_del,
    ast_function_del,
    ast_var_del,
    ast_ifs_del,
    ast_switch_del,
    ast_while_del,
    ast_for_del,
    ast_abator_del,
    ast_return_del,
    ast_expr_stmt_del,
};

void ast_primary_del([[maybe_unused]] void* p) {}

void ast_object_del([[maybe_unused]] void* p) {
    ; // todo: implement upon making AST type
}

void ast_array_del([[maybe_unused]] void* p) {
    ; // todo: implement upon making AST type
}

void ast_partial_access_del(void* p) {
    JSPartialAccess* pa_p = p;

    if (!pa_p->is_named && pa_p->d != nullptr) {
        cora_ast_ptr_del(pa_p->d);
        pa_p->d = nullptr;
    }
}

void ast_access_del(void* p) {
    JSAccess* acc_p = p;

    DynArr_del(&acc_p->accesses, ast_partial_access_del);

    if (acc_p->target != nullptr) {
        cora_ast_ptr_del(acc_p->target);
        acc_p->target = nullptr;
    }
}

void ast_call_del(void* p) {
    JSCall* call_p = p;

    DynArr_del(&call_p->args, cora_ast_ptr_del);

    if (call_p->callee) {
        cora_ast_ptr_del(call_p->callee);
        call_p->callee = nullptr;
    }
}

void ast_unary_prefix_del(void* p) {
    JSPrefix* pre_p = p;

    if (pre_p->expr != nullptr) {
        cora_ast_ptr_del(pre_p->expr);
        pre_p->expr = nullptr;
    }
}

void ast_unary_postfix_del(void* p) {
    JSPostfix* post_p = p;

    if (post_p->expr != nullptr) {
        cora_ast_ptr_del(post_p->expr);
        post_p->expr = nullptr;
    }
}

void ast_binary_del(void* p) {
    JSBinary* bin_p = p;

    if (bin_p->lhs != nullptr) {
        cora_ast_ptr_del(bin_p->lhs);
        bin_p->lhs = nullptr;
    }

    if (bin_p->rhs != nullptr) {
        cora_ast_ptr_del(bin_p->rhs);
        bin_p->rhs = nullptr;
    }
}

void ast_conjunction_del(void* p) {
    JSConjunction* conj_p = p;

    if (conj_p->lhs != nullptr) {
        cora_ast_ptr_del(conj_p->lhs);
        conj_p->lhs = nullptr;
    }

    if (conj_p->rhs != nullptr) {
        cora_ast_ptr_del(conj_p->rhs);
        conj_p->rhs = nullptr;
    }
}

void ast_disjunction_del(void* p) {
    JSDisjunction* dis_p = p;

    if (dis_p->lhs != nullptr) {
        cora_ast_ptr_del(dis_p->lhs);
        dis_p->lhs = nullptr;
    }

    if (dis_p->rhs != nullptr) {
        cora_ast_ptr_del(dis_p->rhs);
        dis_p->rhs = nullptr;
    }
}

void ast_assignment_del(void* p) {
    JSAssignment* ass_p = p;

    // delete dest AST
    if (ass_p->lhs != nullptr) {
        cora_ast_ptr_del(ass_p->lhs);
        ass_p->lhs = nullptr;
    }

    // delete src AST
    if (ass_p->rhs != nullptr) {
        cora_ast_ptr_del(ass_p->rhs);
        ass_p->rhs = nullptr;
    }
}

void ast_block_del(void* p) {
    JSBlock* b_p = p;

    DynArr_del(&b_p->stmts, cora_ast_ptr_del);
}

void ast_function_del(void* p) {
    JSFunctionDecl* func_p = p;

    DynArr_del(&func_p->params, nullptr);

    if (func_p->body != nullptr) {
        cora_ast_ptr_del(func_p->body);
        func_p->body = nullptr;
    }
}

void ast_var_binding_del(void* p) {
    JSVarBinding* vb_p = p;

    if (vb_p->initializer != nullptr) {
        cora_ast_ptr_del(vb_p->initializer);
        vb_p->initializer = nullptr;
    }
}

void ast_var_del(void* p) {
    JSVars* vars_p = p;

    DynArr_del(&vars_p->bindings, ast_var_binding_del);
}

void ast_ifs_del(void* p) {
    JSIfs* ifs_p = p;

    if (ifs_p->cond != nullptr) {
        cora_ast_ptr_del(ifs_p->cond);
        ifs_p->cond = nullptr;
    }

    if (ifs_p->t_body != nullptr) {
        cora_ast_ptr_del(ifs_p->t_body);
        ifs_p->t_body = nullptr;
    }

    if (ifs_p->f_body != nullptr) {
        cora_ast_ptr_del(ifs_p->f_body);
        ifs_p->f_body = nullptr;
    }
}

void ast_switch_del([[maybe_unused]] void* p) {
    ; // todo: implement after making AST type 
}

void ast_while_del(void* p) {
    JSWhile* w_p = p;

    if (w_p->cond != nullptr) {
        cora_ast_ptr_del(w_p->cond);
        w_p->cond = nullptr;
    }

    if (w_p->body != nullptr) {
        cora_ast_ptr_del(w_p->body);
        w_p->body = nullptr;
    }
}

void ast_for_del([[maybe_unused]] void* p) {
    ; // todo: implement after making AST type
}

void ast_abator_del([[maybe_unused]] void* p) {}

void ast_return_del(void* p) {
    JSReturn* ret_p = p;

    if (ret_p->result != nullptr) {
        cora_ast_ptr_del(ret_p->result);
        ret_p->result = nullptr;
    }
}

void ast_expr_stmt_del(void* p) {
    JSExprStmt* exp_stmt_p = p;

    if (exp_stmt_p->expr != nullptr) {
        cora_ast_ptr_del(exp_stmt_p->expr);
        exp_stmt_p->expr = nullptr;
    }
}



void cora_ast_ptr_del(void* p) {
    auto ast_p = (JSAstPtr) p;

    ast_deleters[ast_p->tag](p);
}

void cora_jstu_del(JSTU* tu) {
    DynArr_del_ptrs(&tu->roots, cora_ast_ptr_del);
}
