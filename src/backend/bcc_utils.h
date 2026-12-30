#pragma once

#include "common/strs.h"
#include "common/dynarr.h"



typedef enum cora_bcc_symbol_tag_t : uint8_t {
    cora_bcc_sym_invalid,
    cora_bcc_sym_immu16,
    cora_bcc_sym_constant,
    cora_bcc_sym_str_constant,
    cora_bcc_sym_global,
    cora_bcc_sym_local,
    cora_bcc_sym_foreign,
} JSSymTag;

typedef struct cora_bcc_symbol_info_t {
    Str s;              // symbol text
    int32_t n;          // ID in domain
    uint16_t cid;       // scope's chunk ID
    JSSymTag kind;      // domain
} JSSymInfo;

[[nodiscard]]
CORA_INLINE bool cora_symbol_info_validate(const JSSymInfo* info) {
    return info->s.s != nullptr && info->kind != cora_bcc_sym_invalid;
}

typedef struct cora_bcc_scope_t {
    DynArray symbols;           // `JSSymInfo[]`
    Str name;                   // Scope name (`"global"` or `<function-name>`)
    uint16_t next_local_id;
    uint16_t next_const_id;
    uint16_t next_upval_id;
} JSScope;

CORA_INLINE void cora_bcc_scope_del(void* scope) {
    JSScope* sc = scope;

    DynArr_del(&sc->symbols, nullptr);
}

typedef struct cora_bcc_loop_t {
    DynArray ips_break;     // stores `uint16_t[]` of break jump positions in bytecode
    DynArray ips_continue;  // stores `uint16_t[]` of break jump positions in bytecode
} JSLoop;

CORA_INLINE void cora_bcc_loop_del(void* loop) {
    JSLoop* l = loop;

    DynArr_del(&l->ips_break, nullptr);
    DynArr_del(&l->ips_continue, nullptr);
}
