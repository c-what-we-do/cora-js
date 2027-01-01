#include <stdio.h>
#include "frontend/parser.h"



static constexpr Token dud_token = {
    .begin = 0,
    .n = 0,
    .has_lf = 0,
    .tag = cora_tk_eof
};



typedef struct cora_js_src_window_t {
    const char* filename;
    uint32_t begin;
    uint32_t end;
} JSSourceWindow;

[[nodiscard]]
CORA_INLINE bool parser_at_eof(const Parser* p) {
    return p->curr.tag == cora_tk_eof;
}

[[nodiscard]]
static bool parser_matches(const Parser* p, const TokenTag tags[], uint8_t n) {
    const auto curr_tag = p->curr.tag;

    for (uint8_t tag_pos = 0; tag_pos < n; tag_pos++) {
        if (tags[tag_pos] == curr_tag) {
            return true;
        }
    }

    return false;
}

[[nodiscard]]
Token parser_advance(Parser* p) {
    Token temp;

    do {
        temp = cora_lexer_next(&p->lex);
        p->line += temp.has_lf;

        if (temp.tag == cora_tk_spaces || temp.tag == cora_tk_line_comment || temp.tag == cora_tk_block_comment) {
            continue;
        }

        break;
    } while (true);

    return temp;
}

CORA_INLINE void parser_consume_any(Parser* p) {
    p->prev = p->curr;
    p->curr = parser_advance(p);
}

[[nodiscard]]
static bool parser_consume(Parser* p, const TokenTag tags[], uint8_t n, JSSourceWindow* w) {
    if (parser_matches(p, tags, n)) {
        parser_consume_any(p);
        w->end = p->curr.begin;
        return true;
    } else {
        return false;
    }
}

CORA_INLINE void parser_report_error(Parser* p, const char* msg, Token culprit, JSSourceWindow window) {
    const Str culprit_lexeme = token_get_lexeme(&culprit, &p->source);
    p->errors++;

    fprintf(stderr, "\x1b[1;31mSyntax Error (%d) ~ %s:%d:\n\n\x1b[0mculprit token: '", p->errors, window.filename, p->line);
    Str_print(stderr, &culprit_lexeme);
    fprintf(stderr, "'\x1b[0m\n\t\x1b[1;33m%s:%u:\x1b[0m %s\n\x1b[0m", window.filename, p->line, msg);
}



[[nodiscard]]
JSAstPtr parser_parse_assignment(Parser* p, JSSourceWindow w);

[[nodiscard]]
JSAstPtr parser_parse_primary(Parser* p, JSSourceWindow w) {
    const Token peek = p->curr;

    switch (peek.tag) {
        case cora_tk_kw_undefined:
        case cora_tk_kw_null:
        case cora_tk_kw_true:
        case cora_tk_kw_false:
        case cora_tk_kw_this:
        case cora_tk_identifier:
        case cora_tk_lt_number:
        case cora_tk_lt_string:
        case cora_tk_lt_esc_string: {
            parser_consume_any(p);

            return cora_ast_ptr_new((JSAstNode) {
                .data.prim = {
                    .t = peek
                },
                .tag = cora_ast_primary
            });
        }
        case cora_tk_lparen: {
            parser_consume_any(p);

            JSAstPtr temp_expr = parser_parse_assignment(p, w);

            if (!parser_consume(p, (TokenTag[]) {cora_tk_rparen}, 1, &w)) {
                parser_report_error(p, "Expected ')' closing parenthesized expression.", p->curr, w);
                cora_ast_ptr_del(temp_expr);

                return nullptr;
            }

            return temp_expr;
        }
        default: break;
    }

    parser_report_error(p, "Expected undefined, null, boolean, number, string, name, or parenthesized expression.", peek, w);

    return nullptr;
}

// [[nodiscard]]
// JSAstPtr parser_parse_object(Parser* p, JSSourceWindow w);

// [[nodiscard]]
// JSAstPtr parser_parse_array(Parser* p, JSSourceWindow w);

[[nodiscard]]
JSAstPtr parser_parse_access(Parser* p, JSSourceWindow w){
    JSSourceWindow access_src = {
        .filename = w.filename,
        .begin = p->curr.begin,
        .end = p->curr.begin + p->curr.n
    };

    JSAstPtr target = parser_parse_primary(p, access_src);

    if (!target) return nullptr;

    auto target_accesses = DynArr_new(4, sizeof(JSPartialAccess));
    uint32_t accesses_n = 0;

    while (!parser_at_eof(p)) {
        if (parser_consume(p, (TokenTag[]) {cora_tk_dot}, 1, &access_src)) {
            if (!parser_consume(p, (TokenTag[]) {cora_tk_identifier}, 1, &access_src)) {
                parser_report_error(p, "Expected name in direct access of property.", p->curr, access_src);
                DynArr_del(&target_accesses, cora_ast_ptr_del);
                cora_ast_ptr_del(target);

                return nullptr;
            }

            DynArr_push(&target_accesses, &(JSPartialAccess) {
                .t = p->prev,
                .is_named = true
            });

            accesses_n++;
        } else if (parser_consume(p, (TokenTag[]) {cora_tk_lbrack}, 1, &access_src)) {
            JSAstPtr dynamic_key = parser_parse_assignment(p, access_src);

            if (!dynamic_key) {
                DynArr_del(&target_accesses, cora_ast_ptr_del);
                cora_ast_ptr_del(target);
                return nullptr;
            }

            DynArr_push(&target_accesses, &(JSPartialAccess) {
                .d = dynamic_key,
                .is_named = false
            });

            if (!parser_consume(p, (TokenTag[]) {cora_tk_rbrack}, 1, &access_src)) {
                parser_report_error(p, "Expected ']' after dynamic property access.", p->curr, access_src);
                DynArr_del(&target_accesses, cora_ast_ptr_del);
                cora_ast_ptr_del(target);

                return nullptr;
            }

            accesses_n++;
        } else {
            break;
        }
    }

    if (accesses_n < 1) return target;

    return cora_ast_ptr_new((JSAstNode) {
        .data.acc = {
            .accesses = target_accesses,
            .target = target
        },
        .tag = cora_ast_access
    });
}

[[nodiscard]]
JSAstPtr parser_parse_call(Parser* p, JSSourceWindow w) {
    JSSourceWindow call_src = {
        .filename = w.filename,
        .begin = p->curr.begin,
        .end = p->curr.begin + p->curr.n
    };
    JSAstPtr callee = parser_parse_access(p, call_src);

    if (!callee) return nullptr;

    if (!parser_consume(p, (TokenTag[]) {cora_tk_lparen}, 1, &call_src)) return callee;

    auto call_args = DynArr_new(4, sizeof(JSAstPtr));
    
    if (!parser_matches(p, (TokenTag[]) {cora_tk_rparen}, 1)) {
        JSAstPtr arg_0 = parser_parse_assignment(p, call_src);

        if (!arg_0) {
            DynArr_del(&call_args, cora_ast_ptr_del);
            cora_ast_ptr_del(callee);
            return nullptr;
        }

        DynArr_push(&call_args, arg_0);
    }

    while (!parser_at_eof(p)) {
        if (!parser_consume(p, (TokenTag[]) {cora_tk_comma}, 1, &call_src)) {
            break;
        }

        JSAstPtr next_arg = parser_parse_assignment(p, call_src);

        if (!next_arg) {
            DynArr_del(&call_args, cora_ast_ptr_del);
            cora_ast_ptr_del(callee);

            return nullptr;
        }

        DynArr_push(&call_args, next_arg);
    }

    if (!parser_consume(p, (TokenTag[]) {cora_tk_rparen}, 1, &call_src)) {
        DynArr_del(&call_args, cora_ast_ptr_del);
        cora_ast_ptr_del(callee);

        return nullptr;
    }

    return cora_ast_ptr_new((JSAstNode) {
        .data.call = {
            .args = call_args,
            .callee = callee
        },
        .tag = cora_ast_call
    });
}

[[nodiscard]]
static JSOperator parser_deduce_prefix_op(Parser* p) {
    const auto curr_tk_tag = p->curr.tag;

    switch (curr_tk_tag) {
        case cora_tk_op_bang: {
            parser_consume_any(p);
            return cora_ast_op_neg_log;
        }
        case cora_tk_kw_void: {
            parser_consume_any(p);
            return cora_ast_op_void;
        }
        case cora_tk_kw_typeof: {
            parser_consume_any(p);
            return cora_ast_op_typeof;
        }
        case cora_tk_kw_new: {
            parser_consume_any(p);
            return cora_ast_op_new;
        }
        case cora_tk_kw_delete: {
            parser_consume_any(p);
            return cora_ast_op_delete;
        }
        case cora_tk_op_add: {
            parser_consume_any(p);
            return cora_ast_op_numify;
        }
        case cora_tk_op_sub: {
            parser_consume_any(p);
            return cora_ast_op_neg;
        }
        default: return cora_ast_op_dud;
    }
}

[[nodiscard]]
JSAstPtr parser_parse_unary_prefix(Parser* p, JSSourceWindow w) {
    JSSourceWindow unary_prefix_src = {
        .filename = w.filename,
        .begin = p->curr.begin,
        .end = p->curr.begin + p->curr.n
    };

    const auto unary_prefix_op_tag = parser_deduce_prefix_op(p);

    JSAstPtr inner_expr = parser_parse_call(p, unary_prefix_src);

    if (!inner_expr) return nullptr;

    if (unary_prefix_op_tag == cora_ast_op_dud) {
        return inner_expr;
    }

    return cora_ast_ptr_new((JSAstNode) {
        .data.pre = {
            .expr = inner_expr,
            .op = unary_prefix_op_tag
        },
        .tag = cora_ast_unary_prefix
    });
}

// [[nodiscard]]
// static JSOperator parser_deduce_postfix_op(Parser* p) {
//     const auto curr_tk_tag = p->curr.tag;

//     switch (curr_tk_tag) {
//         case cora_tk_inc: { parser_consume_any(p); return cora_ast_op_post_inc; }
//         case cora_tk_dec: { parser_consume_any(p); return cora_ast_op_post_dec; }
//         default: return cora_ast_op_dud;
//     }
// }

// [[nodiscard]]
// JSAstPtr parser_parse_unary_postfix(Parser* p, JSSourceWindow w);

[[nodiscard]]
static JSOperator parser_deduce_factor_op(Parser* p) {
    const auto curr_tag = p->curr.tag;

    switch (curr_tag) {
        case cora_tk_op_mod: {
            parser_consume_any(p);
            return cora_ast_op_mod;
        }
        case cora_tk_op_mul: {
            parser_consume_any(p);
            return cora_ast_op_mul;
        }
        case cora_tk_op_div: {
            parser_consume_any(p);
            return cora_ast_op_div;
        }
        default: return cora_ast_op_dud;
    }
}

[[nodiscard]]
JSAstPtr parser_parse_factor(Parser* p, JSSourceWindow w) {
    JSSourceWindow factor_src = {
        .filename = w.filename,
        .begin = p->curr.begin,
        .end = p->curr.begin + p->curr.n,
    };
    JSAstPtr lhs = parser_parse_unary_prefix(p, factor_src);

    if (!lhs) return nullptr;

    while (!parser_at_eof(p)) {
        const auto factor_op = parser_deduce_factor_op(p);

        if (factor_op == cora_ast_op_dud) {
            break;
        }

        JSAstPtr rhs = parser_parse_unary_prefix(p, factor_src);

        if (!lhs) {
            cora_ast_ptr_del(lhs);
            return nullptr;
        }

        lhs = cora_ast_ptr_new((JSAstNode) {
            .data.bin = {
                .lhs = lhs,
                .rhs = rhs,
                .op = factor_op
            },
            .tag = cora_ast_binary
        });
    }

    return lhs;
}

[[nodiscard]]
static JSOperator parser_deduce_term_op(Parser* p) {
    const auto curr_tag = p->curr.tag;

    switch (curr_tag) {
        case cora_tk_op_add: {
            parser_consume_any(p);
            return cora_ast_op_add;
        }
        case cora_tk_op_sub: {
            parser_consume_any(p);
            return cora_ast_op_sub;
        }
        default: return cora_ast_op_dud;
    }
}

[[nodiscard]]
JSAstPtr parser_parse_term(Parser* p, JSSourceWindow w) {
    JSSourceWindow term_src = {
        .filename = w.filename,
        .begin = p->curr.begin,
        .end = p->curr.begin + p->curr.n,
    };
    JSAstPtr lhs = parser_parse_factor(p, term_src);

    if (!lhs) return nullptr;

    while (!parser_at_eof(p)) {
        const auto term_op = parser_deduce_term_op(p);

        if (term_op == cora_ast_op_dud) {
            break;
        }

        JSAstPtr rhs = parser_parse_factor(p, term_src);

        if (!lhs) {
            cora_ast_ptr_del(lhs);
            return nullptr;
        }

        lhs = cora_ast_ptr_new((JSAstNode) {
            .data.bin = {
                .lhs = lhs,
                .rhs = rhs,
                .op = term_op
            },
            .tag = cora_ast_binary
        });
    }

    return lhs;
}

[[nodiscard]]
static JSOperator parser_deduce_compare_op(Parser* p) {
    const auto curr_tag = p->curr.tag;

    switch (curr_tag) {
        case cora_tk_op_lt: {
            parser_consume_any(p);
            return cora_ast_op_lt;
        }
        case cora_tk_op_lte: {
            parser_consume_any(p);
            return cora_ast_op_lte;
        }
        case cora_tk_op_gt: {
            parser_consume_any(p);
            return cora_ast_op_gt;
        }
        case cora_tk_op_gte: {
            parser_consume_any(p);
            return cora_ast_op_gte;
        }
        default: return cora_ast_op_dud;
    }
}

[[nodiscard]]
JSAstPtr parser_parse_compare(Parser* p, JSSourceWindow w) {
    JSSourceWindow compare_src = {
        .filename = w.filename,
        .begin = p->curr.begin,
        .end = p->curr.begin + p->curr.n,
    };
    JSAstPtr lhs = parser_parse_term(p, compare_src);

    if (!lhs) return nullptr;

    while (!parser_at_eof(p)) {
        const auto compare_op = parser_deduce_compare_op(p);

        if (compare_op == cora_ast_op_dud) {
            break;
        }

        JSAstPtr rhs = parser_parse_term(p, compare_src);

        if (!lhs) {
            cora_ast_ptr_del(lhs);
            return nullptr;
        }

        lhs = cora_ast_ptr_new((JSAstNode) {
            .data.bin = {
                .lhs = lhs,
                .rhs = rhs,
                .op = compare_op
            },
            .tag = cora_ast_binary
        });
    }

    return lhs;
}

[[nodiscard]]
static JSOperator parser_deduce_equality_op(Parser* p) {
    const auto curr_tag = p->curr.tag;

    switch (curr_tag) {
        case cora_tk_op_eq: {
            parser_consume_any(p);
            return cora_ast_op_eq;
        }
        case cora_tk_op_ne: {
            parser_consume_any(p);
            return cora_ast_op_ne;
        }
        default: return cora_ast_op_dud;
    }
}

[[nodiscard]]
JSAstPtr parser_parse_equality(Parser* p, JSSourceWindow w) {
    JSSourceWindow equality_src = {
        .filename = w.filename,
        .begin = p->curr.begin,
        .end = p->curr.begin + p->curr.n,
    };
    JSAstPtr lhs = parser_parse_compare(p, equality_src);

    if (!lhs) return nullptr;

    while (!parser_at_eof(p)) {
        const auto equality_op = parser_deduce_equality_op(p);

        if (equality_op == cora_ast_op_dud) {
            break;
        }

        JSAstPtr rhs = parser_parse_compare(p, equality_src);

        if (!lhs) {
            cora_ast_ptr_del(lhs);
            return nullptr;
        }

        lhs = cora_ast_ptr_new((JSAstNode) {
            .data.bin = {
                .lhs = lhs,
                .rhs = rhs,
                .op = equality_op
            },
            .tag = cora_ast_binary
        });
    }

    return lhs;
}

[[nodiscard]]
JSAstPtr parser_parse_conjunction(Parser* p, JSSourceWindow w) {
    JSSourceWindow conj_src = {
        .filename = w.filename,
        .begin = p->curr.begin,
        .end = p->curr.begin + p->curr.n,
    };
    JSAstPtr lhs = parser_parse_equality(p, conj_src);

    if (!lhs) return nullptr;

    while (!parser_at_eof(p)) {
        if (!parser_consume(p, (TokenTag[]) {cora_tk_op_log_and}, 1, &conj_src)) {
            break;
        }

        JSAstPtr rhs = parser_parse_equality(p, conj_src);

        if (!rhs) {
            cora_ast_ptr_del(lhs);
            return nullptr;
        }

        lhs = cora_ast_ptr_new((JSAstNode) {
            .data.conj = {
                .lhs = lhs,
                .rhs = rhs,
            },
            .tag = cora_ast_conjunction
        });
    }

    return lhs;
}

[[nodiscard]]
JSAstPtr parser_parse_disjunction(Parser* p, JSSourceWindow w) {
    JSSourceWindow disj_src = {
        .filename = w.filename,
        .begin = p->curr.begin,
        .end = p->curr.begin + p->curr.n,
    };
    JSAstPtr lhs = parser_parse_conjunction(p, disj_src);

    if (!lhs) return nullptr;

    while (!parser_at_eof(p)) {
        if (!parser_consume(p, (TokenTag[]) {cora_tk_op_log_or}, 1, &disj_src)) {
            break;
        }

        JSAstPtr rhs = parser_parse_conjunction(p, disj_src);

        if (!rhs) {
            cora_ast_ptr_del(lhs);
            return nullptr;
        }

        lhs = cora_ast_ptr_new((JSAstNode) {
            .data.disj = {
                .lhs = lhs,
                .rhs = rhs,
            },
            .tag = cora_ast_disjunction
        });
    }

    return lhs;
}

static JSOperator parser_deduce_assign_op(Parser* p) {
    const auto curr_tag = p->curr.tag;

    switch (curr_tag) {
        case cora_tk_op_assign: {
            parser_consume_any(p);
            return cora_ast_op_assign;
        }
        case cora_tk_op_comp_mod: {
            parser_consume_any(p);
            return cora_ast_op_comp_mod;
        }
        case cora_tk_op_comp_mul: {
            parser_consume_any(p);
            return cora_ast_op_comp_mul;
        }
        case cora_tk_op_comp_div: {
            parser_consume_any(p);
            return cora_ast_op_comp_div;
        }
        case cora_tk_op_comp_add: {
            parser_consume_any(p);
            return cora_ast_op_comp_add;
        }
        case cora_tk_op_comp_sub: {
            parser_consume_any(p);
            return cora_ast_op_comp_sub;
        }
        default: return cora_ast_op_dud;
    }
}

[[nodiscard]]
JSAstPtr parser_parse_assignment(Parser* p, JSSourceWindow w) {
    JSSourceWindow assign_src = {
        .filename = w.filename,
        .begin = p->curr.begin,
        .end = p->curr.begin + p->curr.n
    };
    JSAstPtr dest_lhs = parser_parse_disjunction(p, assign_src);

    if (!dest_lhs) return nullptr;

    const auto assignment_op = parser_deduce_assign_op(p);

    if (assignment_op == cora_ast_op_dud) {
        return dest_lhs;
    }

    JSAstPtr src_rhs = parser_parse_assignment(p, assign_src);

    if (!src_rhs) {
        cora_ast_ptr_del(dest_lhs);
        return nullptr;
    }

    return cora_ast_ptr_new((JSAstNode) {
        .data.ass = {
            .lhs = dest_lhs,
            .rhs = src_rhs,
            .op = assignment_op
        },
        .tag = cora_ast_assignment
    });
}

JSAstPtr parser_parse_var(Parser* p, JSSourceWindow w);
JSAstPtr parser_parse_function(Parser* p, JSSourceWindow w);
JSAstPtr parser_parse_ifs(Parser* p, JSSourceWindow w);
JSAstPtr parser_parse_switch(Parser* p, JSSourceWindow w);
JSAstPtr parser_parse_while(Parser* p, JSSourceWindow w);
JSAstPtr parser_parse_for(Parser* p, JSSourceWindow w);
JSAstPtr parser_parse_return(Parser* p, JSSourceWindow w);
JSAstPtr parser_parse_expr_stmt(Parser* p, JSSourceWindow w);

[[nodiscard]]
static JSAstPtr parser_parse_stmt(Parser* p, JSSourceWindow w) {
    switch (p->curr.tag) {
        case cora_tk_kw_var: return parser_parse_var(p, w);
        case cora_tk_kw_function: return parser_parse_function(p, w);
        case cora_tk_kw_if: return parser_parse_ifs(p, w);
        // case cora_tk_kw_switch: return parser_parse_switch(p, w);
        case cora_tk_kw_while: return parser_parse_while(p, w);
        // case cora_tk_kw_for: return parser_parse_for(p, w);
        case cora_tk_kw_return: return parser_parse_return(p, w);
        default: return parser_parse_expr_stmt(p, w);
    }
}

[[nodiscard]]
JSAstPtr parser_parse_block(Parser* p, JSSourceWindow w) {
    JSSourceWindow block_src = {
        .filename = w.filename,
        .begin = p->curr.begin,
        .end = p->curr.begin + p->curr.n
    };

    if (!parser_consume(p, (TokenTag[]) { cora_tk_lbrace }, 1, &w)) {
        parser_report_error(p, "Expected opening '{' for block statement.", p->curr, w);
        return nullptr;
    }

    auto stmts = DynArr_new(4, sizeof(JSAstPtr));

    while (!parser_at_eof(p)) {
        if (parser_matches(p, (TokenTag[]) {cora_tk_rbrace}, 1)) {
            break;
        }

        JSAstPtr next_stmt = parser_parse_stmt(p, block_src);
    }

    parser_consume_any(p);

    return cora_ast_ptr_new((JSAstNode) {
        .data.block = {
            .stmts = stmts
        },
        .tag = cora_ast_block
    });
}

[[nodiscard]]
JSAstPtr parser_parse_function(Parser* p, JSSourceWindow w) {
    parser_consume_any(p); // consume prechecked 'function'

    JSSourceWindow func_src = {
        .filename = w.filename,
        .begin = p->prev.begin,
        .end = p->curr.begin + p->curr.n
    };

    if (!parser_consume(p, (TokenTag[]) {cora_tk_identifier}, 1, &func_src)) {
        parser_report_error(p, "Expected name for function declaration.", p->curr, func_src);
        return nullptr;
    }

    const Token name_tk = p->prev;
    auto func_params = DynArr_new(4, sizeof(Token));

    if (!parser_consume(p, (TokenTag[]) {cora_tk_lparen}, 1, &func_src)) {
        DynArr_del(&func_params, nullptr);
        return nullptr;
    }

    if (!parser_matches(p, (TokenTag[]) {cora_tk_rparen}, 1)) {
        if (!parser_consume(p, (TokenTag[]) {cora_tk_identifier}, 1, &func_src)) {
            parser_report_error(p, "Expected first parameter name here.", p->curr, func_src);
            DynArr_del(&func_params, nullptr);
            return nullptr;
        }

        DynArr_push(&func_params, &p->prev);
    }

    while (!parser_at_eof(p)) {
        if (!parser_consume(p, (TokenTag[]) {cora_tk_comma}, 1, &func_src)) {
            break;
        }

        if (!parser_consume(p, (TokenTag[]) {cora_tk_identifier}, 1, &func_src)) {
            DynArr_del(&func_params, nullptr);
            return nullptr;
        }

        DynArr_push(&func_params, &p->prev);
    }

    if (!parser_consume(p, (TokenTag[]) {cora_tk_rparen}, 1, &func_src)) {
        DynArr_del(&func_params, nullptr);
        return nullptr;
    }

    JSAstPtr func_body = parser_parse_block(p, func_src);

    if (!func_body) {
        DynArr_del(&func_params, nullptr);
        return nullptr;
    }

    return cora_ast_ptr_new((JSAstNode) {
        .data.func = {
            .params = func_params,
            .name = name_tk,
            .body = func_body
        },
        .tag = cora_ast_function
    });
}

static JSVarBinding parser_parse_var_binding(Parser* p, JSSourceWindow w) {
    if (!parser_consume(p, (TokenTag[]) {cora_tk_identifier}, 1, &w)) {
        parser_report_error(p, "Expected variable name here.", p->curr, w);
        return (JSVarBinding) {
            .name = {0},
            .initializer = nullptr
        };
    }

    const Token bound_name = p->prev;
    JSAstPtr binding_initializer = nullptr;

    if (parser_consume(p, (TokenTag[]) {cora_tk_op_assign}, 1, &w)) {
        binding_initializer = parser_parse_assignment(p, w);

        if (!binding_initializer) {
            return (JSVarBinding) {
                .name = {0},
                .initializer = nullptr
            };
        }
    }

    return (JSVarBinding) {
        .name = bound_name,
        .initializer = binding_initializer
    };
}

[[nodiscard]]
JSAstPtr parser_parse_var(Parser* p, JSSourceWindow w) {
    parser_consume_any(p); // eat prechecked 'var'

    JSSourceWindow vars_src = {
        .filename = w.filename,
        .begin = p->prev.begin,
        .end = p->curr.begin + p->curr.n
    };

    auto bindings = DynArr_new(4, sizeof(JSVarBinding));
    auto first_binding = parser_parse_var_binding(p, vars_src);

    if (first_binding.name.tag == cora_tk_invalid_symbol) {
        if (first_binding.initializer) {
            cora_ast_ptr_del(first_binding.initializer);
        }

        DynArr_del(&bindings, ast_var_binding_del);

        return nullptr;
    }

    DynArr_push(&bindings, &first_binding);

    while (!parser_at_eof(p)) {
        if (!parser_consume(p, (TokenTag[]) {cora_tk_comma}, 1, &w)) {
            break;
        }

        auto next_binding = parser_parse_var_binding(p, vars_src);

        if (first_binding.name.tag == cora_tk_invalid_symbol) {
            if (first_binding.initializer) {
                cora_ast_ptr_del(first_binding.initializer);
            }

            DynArr_del(&bindings, ast_var_binding_del);

            return nullptr;
        }

        DynArr_push(&bindings, &next_binding);
    }

    if (!parser_consume(p, (TokenTag[]) {cora_tk_semicolon}, 1, &vars_src)) {
        parser_report_error(p, "Expected ';' after var declaration.", p->curr, vars_src);
        DynArr_del(&bindings, ast_var_binding_del);
        return nullptr;
    }

    return cora_ast_ptr_new((JSAstNode) {
        .data.vars = {
            .bindings = bindings
        },
        .tag = cora_ast_var
    });
}

[[nodiscard]]
JSAstPtr parser_parse_ifs(Parser* p, JSSourceWindow w) {
    parser_consume_any(p); // eat prechecked 'if'

    JSSourceWindow ifs_src = {
        .filename = w.filename,
        .begin = p->prev.begin,
        .end = p->curr.begin + p->curr.n
    };

    if (!parser_consume(p, (TokenTag[]) {cora_tk_lparen}, 1, &ifs_src)) {
        parser_report_error(p, "Expected '(' opening while condition.", p->curr, ifs_src);
        return nullptr;
    }

    JSAstPtr cond_expr = parser_parse_assignment(p, ifs_src);

    if (!cond_expr) return nullptr;

    if (!parser_consume(p, (TokenTag[]) {cora_tk_rparen}, 1, &ifs_src)) {
        parser_report_error(p, "Expected ')' opening while condition.", p->curr, ifs_src);
        cora_ast_ptr_del(cond_expr);
        return nullptr;
    }

    JSAstPtr t_body_stmt = parser_parse_stmt(p, ifs_src);
    JSAstPtr f_body_stmt = nullptr;

    if (!t_body_stmt) {
        cora_ast_ptr_del(cond_expr);
        return nullptr;
    }

    if (parser_consume(p, (TokenTag[]) {cora_tk_kw_else}, 1, &ifs_src)) {
        f_body_stmt = parser_parse_stmt(p, ifs_src);

        if (!f_body_stmt) {
            cora_ast_ptr_del(t_body_stmt);
            return nullptr;
        }
    }

    return cora_ast_ptr_new((JSAstNode) {
        .data.ifs = {
            .cond = cond_expr,
            .t_body = t_body_stmt,
            .f_body = f_body_stmt
        },
        .tag = cora_ast_ifs
    });
}

// [[nodiscard]]
// JSAstPtr parser_parse_switch(Parser* p, JSSourceWindow w);

[[nodiscard]]
JSAstPtr parser_parse_while(Parser* p, JSSourceWindow w) {
    parser_consume_any(p); // eat prechecked 'while'

    JSSourceWindow wloop_src = {
        .filename = w.filename,
        .begin = p->prev.begin,
        .end = p->curr.begin + p->curr.n
    };

    if (!parser_consume(p, (TokenTag[]) {cora_tk_lparen}, 1, &wloop_src)) {
        parser_report_error(p, "Expected '(' opening while condition.", p->curr, wloop_src);
        return nullptr;
    }

    JSAstPtr cond_expr = parser_parse_assignment(p, wloop_src);

    if (!cond_expr) return nullptr;

    if (!parser_consume(p, (TokenTag[]) {cora_tk_rparen}, 1, &wloop_src)) {
        parser_report_error(p, "Expected ')' opening while condition.", p->curr, wloop_src);
        cora_ast_ptr_del(cond_expr);
        return nullptr;
    }

    JSAstPtr wloop_body = parser_parse_block(p, wloop_src);

    if (!wloop_body) {
        cora_ast_ptr_del(cond_expr);
        return nullptr;
    }

    return cora_ast_ptr_new((JSAstNode) {
        .data.wloop = {
            .cond = cond_expr,
            .body = wloop_body
        },
        .tag = cora_ast_while
    });
}

// [[nodiscard]]
// JSAstPtr parser_parse_for(Parser* p, JSSourceWindow w);

[[nodiscard]]
JSAstPtr parser_parse_return(Parser* p, JSSourceWindow w) {
    parser_consume_any(p); // eat prechecked 'return'

    JSAstPtr result_expr = nullptr;

    if (parser_matches(p, (TokenTag[]) {cora_tk_semicolon}, 1)) {
        parser_consume_any(p);
    } else {
        result_expr = parser_parse_assignment(p, w);

        if (!result_expr) return nullptr;

        if (!parser_consume(p, (TokenTag[]) {cora_tk_semicolon}, 1, &w)) {
            parser_report_error(p, "Expected ';' after return statement here.", p->curr, w);
            cora_ast_ptr_del(result_expr);
            return nullptr;
        }
    }

    return cora_ast_ptr_new((JSAstNode) {
        .data.ret = {
            .result = result_expr
        },
        .tag = cora_ast_return
    });
}

[[nodiscard]]
JSAstPtr parser_parse_expr_stmt(Parser* p, JSSourceWindow w) {
    JSAstPtr temp_expr = parser_parse_assignment(p, w);

    if (!temp_expr) return nullptr;

    if (!parser_consume(p, (TokenTag[]) {cora_tk_semicolon}, 1, &w)) {
        parser_report_error(p, "Expected ';' after naked expression here.", p->curr, w);
        cora_ast_ptr_del(temp_expr);
        return nullptr;
    }

    return cora_ast_ptr_new((JSAstNode) {
        .data.exp = {
            .expr = temp_expr
        },
        .tag = cora_ast_expr_stmt
    });
}

[[nodiscard]]
Parser cora_parser_new(const JSLexical* js_specials) {
    const Str dud_src = {.s = "", .n = 0};

    return (Parser) {
        .lex = cora_lexer_new(dud_src, js_specials),
        .source = dud_src,
        .prev = dud_token,
        .curr = dud_token,
        .line = 1,
        .errors = 0
    };
}

[[nodiscard]]
JSTU cora_parse_js_source(Parser* p, const Str* s, const char* filename) {
    p->source = *s;
    p->lex.source = *s;
    p->lex.pos = 0;
    p->lex.end = s->n;

    // ! IMPORTANT: initialize curr to 1st token properly to avoid premature parse failure!
    parser_consume_any(p);

    JSSourceWindow top_level_src = {
        .filename = filename,
        .begin = p->curr.begin,
        .end = s->n
    };
    auto stmts = DynArr_new(4, sizeof(JSAstPtr));

    while (!parser_at_eof(p)) {
        JSAstPtr next_stmt = parser_parse_stmt(p, top_level_src);

        if (!next_stmt) {
            while (!parser_at_eof(p)) {
                if (parser_matches(p, (TokenTag[]) {cora_tk_semicolon}, 1)) {
                    parser_consume_any(p);
                    break;
                } else {
                    parser_consume_any(p);
                }
            }

            continue;
        }

        DynArr_push(&stmts, &next_stmt);
    }

    if (p->errors > 0) {
        DynArr_del(&stmts, cora_ast_ptr_del);
        return (JSTU) {
            .roots = {
                .data = nullptr,
                .item_sz = 0,
                .n = 0,
                .cap = 0
            },
            .source = *s
        };
    }

    return (JSTU) {
        .roots = stmts,
        .source = *s
    };
}
