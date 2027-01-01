#pragma once

#include "frontend/ast.h"
#include "backend/bcc_utils.h"
#include "runtime/js_string.h"
#include "runtime/js_object.h"
#include "runtime/js_closure.h"
#include "runtime/bytecode.h"


typedef struct cora_bcc_state_t {
    DynArray scopes;        // `JSSymScope[]`
    DynArray chunks;        // `JSChunk[]`
    DynArray loops;         // tracks active loop contexts for compilation
    Str source;
    const char* file_path;
    JSResPool* strings;     // stores `JSString[]`
    JSResPool* objects;
    JSResPool* closures;
    DynArray* globals;
    uint16_t main_cid;
    uint16_t curr_cid;
    uint16_t errors;
    uint16_t line;
} JSBcc;

[[nodiscard]]
JSBcc cora_js_bcc_new(JSResPool* js_strings, JSResPool* js_objects, JSResPool* js_closures, DynArray* js_globals, Str source, const char* file_path);

void cora_js_bcc_del(JSBcc* bcc);

[[nodiscard]]
JSProg cora_js_bcc_compile(JSBcc* bcc, const JSTU* js_ast);
