#pragma once

#include "common/strs.h"
#include "frontend/token.h"



typedef bool(*cora_lex_fn_t)(char c);

[[nodiscard]]
CORA_INLINE bool cora_is_of(char c, const char* group, uint8_t n) {
    for (uint8_t i = 0; i < n; i++) {
        if (group[i] == c) {
            return true;
        }
    }

    return false;
}

[[nodiscard]]
CORA_INLINE bool cora_is_space(char c) {
    return cora_is_of(c, " \r\n\t\v\f", 6);
}

[[nodiscard]]
CORA_INLINE bool cora_is_alpha(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

[[nodiscard]]
CORA_INLINE bool cora_is_digit(char c) {
    return c >= '0' && c <= '9';
}

[[nodiscard]]
CORA_INLINE bool cora_is_hex_digit(char c) {
    return cora_is_digit(c) || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
}

[[nodiscard]]
CORA_INLINE bool cora_is_alphanum(char c) {
    return cora_is_alpha(c) || cora_is_digit(c);
}

[[nodiscard]]
CORA_INLINE bool cora_is_like_op(char c) {
    return cora_is_of(c, "%*/+-~=<>&^|?", 13);
}



typedef struct cora_lexer_t {
    Str source;
    const JSLexical* specials;
    uint32_t pos;
    uint32_t end;
} Lexer;

[[nodiscard]]
Lexer cora_lexer_new(Str source, const JSLexical* js_specials);

[[nodiscard]]
Token cora_lexer_next(Lexer* l);
