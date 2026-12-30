#pragma once

#include "common/strs.h"

typedef enum cora_token_tag_t : uint8_t {
    cora_tk_invalid_symbol,
    cora_tk_invalid_word,
    cora_tk_invalid_op,
    cora_tk_spaces,
    cora_tk_line_comment,
    cora_tk_block_comment,
    cora_tk_kw_var,
    cora_tk_kw_function,
    cora_tk_kw_if,
    cora_tk_kw_else,
    cora_tk_kw_switch,
    cora_tk_kw_case,
    cora_tk_kw_while,
    cora_tk_kw_for,
    cora_tk_kw_return,
    cora_tk_kw_void,
    cora_tk_kw_typeof,
    cora_tk_kw_new,
    cora_tk_kw_delete,
    cora_tk_kw_undefined,
    cora_tk_kw_null,
    cora_tk_kw_true,
    cora_tk_kw_false,
    cora_tk_kw_this,
    cora_tk_kw_instanceof,
    cora_tk_identifier,
    cora_tk_lt_number,
    cora_tk_lt_string,
    cora_tk_lt_esc_string,
    cora_tk_op_bang,
    cora_tk_op_mod,
    cora_tk_op_mul,
    cora_tk_op_div,
    cora_tk_op_add,
    cora_tk_op_sub,
    cora_tk_op_bit_shl,
    cora_tk_op_bit_shr,
    cora_tk_op_lt,
    cora_tk_op_lte,
    cora_tk_op_gt,
    cora_tk_op_gte,
    cora_tk_op_eq,
    cora_tk_op_ne,
    cora_tk_op_bit_and,
    cora_tk_op_bit_xor,
    cora_tk_op_bit_or,
    cora_tk_op_log_and,
    cora_tk_op_log_or,
    cora_tk_op_assign,
    cora_tk_op_comp_mod,
    cora_tk_op_comp_mul,
    cora_tk_op_comp_div,
    cora_tk_op_comp_add,
    cora_tk_op_comp_sub,
    cora_tk_dot,
    cora_tk_comma,
    cora_tk_colon,
    cora_tk_semicolon,
    cora_tk_lparen,
    cora_tk_rparen,
    cora_tk_lbrace,
    cora_tk_rbrace,
    cora_tk_lbrack,
    cora_tk_rbrack,
    cora_tk_eof
} TokenTag;

typedef struct cora_js_lexical_t {
    const char* cstr;
    uint8_t n;
    TokenTag tag;
} JSLexical;

typedef struct cora_token_t {
    uint32_t begin;
    uint16_t n;
    uint8_t has_lf;
    TokenTag tag;
} Token;

[[nodiscard]]
CORA_INLINE Str token_get_lexeme(const Token* tk, const Str* s) {
    return (Str) {
        .s = s->s + tk->begin,
        .n = tk->n
    };
}
