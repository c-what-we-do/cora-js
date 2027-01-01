#include "backend/bcc.h"



static constexpr uint16_t bcc_max_next_x_cap = (UINT16_MAX >> 1);
static constexpr uint16_t bcc_default_code_cap = 16;
static constexpr uint16_t bcc_default_x_cap_small = 4;

static constexpr JSSymInfo bcc_dud_info = {
    .s = {.s = nullptr, .n = 0},
    .n = -1,
    .cid = 0,
    .kind = cora_bcc_sym_invalid
};

static const JSIC bcc_idle_ic = {
    .shapes = {-1, -1, -1, -1},
    .offsets = {-1, -1, -1, -1},
    .recievers = {-1, -1, -1, -1},
    .leeway = cora_ic_leeway_idle,
    .state = cora_ic_idle,
    .needs_proto_refetch = false
};

static const JSProg bcc_dud_prgm = {
    .objects = {0},
    .strings = {0},
    .closures = {0},
    .chunks = {0},
    .preload_globals = nullptr,
    .entry_id = 0
};

#pragma region "Utility Enums"

typedef enum cora_bcc_sym_res_mode_t {
    cora_jsym_global,
    cora_jsym_local_only,
    cora_jsym_foreign_only,
    cora_jsym_full_only,
} JSSymbolResolving;

typedef enum cora_bcc_flags_t : uint16_t {
    cora_js_bccf_ok = 1,
    cora_js_bccf_lhs = 2,
    cora_js_bccf_access = 4,
    cora_js_bccf_call = 8,
    cora_js_bccf_newed = 16,
    cora_js_bccf_hoist_funcs = 32,
    cora_js_bccf_hoist_vars = 64,
} JSBccFlags;

typedef struct cora_bcc_compile_result_t {
    JSSymInfo s;
    uint16_t meta;  // compiler state / error metadata
} JSCompileResult;

static constexpr JSCompileResult bcc_dud_result = {
    .s = bcc_dud_info,
    .meta = 0
};

[[nodiscard]]
CORA_INLINE bool bcc_check_cr_flags(uint16_t flags, const uint16_t* check_flags, uint8_t n) {
    for (uint8_t fpos = 0; fpos < n; fpos++) {
        if ((flags & check_flags[fpos]) != 0) {
            return true;
        }
    }

    return false;
}

[[nodiscard]]
CORA_INLINE uint16_t bcc_set_cr_flags(uint16_t flags, const uint16_t* new_flags, uint8_t n) {
    for (uint8_t fpos = 0; fpos < n; fpos++) {
        flags |= new_flags[fpos];
    }

    return flags;
}

[[nodiscard]]
CORA_INLINE uint16_t bcc_unset_cr_flags(uint16_t flags, const uint16_t* new_flags, uint8_t n) {
    for (uint8_t fpos = 0; fpos < n; fpos++) {
        flags &= (uint16_t) (~new_flags[fpos]);
    }

    return flags;
}

typedef JSCompileResult(*JSBccEmitter)(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);

static void bcc_report_error(JSBcc* bcc, const char* msg, const Str* culprit_s) {
    fprintf(stderr, "\x1b[1;31mCompileError\x1b[0m ~ \x1b[1;33m%s:%d:\x1b[0m %s\n", bcc->file_path, bcc->line, msg);

    if (culprit_s != nullptr) {
        fprintf(stderr, "\x1b[1;33mculprit symbol:\x1b[0m ");
        Str_print(stderr, culprit_s);
        fprintf(stderr, "\n\n");
    }

    bcc->errors++;
}

#pragma region "Emitters"



JSCompileResult bcc_emit_primary(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_object(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_array(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_access(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_call(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_unary_prefix(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_unary_postfix(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_binary(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_conjunction(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_disjunction(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_assignment(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_block(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_function(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_var(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_ifs(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_switch(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_while(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_for(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_abator(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_return(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);
JSCompileResult bcc_emit_expr_stmt(JSBcc* bcc, const JSAstPtr ast, uint16_t flags);

const JSBccEmitter bcc_emitters[] = {
    bcc_emit_primary,
    bcc_emit_object,
    bcc_emit_array,
    bcc_emit_access,
    bcc_emit_call,
    bcc_emit_unary_prefix,
    bcc_emit_unary_postfix,
    bcc_emit_binary,
    bcc_emit_conjunction,
    bcc_emit_disjunction,
    bcc_emit_assignment,
    bcc_emit_block,
    bcc_emit_function,
    bcc_emit_var,
    bcc_emit_ifs,
    bcc_emit_switch,
    bcc_emit_while,
    bcc_emit_for,
    bcc_emit_abator,
    bcc_emit_return,
    bcc_emit_expr_stmt,
};



#pragma region "Scope Resolution"

[[nodiscard]]
JSScope* bcc_start_scope(JSBcc* bcc, const char* name);
[[nodiscard]]
const JSSymInfo* bcc_lookup_symbol(const JSBcc* bcc, Str name, JSSymTag kind, JSSymbolResolving lookup_policy);
JSSymInfo bcc_record_global(JSBcc* bcc, Str name, JSValue v);
JSSymInfo bcc_record_constant(JSBcc* bcc, Str symbol, JSValue v);
JSSymInfo bcc_record_string(JSBcc* bcc, Str literal_lexeme);
JSSymInfo bcc_record_local(JSBcc* bcc, Str symbol);
[[nodiscard]]
int32_t bcc_record_upvalue_metadata(JSBcc* bcc, Str symbol, JSSymInfo info);
void bcc_finish_scope(JSBcc* bcc);



#pragma region "Bytecode Generation"

[[nodiscard]]
uint16_t bcc_start_chunk(JSBcc* bcc);
uint16_t bcc_emit_inst(JSBcc* bcc, JSOp op, const uint16_t* operands, uint8_t arity);
uint16_t bcc_place_ic(JSBcc* bcc, uint16_t ipos, const JSIC* ic);
void bcc_patch_jump(JSBcc* bcc, uint16_t target_ipos, uint16_t dest_ipos);
void bcc_patch_cond_jump(JSBcc* bcc, uint16_t target_ipos, uint16_t dest_ipos);
void bcc_finish_chunk(JSBcc* bcc, uint16_t old_chunk_id);



#pragma region "Loop Generation"

[[nodiscard]]
JSLoop* bcc_start_loop(JSBcc* bcc);
void bcc_finish_loop(JSBcc* bcc);



#pragma region "Scope Resolution Impls."

[[nodiscard]]
JSScope* bcc_start_scope(JSBcc* bcc, const char* name) {
    return DynArr_push(&bcc->scopes, &(JSScope) {
        .symbols = DynArr_new(4, sizeof(JSSymInfo)),
        .name = Str_from_raw(name),
        .next_local_id = 2,
        .next_upval_id = 0,
    });
}

[[nodiscard]]
static const JSSymInfo* bcc_search_scope_for(const JSScope* scope, Str name, JSSymTag kind) {
    const JSSymInfo* entry_it = scope->symbols.data;
    const JSSymInfo* const entry_end = entry_it + scope->symbols.n;

    for (; entry_it != entry_end; entry_it++) {
        if (Str_eq_Str(&name, &entry_it->s) && entry_it->kind == kind) {
            return entry_it;
        }
    }

    return nullptr;
}

[[nodiscard]]
const JSSymInfo* bcc_lookup_symbol(const JSBcc* bcc, Str name, JSSymTag kind, JSSymbolResolving lookup_policy) {
    const JSScope* scopes = bcc->scopes.data;
    const long scopes_n = bcc->scopes.n;
    long scope_id;

    switch (lookup_policy) {
        case cora_jsym_global: scope_id = 0; break;
        case cora_jsym_local_only: scope_id = (scopes_n > 0) ? scopes_n - 1 : 0; break;
        case cora_jsym_foreign_only: scope_id = (scopes_n > 1) ? scopes_n - 2 : 1; break;
        case cora_jsym_full_only: default: scope_id = (scopes_n > 0) ? scopes_n - 1 : 0; break;
    }

    for (; scope_id >= 0; scope_id--) {
        const auto maybe_result_info = bcc_search_scope_for(scopes + scope_id, name, kind);

        if (maybe_result_info != nullptr) {
            return maybe_result_info;
        }
    }

    return nullptr;
}

JSSymInfo bcc_record_global(JSBcc* bcc, Str name, JSValue v) {
    const auto existing_info = bcc_lookup_symbol(bcc, name, cora_bcc_sym_local, cora_jsym_global);

    if (existing_info != nullptr) {
        return *existing_info;
    }

    const auto next_global_id = bcc->globals->n;

    if (next_global_id >= UINT16_MAX) {
        return bcc_dud_info;
    }

    DynArr_push(bcc->globals, &v);

    JSScope* const global_scope = bcc->scopes.data;
    const JSSymInfo* new_info = DynArr_push(&global_scope->symbols, &(JSSymInfo) {
        .s = name,
        .n = (int32_t) next_global_id,
        .cid = bcc->main_cid,
        .kind = cora_bcc_sym_local
    });

    return *new_info;
}

JSSymInfo bcc_record_constant(JSBcc* bcc, Str symbol, JSValue v) {
    const auto existing_info = bcc_lookup_symbol(bcc, symbol, cora_bcc_sym_constant, cora_jsym_local_only);

    if (existing_info != nullptr) {
        return *existing_info;
    }

    JSScope* const curr_scope = DynArr_last_mut(&bcc->scopes);
    JSChunk* const curr_chunk = DynArr_get_unchecked_mut(&bcc->chunks, bcc->curr_cid);
    const auto next_constant_id = curr_chunk->konsts_n;
    const auto curr_constants_cap = curr_chunk->konsts_cap;
    const size_t next_constants_cap = curr_constants_cap * 2;

    if (next_constants_cap >= UINT16_MAX) {
        bcc->errors++;
        return bcc_dud_info;
    }

    if (next_constant_id > curr_constants_cap) {
        JSValue* next_constant_buf = realloc(curr_chunk->konsts, sizeof(JSValue) * next_constants_cap);
        if (!next_constant_buf) {
            CORA_PANIC("Failed to reallocate JSValue constants for chunk here.");
        }

        curr_chunk->konsts = next_constant_buf;
        curr_chunk->konsts_cap = next_constants_cap;
    }

    curr_chunk->konsts[next_constant_id] = v;
    curr_chunk->konsts_n++;

    return *((JSSymInfo*) DynArr_push(&curr_scope->symbols, &(JSSymInfo) {
        .s = symbol,
        .n = next_constant_id,
        .cid = bcc->curr_cid,
        .kind = cora_bcc_sym_constant
    }));
}

JSSymInfo bcc_record_string(JSBcc* bcc, Str literal_lexeme) {
    const Str quoted_str_symbol = {.s = literal_lexeme.s, .n = literal_lexeme.n + 1};
    const JSSymInfo* existing_info = bcc_lookup_symbol(bcc, quoted_str_symbol, cora_bcc_sym_str_constant, cora_jsym_global);

    if (existing_info != nullptr) {
        return *existing_info;
    }

    JSScope* const global_scope = bcc->scopes.data;
    auto temp_js_str = cora_js_string_from_str(&literal_lexeme);
    const auto global_str_literal_handle = res_pool_store(bcc->strings, &temp_js_str);

    if (!global_str_literal_handle.p) {
        bcc->errors++;
        return bcc_dud_info;
    }

    return *((JSSymInfo*) DynArr_push(&global_scope->symbols, &(JSSymInfo) {
        .s = quoted_str_symbol,
        .n = global_str_literal_handle.id,
        .cid = bcc->main_cid,
        .kind = cora_bcc_sym_str_constant
    }));
}

JSSymInfo bcc_record_local(JSBcc* bcc, Str symbol) {
    const JSSymInfo* existing_info = bcc_lookup_symbol(bcc, symbol, cora_bcc_sym_local, cora_jsym_local_only);

    if (existing_info != nullptr) {
        return *existing_info;
    }

    JSScope* const curr_scope = DynArr_last_mut(&bcc->scopes);
    const int32_t next_local_id = curr_scope->next_local_id;

    if (next_local_id >= UINT16_MAX) {
        bcc->errors++;
        return bcc_dud_info;
    }

    const JSSymInfo* new_info = DynArr_push(&curr_scope->symbols, &(JSSymInfo) {
        .s = symbol,
        .n = next_local_id,
        .cid = bcc->curr_cid,
        .kind = cora_bcc_sym_local
    });

    curr_scope->next_local_id++;

    return *new_info;
}

int32_t bcc_record_upvalue_metadata(JSBcc* bcc, Str symbol, JSSymInfo info) {
    JSScope* const curr_scope = DynArr_last_mut(&bcc->scopes);
    const auto next_upvalue_id = curr_scope->next_upval_id;

    if (info.kind != cora_bcc_sym_local) {
        return -1;
    }

    JSChunk* const curr_chunk = DynArr_get_unchecked_mut(&bcc->chunks, bcc->curr_cid);
    const uint16_t curr_upvalue_cap = curr_chunk->upvals_cap;

    {
        // ! IMPORTANT: Search if an existing upvalue's metadata was already encoded as `localID(u16High) | chunkID(u16Low)`
        // to prevent duplicate upvalues at runtime.
        for (uint16_t upval_id = 0; upval_id < curr_upvalue_cap; upval_id++) {
            const uint32_t curr_metadata = curr_chunk->upvals_meta[upval_id];

            if ((curr_metadata & 0x0000ffff) == info.cid && ((curr_metadata & 0xffff0000) >> 16) == info.n) {
                return upval_id;
            }
        }
    }

    if (curr_upvalue_cap > bcc_max_next_x_cap) {
        return -1;
    }

    const uint16_t next_upvalue_cap = curr_upvalue_cap * 2;

    if (next_upvalue_id >= next_upvalue_cap) {
        uint32_t* new_metadata = realloc(curr_chunk->upvals_meta, sizeof(uint32_t) * next_upvalue_cap);

        if (!new_metadata) {
            CORA_PANIC("Failed to reallocate upvalue metadata buffer for chunk here.");
        }

        curr_chunk->upvals_meta = new_metadata;
        curr_chunk->upvals_cap = next_upvalue_cap;
    }

    curr_chunk->upvals_meta[next_upvalue_id] = info.cid | (uint32_t) (info.n << 16);
    curr_scope->next_upval_id++;
    curr_chunk->upvals_n++;

    DynArr_push(&curr_scope->symbols, &(JSSymInfo) {
        .s = symbol,
        .n = next_upvalue_id,
        .cid = info.cid,
        .kind = info.kind
    });

    return next_upvalue_id;
}

void bcc_finish_scope(JSBcc* bcc) {
    DynArr_pop(&bcc->scopes, cora_bcc_scope_del);
}



#pragma region "Bytecode Generation Impls."

[[nodiscard]]
uint16_t bcc_start_chunk(JSBcc* bcc) {
    CORA_CALLOC(JSInst, bcc_default_code_cap, temp_code, "Failed to allocate new code chunk's code here.");
    CORA_CALLOC(JSValue, bcc_default_x_cap_small, temp_konsts, "Failed to allocate new code chunk's constants here.");
    CORA_CALLOC(uint32_t, bcc_default_x_cap_small, temp_uv_metadata, "Failed to allocate new code chunk's upvalue metadata here.");
    CORA_CALLOC(JSIC, bcc_default_x_cap_small, temp_caches, "Failed to allocate new code chunk's ICs here.");

    const auto next_chunk_id = bcc->chunks.n;

    if (next_chunk_id >= UINT16_MAX) {
        bcc_report_error(bcc, "Exceeded maximum bytecode chunk limit for functions!", nullptr);
        bcc->errors++;
        return 0;
    }

    DynArr_push(&bcc->chunks, &(JSChunk) {
        .code = temp_code,
        .konsts = temp_konsts,
        .upvals_meta = temp_uv_metadata,
        .caches = temp_caches,
        .code_n = 0,
        .code_cap = bcc_default_code_cap,
        .konsts_n = 0,
        .konsts_cap = bcc_default_x_cap_small,
        .upvals_n = 0,
        .upvals_cap = bcc_default_x_cap_small,
        .caches_n = 0,
        .caches_cap = bcc_default_x_cap_small
    });

    return next_chunk_id;
}

[[nodiscard]]
CORA_INLINE uint16_t bcc_tell_ipos(const JSBcc* bcc) {
    return ((const JSChunk*) DynArr_get_unchecked(&bcc->chunks, bcc->curr_cid))->code_n;
}

uint16_t bcc_emit_inst(JSBcc* bcc, JSOp op, const uint16_t* operands, uint8_t arity) {
    JSChunk* const curr_chunk = DynArr_get_unchecked_mut(&bcc->chunks, bcc->curr_cid);
    const uint16_t curr_code_sz = curr_chunk->code_n;
    const uint16_t curr_code_cap = curr_chunk->code_cap;    
    const size_t next_code_cap = curr_code_cap * 2;

    if (curr_code_cap >= UINT16_MAX) {
        bcc_report_error(bcc, "Exceeded maximum bytecode length for function!", nullptr);
        bcc->errors++;
        return 0;
    }

    if (curr_code_sz >= curr_code_cap) {
        JSInst* new_code_buf = realloc(&curr_chunk->code, sizeof(JSInst) * next_code_cap);

        curr_chunk->code = new_code_buf;
        curr_chunk->code_cap = next_code_cap;
    }

    JSInst temp_inst = {0};

    temp_inst.op = op;

    switch (arity) {
        case 1: {
            temp_inst.a1 = operands[0];
        } break;
        case 2: {
            temp_inst.a1 = operands[0];
            temp_inst.a2 = operands[1];
        } break;
        case 3: {
            temp_inst.a1 = operands[0];
            temp_inst.a2 = operands[1];
            temp_inst.a3 = operands[2];
        } break;
        default: break;
    }

    curr_chunk->code[curr_code_sz] = temp_inst;
    curr_chunk->code_n++;

    return curr_code_sz;
}

uint16_t bcc_place_ic(JSBcc* bcc, uint16_t ipos, const JSIC* ic) {
    JSChunk* const curr_chunk = DynArr_get_unchecked_mut(&bcc->chunks, bcc->curr_cid);
    const uint16_t curr_ic_count = curr_chunk->caches_n;
    const uint16_t curr_ic_cap = curr_chunk->caches_cap;
    
    if (curr_ic_cap >= UINT16_MAX) {
        bcc_report_error(bcc, "Exceeded maximum IC limit for function!", nullptr);
        bcc->errors++;
        return 0;
    }

    const uint16_t next_ic_cap = curr_ic_cap * 2;

    if (curr_ic_count >= next_ic_cap) {
        JSIC* new_caches = realloc(&curr_chunk->caches, sizeof(JSIC) * next_ic_cap);

        if (!new_caches) {
            CORA_PANIC("Failed to reallocate IC buffer for the current chunk here.");
        }

        curr_chunk->caches = new_caches;
        curr_chunk->caches_cap = next_ic_cap;
    }

    curr_chunk->caches[curr_ic_count] = *ic;
    curr_chunk->caches_n++;

    JSInst* curr_inst = curr_chunk->code + ipos;

    if (curr_inst->op == cora_op_ref_prop) {
        curr_inst->a1 = curr_ic_count;
    }

    return curr_ic_count;
}

void bcc_patch_jump(JSBcc* bcc, uint16_t target_ipos, uint16_t dest_ipos) {
    JSChunk* const curr_chunk = DynArr_get_unchecked_mut(&bcc->chunks, bcc->curr_cid);
    JSInst* inst = curr_chunk->code + target_ipos;

    if (inst->op == cora_op_jump) {
        inst->a1 = dest_ipos;
    }
}

void bcc_patch_cond_jump(JSBcc* bcc, uint16_t target_ipos, uint16_t dest_ipos) {
    JSChunk* const curr_chunk = DynArr_get_unchecked_mut(&bcc->chunks, bcc->curr_cid);
    JSInst* inst = curr_chunk->code + target_ipos;

    if (inst->op == cora_op_jump_if || inst->op == cora_op_jump_else) {
        inst->a1 = dest_ipos;
    }
}

void bcc_finish_chunk(JSBcc* bcc, uint16_t old_chunk_id) {
    bcc->curr_cid = old_chunk_id;
}



#pragma region "Loop Generation Impls."

[[nodiscard]]
JSLoop* bcc_start_loop(JSBcc* bcc) {
    return DynArr_push(&bcc->loops, &(JSLoop) {
        .ips_break = DynArr_new(4, sizeof(uint16_t)),
        .ips_continue = DynArr_new(4, sizeof(uint16_t))
    });
}

void bcc_finish_loop(JSBcc* bcc) {
    DynArr_pop(&bcc->loops, cora_bcc_loop_del);
}



#pragma region "Emitter Impls."

[[nodiscard]]
CORA_INLINE JSCompileResult bcc_emit_next(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    return bcc_emitters[ast->tag](bcc, ast, flags);
}

static JSCompileResult bcc_emit_name(JSBcc* bcc, Token name_tk, uint16_t flags) {
    const Str tk_lexeme = token_get_lexeme(&name_tk, &bcc->source);
    auto name_info = bcc_lookup_symbol(bcc, tk_lexeme, cora_bcc_sym_local, cora_jsym_full_only);

    if (!name_info) {
        bcc_report_error(bcc, "Unresolved name found here.", &tk_lexeme);

        return (JSCompileResult) {
            .s = bcc_dud_info,
            .meta = bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_ok }, 1)
        };
    }

    if (name_info->cid == bcc->curr_cid) {
        bcc_emit_inst(bcc, cora_op_ref_local, (uint16_t[]) { name_info->n }, 1);
    } else if (name_info->cid == bcc->main_cid) {
        bcc_emit_inst(bcc, cora_op_ref_global, (uint16_t[]) {name_info->n, 0, 0}, 1);
    } else {
        const uint16_t upval_id = bcc_record_upvalue_metadata(bcc, tk_lexeme, *name_info);

        bcc_emit_inst(bcc, cora_op_ref_upval, (uint16_t[]) { upval_id }, 1);
    }

    if (!bcc_check_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1)) {
        bcc_emit_inst(bcc, cora_op_deref, (uint16_t[]) {0, 0, 0}, 0);
    }

    return (JSCompileResult) {
        .s = *name_info,
        .meta = flags
    };
}

JSCompileResult bcc_emit_primary(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    const Token literal_tk = ast->data.prim.t;
    const Str tk_lexeme = token_get_lexeme(&literal_tk, &bcc->source);

    switch (literal_tk.tag) {
        case cora_tk_kw_null: {
            bcc_emit_inst(bcc, cora_op_push_null, (uint16_t[]) {0, 0, 0}, 0);
        } break;
        case cora_tk_kw_true: case cora_tk_kw_false: {
            bcc_emit_inst(bcc, cora_op_push_bool, (uint16_t[]) {1, 0, 0}, 1);
        } break;
        case cora_tk_lt_number: {
            const auto num_k_id = bcc_record_constant(bcc, tk_lexeme, (JSValue) {
                .n = Str_to_f64(&tk_lexeme),
                .tag = cora_vt_number
            });

            bcc_emit_inst(bcc, cora_op_push_k, (uint16_t[]) {num_k_id.n, 0, 0}, 1);
        } break;
        case cora_tk_lt_string: {
            const auto js_str_id = bcc_record_string(bcc, tk_lexeme);
            const auto str_k_id = bcc_record_constant(bcc, tk_lexeme, cora_mkval_entity(js_str_id.n, cora_vt_string));

            bcc_emit_inst(bcc, cora_op_push_k, (uint16_t[]) {str_k_id.n, 0, 0}, 1);
        } break;
        case cora_tk_lt_esc_string: break;
        case cora_tk_identifier: return bcc_emit_name(bcc, literal_tk, flags);
        default: {
            bcc_report_error(bcc, "Invalid literal found during bytecode gen. This may be a bug / unsupported.", &tk_lexeme);

            return bcc_dud_result;
        }
    }

    return (JSCompileResult) {
        .s = bcc_dud_info,
        .meta = flags
    };
}

JSCompileResult bcc_emit_object(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    bcc_report_error(bcc, "Unsupported object literal syntax.", nullptr);
    return bcc_dud_result;
}

JSCompileResult bcc_emit_array(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    bcc_report_error(bcc, "Unsupported array literal syntax.", nullptr);
    return bcc_dud_result;
}

JSCompileResult bcc_emit_access(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    const JSAccess* access_node = &ast->data.acc;
    const JSPartialAccess* accesses = access_node->accesses.data;
    const auto accesses_n = access_node->accesses.n;
    const auto dyn_key_flags = bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs, cora_js_bccf_access }, 2);
    const auto assigned = bcc_check_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1);
    const auto called = bcc_check_cr_flags(flags, (uint16_t[]) { cora_js_bccf_call }, 1);

    if (assigned && called) {
        bcc_report_error(bcc, "Cannot assign to temporary return value around here.", nullptr);

        return bcc_dud_result;
    }

    const JSCompileResult target_result = bcc_emit_next(bcc, access_node->target, dyn_key_flags);

    if (!bcc_check_cr_flags(target_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return bcc_dud_result;
    }

    for (uint32_t access_index = 0; access_index < accesses_n; access_index++) {
        const JSPartialAccess* access = accesses + access_index;

        if (access->is_named) {
            const Str key_s = token_get_lexeme(&access->t, &bcc->source);
            const JSSymInfo key_info = bcc_record_string(bcc, key_s);

            if (called && access_index >= accesses_n - 1) {
                bcc_emit_inst(bcc, cora_op_dup1, (uint16_t[]) {0, 0, 0}, 0);
            }

            bcc_emit_inst(bcc, cora_op_push_slt, (uint16_t[]) {key_info.n, 0, 0}, 1);
            bcc_place_ic(bcc, bcc_emit_inst(bcc, cora_op_ref_prop, (uint16_t[]) {0, 0, 0}, 1), &bcc_idle_ic);

            if (!assigned) {
                bcc_emit_inst(bcc, cora_op_deref, (uint16_t[]) {0, 0, 0}, 0);
            } else if (access_index < accesses_n - 1) {
                bcc_emit_inst(bcc, cora_op_deref, (uint16_t[]) {0, 0, 0}, 0);
            } else {}
        } else {
            if (called && access_index >= accesses_n - 1) {
                bcc_emit_inst(bcc, cora_op_dup1, (uint16_t[]) {0, 0, 0}, 0);
            }

            const auto dyn_key_result = bcc_emit_next(bcc, access->d, dyn_key_flags);

            if (!bcc_check_cr_flags(dyn_key_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
                return bcc_dud_result;
            }

            bcc_place_ic(bcc, bcc_emit_inst(bcc, cora_op_ref_dyn_prop, (uint16_t[]) {0, 0, 0}, 0), &bcc_idle_ic);
        }
    }

    return (JSCompileResult) {
        .s = bcc_dud_info,
        .meta = flags
    };
}

JSCompileResult bcc_emit_call(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    const JSCall* call_node = &ast->data.call;
    const JSAstPtr callee_expr = call_node->callee;
    const DynArray* arg_exprs = &call_node->args;
    const auto temp_v_flags = bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1);

    // 1. push undefined for calls with no LHS access for `this` value...
    if (callee_expr->tag != cora_ast_access) {
        bcc_emit_inst(bcc, cora_op_ref_global_this, (uint16_t[]) { 0, 0, 0 }, 0);
    }

    // 2. emit callee-expr as usual to have callable at runtime...
    const auto callee_result = bcc_emit_next(bcc, callee_expr, temp_v_flags);

    if (!bcc_check_cr_flags(callee_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return callee_result;
    }

    // 3. push and eval all args...
    const uint16_t argc = arg_exprs->n;

    for (uint16_t arg_pos = 0; arg_pos < argc; arg_pos++) {
        const JSAstPtr* arg_expr = DynArr_get(arg_exprs, arg_pos);

        const auto arg_result = bcc_emit_next(bcc, *arg_expr, temp_v_flags);

        if (!bcc_check_cr_flags(arg_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
            return arg_result;
        }
    }

    // 4. call with argument count.
    if (bcc_check_cr_flags(callee_result.meta, (uint16_t[]) { cora_js_bccf_newed }, 1)) {
        bcc_emit_inst(bcc, cora_op_call_ctor, (uint16_t[]) { argc, 0, 0 }, 1);
    } else {   
        bcc_emit_inst(bcc, cora_op_call, (uint16_t[]) { argc, 0, 0 }, 1);
    }

    return bcc_dud_result;
}

JSCompileResult bcc_emit_unary_prefix(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    typedef struct bcc_prefix_op_info_t {
        JSOp op;
        bool supported;
        bool apply_deferred;
    } PrefixOpInfo;

    const JSPrefix* unary_prefix_node = &ast->data.pre;
    const JSAstPtr inner_expr = unary_prefix_node->expr;
    uint16_t temp_flags = bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1);
    const auto inner_op = unary_prefix_node->op;

    if (inner_op == cora_ast_op_new) {
        temp_flags = bcc_set_cr_flags(flags, (uint16_t[]) { cora_js_bccf_newed }, 1);
    }

    const auto inner_result = bcc_emit_next(bcc, inner_expr, temp_flags);

    if (!bcc_unset_cr_flags(temp_flags, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return bcc_dud_result;
    }

    switch (inner_op) {
        case cora_ast_op_numify: {
            bcc_emit_inst(bcc, cora_op_numify, (uint16_t[]) { 0, 0, 0 }, 0);
            
            return inner_result;
        }
        case cora_ast_op_neg: {
            bcc_emit_inst(bcc, cora_op_neg_num, (uint16_t[]) { 0, 0, 0 }, 0);
            
            return inner_result;
        }
        case cora_ast_op_neg_log: {
            bcc_emit_inst(bcc, cora_op_neg_log, (uint16_t[]) { 0, 0, 0 }, 0);

            return inner_result;
        }
        case cora_ast_op_void: {
            bcc_emit_inst(bcc, cora_op_discard, (uint16_t[]) { 0, 0, 0 }, 0);

            return inner_result;
        }
        case cora_ast_op_typeof: {
            bcc_report_error(bcc, "Found unsupported 'typeof' operator here.", nullptr);

            return bcc_dud_result;
        }
        case cora_ast_op_new: {
            return (JSCompileResult) {
                .s = inner_result.s,
                .meta = bcc_unset_cr_flags(temp_flags, (uint16_t[]) { cora_js_bccf_newed}, 1)
            };
        }
        case cora_ast_op_delete: default: {
            bcc_report_error(bcc, "Found unsupported / unknown unary prefix operator here.", nullptr);

            return bcc_dud_result;
        }
    }
}

JSCompileResult bcc_emit_unary_postfix(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    return bcc_dud_result; // todo: implement
}

[[nodiscard]]
static JSOp bcc_deduce_binary_op(JSOperator ast_op) {
    switch (ast_op) {
        case cora_ast_op_instanceof: return cora_op_chk_inst;
        case cora_ast_op_mod: return cora_op_mod;
        case cora_ast_op_mul: return cora_op_mul;
        case cora_ast_op_div: return cora_op_div;
        case cora_ast_op_add: return cora_op_add;
        case cora_ast_op_sub: return cora_op_sub;
        case cora_ast_op_bit_shl: return cora_op_bit_shl;
        case cora_ast_op_bit_shr: return cora_op_bit_shr;
        case cora_ast_op_lt: return cora_op_lt;
        case cora_ast_op_lte: return cora_op_lte;
        case cora_ast_op_gt: return cora_op_gt;
        case cora_ast_op_gte: return cora_op_gte;
        case cora_ast_op_eq: return cora_op_eq;
        case cora_ast_op_ne: return cora_op_ne;
        case cora_ast_op_bit_and: return cora_op_bit_and;
        case cora_ast_op_bit_xor: return cora_op_bit_xor;
        case cora_ast_op_bit_or: return cora_op_bit_or;
        default: return cora_op_nop;
    }
}

JSCompileResult bcc_emit_binary(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    const JSBinary* binary_node = &ast->data.bin;
    const JSAstPtr lhs_expr = binary_node->lhs, rhs_expr = binary_node->rhs;
    const uint16_t temp_flags = bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1);
    const auto bin_op = bcc_deduce_binary_op(binary_node->op);

    if (bin_op == cora_op_nop) {
        return bcc_dud_result;
    }

    const auto lhs_result = bcc_emit_next(bcc, lhs_expr, temp_flags);

    if (!bcc_check_cr_flags(lhs_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return lhs_result;
    }

    const auto rhs_result  = bcc_emit_next(bcc, rhs_expr, temp_flags);

    if (!bcc_check_cr_flags(rhs_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return rhs_result;
    }

    bcc_emit_inst(bcc, bin_op, (uint16_t[]) { 0, 0, 0 }, 0);

    return (JSCompileResult) {
        .s = bcc_dud_info,
        .meta = temp_flags
    };
}

JSCompileResult bcc_emit_conjunction(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    const JSConjunction* conj_node = &ast->data.conj;
    const JSAstPtr lhs_expr = conj_node->lhs, rhs_expr = conj_node->rhs;
    const uint16_t temp_flags = bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1);

    const auto lhs_result = bcc_emit_next(bcc, lhs_expr, temp_flags);

    if (!bcc_check_cr_flags(lhs_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return lhs_result;
    }

    const uint16_t jmp_pos = bcc_emit_inst(bcc, cora_op_jump_else, (uint16_t[]) { 0, 0, 0 }, 0);

    const auto rhs_result = bcc_emit_next(bcc, rhs_expr, temp_flags);

    if (!bcc_check_cr_flags(rhs_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return rhs_result;
    }

    const uint16_t end_jmp_pos = bcc_tell_ipos(bcc);

    bcc_patch_cond_jump(bcc, jmp_pos, end_jmp_pos);

    return (JSCompileResult) {
        .s = bcc_dud_info,
        .meta = temp_flags
    };
}

JSCompileResult bcc_emit_disjunction(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    const JSConjunction* conj_node = &ast->data.conj;
    const JSAstPtr lhs_expr = conj_node->lhs, rhs_expr = conj_node->rhs;
    const uint16_t temp_flags = bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1);

    const auto lhs_result = bcc_emit_next(bcc, lhs_expr, temp_flags);

    if (!bcc_check_cr_flags(lhs_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return lhs_result;
    }

    const uint16_t jmp_pos = bcc_emit_inst(bcc, cora_op_jump_if, (uint16_t[]) { 0, 0, 0 }, 0);

    const auto rhs_result = bcc_emit_next(bcc, rhs_expr, temp_flags);

    if (!bcc_check_cr_flags(rhs_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return rhs_result;
    }

    const uint16_t end_jmp_pos = bcc_tell_ipos(bcc);

    bcc_patch_cond_jump(bcc, jmp_pos, end_jmp_pos);

    return (JSCompileResult) {
        .s = bcc_dud_info,
        .meta = temp_flags
    };
}

JSCompileResult bcc_emit_assignment(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    const JSAssignment* assign_node = &ast->data.ass;
    const JSAstPtr dest_lhs = assign_node->lhs, src_rhs = assign_node->rhs;

    const auto lhs_result = bcc_emit_next(bcc, dest_lhs, bcc_set_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1));

    if (!bcc_check_cr_flags(lhs_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return lhs_result;
    }

    const auto rhs_result = bcc_emit_next(bcc, src_rhs, bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1));

    if (!bcc_check_cr_flags(rhs_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return rhs_result;
    }

    const auto op_code = assign_node->op;

    switch (op_code) {
        case cora_ast_op_assign: {
            bcc_emit_inst(bcc, cora_op_set_ref, (uint16_t[]) { 0, 0, 0 }, 0);

            return (JSCompileResult) {
                .s = bcc_dud_info,
                .meta = flags
            };
        } break;
        case cora_ast_op_comp_mod:
        case cora_ast_op_comp_mul:
        case cora_ast_op_comp_div:
        case cora_ast_op_comp_add:
        case cora_ast_op_comp_sub: {
            bcc_emit_inst(bcc, cora_op_binop_set_ref, (uint16_t[]) { op_code - cora_ast_op_comp_mod, 0, 0 }, 1);

            return (JSCompileResult) {
                .s = bcc_dud_info,
                .meta = flags
            };
        } break;
        default: return bcc_dud_result;
    }
}



JSCompileResult bcc_emit_block(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    const JSBlock* block_node = &ast->data.block;
    const DynArray* block_stmts = &block_node->stmts;

    const uint16_t base_flags = bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_hoist_funcs, cora_js_bccf_hoist_vars }, 2), hoist_var_flags = bcc_set_cr_flags(base_flags, (uint16_t[]) { cora_js_bccf_hoist_vars }, 1), hoist_func_flags = bcc_set_cr_flags(base_flags, (uint16_t[]) { cora_js_bccf_hoist_funcs }, 1);
    const auto stmt_count = block_stmts->n;

    // 1. prepass functions...
    for (uint32_t stmt_pos = 0; stmt_pos < stmt_count; stmt_pos++) {
        const JSAstPtr* next_stmt = DynArr_get_unchecked(block_stmts, stmt_pos);

        if (next_stmt[0]->tag == cora_ast_function) {
            const auto next_stmt_result = bcc_emit_next(bcc, next_stmt[0], hoist_func_flags);

            if (!bcc_check_cr_flags(next_stmt_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
                return next_stmt_result;
            }
        }
    }

    // 2. prepass variables...
    for (uint32_t stmt_pos = 0; stmt_pos < stmt_count; stmt_pos++) {
        const JSAstPtr* next_stmt = DynArr_get_unchecked(block_stmts, stmt_pos);

        if (next_stmt[0]->tag == cora_ast_var) {
            const auto next_stmt_result = bcc_emit_next(bcc, next_stmt[0], hoist_var_flags);

            if (!bcc_check_cr_flags(next_stmt_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
                return next_stmt_result;
            }
        }
    }

    // 3. pass statements...
    for (uint32_t stmt_pos = 0; stmt_pos < stmt_count; stmt_pos++) {
        const JSAstPtr* next_stmt = DynArr_get_unchecked(block_stmts, stmt_pos);

        if (next_stmt[0]->tag != cora_ast_function) {
            const auto next_stmt_result = bcc_emit_next(bcc, next_stmt[0], base_flags);

            if (!bcc_check_cr_flags(next_stmt_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
                return next_stmt_result;
            }
        }
    }

    return (JSCompileResult) {
        .s = bcc_dud_info,
        .meta = flags
    };
}

JSCompileResult bcc_emit_function(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    bcc_report_error(bcc, "Unsupported function syntax.", nullptr);
    return bcc_dud_result; // todo: implement
}

JSCompileResult bcc_emit_var(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    const JSVars* var_node = &ast->data.vars;
    const JSVarBinding* bindings = var_node->bindings.data;
    const uint32_t binding_count = var_node->bindings.n;
    const uint16_t expr_flags = bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1);

    for (uint32_t binding_pos = 0; binding_pos < binding_count; binding_pos++) {
        const JSVarBinding* next_binding = bindings + binding_pos;
        const JSAstPtr binding_expr = next_binding->initializer;
        const auto binding_name = token_get_lexeme(&next_binding->name, &bcc->source);

        if (bcc_check_cr_flags(flags, (uint16_t[]) { cora_js_bccf_hoist_vars }, 1)) {
            bcc_record_local(bcc, binding_name);

            if (DynArr_len(&bcc->scopes) <= 1) {
                bcc_emit_inst(bcc, cora_op_ref_global_this, (uint16_t[]) { 0, 0, 0 }, 0);
                bcc_emit_inst(bcc, cora_op_push_slt, (uint16_t[]) {
                    bcc_record_string(bcc, binding_name).n,
                    0,
                    0
                }, 1);
                bcc_emit_inst(bcc, cora_op_push_undef, (uint16_t[]) { 0, 0, 0 }, 0);
                bcc_emit_inst(bcc, cora_op_init_prop, (uint16_t[]) { 0, 0, 0 }, 0);
            } else {
                bcc_emit_inst(bcc, cora_op_push_undef, (uint16_t[]) { 0, 0, 0 }, 0);
            }
        } else {
            if (DynArr_len(&bcc->scopes) <= 1) {
                bcc_emit_inst(bcc, cora_op_ref_global_this, (uint16_t[]) { 0, 0, 0 }, 0);
                bcc_emit_inst(bcc, cora_op_push_slt, (uint16_t[]) {
                    bcc_record_string(bcc, binding_name).n,
                    0,
                    0
                }, 1);
                bcc_emit_inst(bcc, cora_op_ref_prop, (uint16_t[]) { 0, 0, 0}, 0);
            } else {
                const auto local_var_info = bcc_lookup_symbol(bcc, binding_name, cora_bcc_sym_local, cora_jsym_local_only);

                bcc_emit_inst(bcc, cora_op_ref_local, (uint16_t[]) { local_var_info->n, 0, 0 }, 1);
            }

            const auto local_init_result = bcc_emit_next(bcc, binding_expr, expr_flags);

            if (!bcc_check_cr_flags(local_init_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
                return local_init_result;
            }

            bcc_emit_inst(bcc, cora_op_set_ref, (uint16_t[]) { 0, 0, 0 }, 1);
        }
    }

    return (JSCompileResult) {
        .s = bcc_dud_info,
        .meta = flags
    };
}

JSCompileResult bcc_emit_ifs(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    bcc_report_error(bcc, "Unsupported if syntax.", nullptr);
    return bcc_dud_result; // todo: implement
}

JSCompileResult bcc_emit_switch(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    bcc_report_error(bcc, "Unsupported switch syntax.", nullptr);
    return bcc_dud_result; // todo: implement
}

JSCompileResult bcc_emit_while(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    bcc_report_error(bcc, "Unsupported while syntax.", nullptr);
    return bcc_dud_result; // todo: implement
}

JSCompileResult bcc_emit_for(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    bcc_report_error(bcc, "Unsupported for syntax.", nullptr);
    return bcc_dud_result; // todo: implement
}

JSCompileResult bcc_emit_abator(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    ;
    return bcc_dud_result; // todo: implement
}

JSCompileResult bcc_emit_return(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    const JSReturn* ret_node = &ast->data.ret;
    const JSAstPtr result_expr = ret_node->result;

    const auto result_emit_result = bcc_emit_next(bcc, result_expr, bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1));

    if (!bcc_check_cr_flags(result_emit_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return result_emit_result;
    }

    if (DynArr_len(&bcc->scopes) <= 1) {
        bcc_emit_inst(bcc, cora_op_leave, (uint16_t[]) { 0, 0, 0 }, 0);
    } else {
        bcc_emit_inst(bcc, cora_op_ret, (uint16_t[]) { 0, 0, 0 }, 0);
    }

    return (JSCompileResult) {
        .s = bcc_dud_info,
        .meta = flags
    };
}

JSCompileResult bcc_emit_expr_stmt(JSBcc* bcc, const JSAstPtr ast, uint16_t flags) {
    const JSReturn* expr_stmt_node = &ast->data.ret;
    const JSAstPtr inner_expr = expr_stmt_node->result;

    const auto inner_emit_result = bcc_emit_next(bcc, inner_expr, bcc_unset_cr_flags(flags, (uint16_t[]) { cora_js_bccf_lhs }, 1));

    if (!bcc_check_cr_flags(inner_emit_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
        return inner_emit_result;
    }

    bcc_emit_inst(bcc, cora_op_npop, (uint16_t[]) { 1, 0, 0 }, 1);

    return (JSCompileResult) {
        .s = bcc_dud_info,
        .meta = flags
    };
}



[[nodiscard]]
JSBcc cora_js_bcc_new(JSResPool* js_strings, JSResPool* js_objects, JSResPool* js_closures, DynArray* js_globals, Str source, const char* file_path) {
    auto scopes = DynArr_new(4, sizeof(JSScope));

    DynArr_push(&scopes, &(JSScope) {
        .symbols = DynArr_new(4, sizeof(JSSymInfo)),
        .name = Str_from_raw("[[globalScope]]"),
        .next_local_id = 0,
        .next_upval_id = 0
    });

    return (JSBcc) {
        .scopes = scopes,
        .chunks = DynArr_new(4, sizeof(JSChunk)),
        .loops = DynArr_new(4, sizeof(JSLoop)),
        .source = source,
        .file_path = file_path,
        .strings = js_strings,
        .objects = js_objects,
        .closures = js_closures,
        .globals = js_globals,
        .main_cid = 0,  // 0 is the main chunk placeholder ID, but the main chunk is usually emitted after all native functions' trampoline chunks...
        .curr_cid = 0,
        .errors = 0,
        .line = 1
    };
}

void cora_js_bcc_del(JSBcc* bcc) {
    DynArr_del(&bcc->scopes, cora_bcc_scope_del);
    DynArr_del(&bcc->loops, cora_bcc_loop_del);
}

[[nodiscard]]
JSProg cora_js_bcc_compile(JSBcc* bcc, const JSTU* js_ast) {
    const JSAstPtr* top_stmts = js_ast->roots.data;
    const uint32_t top_stmt_count = js_ast->roots.n;
    const uint16_t initial_bcc_flags = cora_js_bccf_ok, hoist_var_flags = bcc_set_cr_flags(initial_bcc_flags, (uint16_t[]) { cora_js_bccf_hoist_vars }, 1), hoist_func_flags = bcc_set_cr_flags(initial_bcc_flags, (uint16_t[]) { cora_js_bccf_hoist_funcs }, 1);
    const uint16_t entry_chunk_id = bcc->chunks.n;

    bcc->curr_cid = bcc_start_chunk(bcc);
    bcc->main_cid = bcc->curr_cid;

    // 1. prepass functions...
    for (uint32_t stmt_pos = 0; stmt_pos < top_stmt_count; stmt_pos++) {
        const JSAstPtr* next_stmt = top_stmts + stmt_pos;

        if (next_stmt[0]->tag == cora_ast_function) {
            const auto next_stmt_result = bcc_emit_next(bcc, next_stmt[0], hoist_func_flags);

            if (!bcc_check_cr_flags(next_stmt_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
                return bcc_dud_prgm;
            }
        }
    }

    // 2. prepass variables...
    for (uint32_t stmt_pos_1 = 0; stmt_pos_1 < top_stmt_count; stmt_pos_1++) {
        const JSAstPtr* next_stmt_1 = top_stmts + stmt_pos_1;

        if (next_stmt_1[0]->tag == cora_ast_var) {
            const auto next_stmt_1_result = bcc_emit_next(bcc, next_stmt_1[0], hoist_var_flags);

            if (!bcc_check_cr_flags(next_stmt_1_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
                return bcc_dud_prgm;
            }
        }
    }

    // 3. pass statements...
    for (uint32_t stmt_pos_2 = 0; stmt_pos_2 < top_stmt_count; stmt_pos_2++) {
        const JSAstPtr* next_stmt_2 = top_stmts + stmt_pos_2;

        if (next_stmt_2[0]->tag != cora_ast_function) {
            const auto next_stmt_2_result = bcc_emit_next(bcc, next_stmt_2[0], initial_bcc_flags);

            if (!bcc_check_cr_flags(next_stmt_2_result.meta, (uint16_t[]) { cora_js_bccf_ok }, 1)) {
                return bcc_dud_prgm;
            }
        }
    }

    return (JSProg) {
        .objects = bcc->objects,
        .strings = bcc->strings,
        .closures = bcc->closures,
        .chunks = bcc->chunks,
        .preload_globals = bcc->globals,
        .entry_id = bcc->main_cid,
        .ok = bcc->errors <= 0
    };
}
