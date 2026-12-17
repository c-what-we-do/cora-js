#include "frontend/lexer.h"



[[nodiscard]]
CORA_INLINE bool lexer_at_eos(const Lexer* l) {
    return l->pos >= l->end;
}

[[nodiscard]]
CORA_INLINE char lexer_peek_off(const Lexer* l, uint8_t off) {
    return l->source.s[l->pos + off];
}

CORA_INLINE void lexer_consume(Lexer* l) {
    l->pos++;
}

[[nodiscard]]
Token lexer_lex_single(Lexer* l, TokenTag tag) {
    const auto tk_begin = l->pos;

    lexer_consume(l);

    return (Token) {
        .begin = tk_begin,
        .n = 1,
        .has_lf = false,
        .tag = tag
    };
}

[[nodiscard]]
Token lexer_lex_while(Lexer* l, cora_lex_fn_t f, TokenTag initial_tag) {
    const auto tk_begin = l->pos;
    uint8_t lf_n = 0;

    while (!lexer_at_eos(l)) {
        const auto c = lexer_peek_off(l, 0);

        if (c == '\n') {
            lf_n++;
        }

        if (f(c)) {
            lexer_consume(l);
        } else {
            break;
        }
    }

    return (Token) {
        .begin = tk_begin,
        .n = l->pos - tk_begin,
        .has_lf = lf_n,
        .tag = initial_tag
    };
}

[[nodiscard]]
Token lexer_lex_until(Lexer* l, cora_lex_fn_t f, TokenTag initial_tag) {
    const auto tk_begin = l->pos;
    uint8_t lf_n = 0;

    while (!lexer_at_eos(l)) {
        const auto c = lexer_peek_off(l, 0);

        if (c == '\n') {
            lf_n++;
        }

        if (!f(c)) {
            break;
        } else {
            lexer_consume(l);
        }
    }

    return (Token) {
        .begin = tk_begin,
        .n = l->pos - tk_begin,
        .has_lf = lf_n,
        .tag = initial_tag
    };
}

[[nodiscard]]
Token lexer_lex_between(Lexer* l, char delim, TokenTag initial_tag) {
    lexer_consume(l); // skip leading delim

    const auto tk_begin = l->pos;
    bool closed = false;

    while (!lexer_at_eos(l)) {
        const auto c = lexer_peek_off(l, 0);

        if (c == delim) {
            closed = true;
            lexer_consume(l);
            break;
        } else if (c == '\n') {
            break;
        } else {
            lexer_consume(l);
        }
    }

    return (Token) {
        .begin = tk_begin,
        .n = l->pos - tk_begin - 1,
        .has_lf = 0,
        .tag = (closed) ? initial_tag : cora_tk_invalid_symbol
    };
}

[[nodiscard]]
Token lexer_lex_spaces(Lexer* l) {
    return lexer_lex_while(l, cora_is_space, cora_tk_spaces);
}

[[nodiscard]]
Token lexer_lex_line_comment(Lexer* l) {
    lexer_consume(l);
    lexer_consume(l); // eat prechecked `//`

    const auto tk_begin = l->pos;

    while (!lexer_at_eos(l)) {
        const auto c = lexer_peek_off(l, 0);

        if (c == '\n') {
            break;
        } else {
            lexer_consume(l);
        }
    }

    return (Token) {
        .begin = tk_begin,
        .n = l->pos - tk_begin,
        .has_lf = false,
        .tag = cora_tk_line_comment
    };
}

[[nodiscard]]
Token lexer_lex_block_comment(Lexer* l) {
    lexer_consume(l);
    lexer_consume(l); // eat prechecked `/*`

    const auto tk_begin = l->pos;
    uint8_t lf_n = 0;
    auto closed = false;

    while (!lexer_at_eos(l)) {
        const auto c = lexer_peek_off(l, 0);

        if (c == '*') {
            lexer_consume(l);

            if (lexer_peek_off(l, 0) == '/') {
                closed = true;
                lexer_consume(l);

                break;
            }
        } else {
            if (c == '\n') {
                lf_n++;
            }

            lexer_consume(l);
        }
    }

    return (Token) {
        .begin = tk_begin,
        .n = l->pos - tk_begin - 2,
        .has_lf = lf_n,
        .tag = (closed) ? cora_tk_block_comment : cora_tk_invalid_symbol
    };
}

[[nodiscard]]
static bool lexer_scan_escaping(Lexer* l) {
    lexer_consume(l); // ? eat prechecked `\`

    const auto c1 = lexer_peek_off(l, 0);

    switch (c1) {
        case 'r': case 'n': case 't': case 'v': {
            lexer_consume(l);
            return true;
        } case 'x': {
            lexer_consume(l);
        } break;
        default: return false;
    }

    const auto h1 = lexer_peek_off(l, 0);

    if (cora_is_hex_digit(h1)) {
        lexer_consume(l);
    } else {   
        return false;
    }

    const auto h2 = lexer_peek_off(l, 0);

    if (cora_is_hex_digit(h2)) {
        lexer_consume(l);
    } else {   
        return false;
    }

    return true;
}

[[nodiscard]]
Token lexer_lex_string(Lexer* l) {
    lexer_consume(l);

    const auto tk_begin = l->pos;
    auto closed = false;
    auto validated = true;
    auto escaped = false;

    while (!lexer_at_eos(l)) {
        const auto c = lexer_peek_off(l, 0);

        if (c == '"') {
            closed = true;
            lexer_consume(l);

            break;
        } else if (c == '\n') {
            break;
        } else if (c == '\\') {
            escaped = true;

            if (!lexer_scan_escaping(l)) {
                validated = false;
            }
        } else {
            lexer_consume(l);
        }
    }

    TokenTag temp_tag;

    if (!closed || !validated) {
        temp_tag = cora_tk_invalid_symbol;
    } else if (escaped) {
        temp_tag = cora_tk_lt_esc_string;
    } else {
        temp_tag = cora_tk_lt_string;
    }

    return (Token) {
        .begin = tk_begin,
        .n = l->pos - tk_begin - 1,
        .has_lf = 0,
        .tag = temp_tag
    };
}

[[nodiscard]]
Token lexer_lex_number(Lexer* l) {
    const auto tk_begin = l->pos;

    while (!lexer_at_eos(l)) {
        const auto c1 = lexer_peek_off(l, 0);

        if (cora_is_digit(c1)) {
            lexer_consume(l);
        } else {
            break;
        }
    }

    const auto c2 = lexer_peek_off(l, 0);

    if (c2 == '.') {
        lexer_consume(l);
    } else {
        return (Token) {
            .begin = tk_begin,
            .n = l->pos - tk_begin,
            .has_lf = 0,
            .tag = cora_tk_lt_number
        };
    }

    while (!lexer_at_eos(l)) {
        const auto c3 = lexer_peek_off(l, 0);

        if (cora_is_digit(c3)) {
            lexer_consume(l);
        } else {
            break;
        }
    }

    return (Token) {
        .begin = tk_begin,
        .n = l->pos - tk_begin,
        .has_lf = 0,
        .tag = cora_tk_lt_number
    };
}

// [[nodiscard]]
// Token lexer_lex_based_int(Lexer *l);

[[nodiscard]]
static TokenTag lexer_deduce_special(const Lexer* l, const Str* temp, TokenTag fallback) {
    const JSLexical* special_it = l->specials;

    for (; special_it->cstr != nullptr; special_it++) {
        if (Str_eq_Str(temp, &(Str) {.s = special_it->cstr, .n = special_it->n})) {
            return special_it->tag;
        }
    }

    return fallback;
}

[[nodiscard]]
Token lexer_lex_operator(Lexer* l) {
    auto temp_tk = lexer_lex_while(l, cora_is_like_op, cora_tk_invalid_op);
    Str op_lexeme = token_get_lexeme(&temp_tk, &l->source);

    auto deduced_tag = lexer_deduce_special(l, &op_lexeme, cora_tk_invalid_op);

    if (deduced_tag != cora_tk_invalid_op) {
        temp_tk.tag = deduced_tag;
    }

    return temp_tk;
}

[[nodiscard]]
Token lexer_lex_word(Lexer* l) {
    auto temp_tk = lexer_lex_while(l, cora_is_alphanum, cora_tk_invalid_word);
    Str op_lexeme = token_get_lexeme(&temp_tk, &l->source);

    auto deduced_tag = lexer_deduce_special(l, &op_lexeme, cora_tk_invalid_word);

    if (deduced_tag != cora_tk_invalid_word) {
        temp_tk.tag = deduced_tag;
    }

    return temp_tk;
}



[[nodiscard]]
Lexer cora_lexer_new(Str source, const JSLexical* js_specials) {
    return (Lexer) {
        .source = source,
        .specials = js_specials,
        .pos = 0,
        .end = source.n
    };
}

[[nodiscard]]
Token cora_lexer_next(Lexer* l) {
    if (lexer_at_eos(l)) {
        return (Token) {
            .begin = l->end,
            .n = 1,
            .has_lf = 0,
            .tag = cora_tk_eof
        };
    }

    const auto c1 = lexer_peek_off(l, 0), c2 = lexer_peek_off(l, 1);

    switch (c1) {
        case '.': return lexer_lex_single(l, cora_tk_dot);
        case ',': return lexer_lex_single(l, cora_tk_comma);
        case ':': return lexer_lex_single(l, cora_tk_colon);
        case ';': return lexer_lex_single(l, cora_tk_semicolon);
        case '(': return lexer_lex_single(l, cora_tk_lparen);
        case ')': return lexer_lex_single(l, cora_tk_rparen);
        case '{': return lexer_lex_single(l, cora_tk_lbrace);
        case '}': return lexer_lex_single(l, cora_tk_rbrace);
        case '[': return lexer_lex_single(l, cora_tk_lbrack);
        case ']': return lexer_lex_single(l, cora_tk_rbrack);
        case '\"': case '\'': return lexer_lex_string(l);
        default: break;
    }

    if (cora_is_space(c1)) {
        return lexer_lex_spaces(l);
    } else if (c1 == '/' && c2 == '/') {
        return lexer_lex_line_comment(l);
    } else if (c1 == '/' && c2 == '*') {
        return lexer_lex_block_comment(l);
    } else if (cora_is_digit(c1)) {
        return lexer_lex_number(l);
    } else if (cora_is_like_op(c1)) {
        return lexer_lex_operator(l);
    } else if (cora_is_alpha(c1)) {
        return lexer_lex_word(l);
    } else {
        return lexer_lex_single(l, cora_tk_invalid_symbol);
    }
}
