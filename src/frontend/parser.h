#pragma once

#include "frontend/ast.h"
#include "frontend/lexer.h"



typedef struct cora_parser_t {
    Lexer lex;
    Str source;
    Token prev;
    Token curr;
    uint32_t line;
    uint8_t errors;
} Parser;

[[nodiscard]]
Parser cora_parser_new(const JSLexical* js_specials);

[[nodiscard]]
JSTU cora_parse_js_source(Parser* p, const Str* s, const char* filename);
