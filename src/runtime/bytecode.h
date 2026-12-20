#pragma once

#include "runtime/values.h"
#include "runtime/resource_pool.h"



typedef struct cora_context_t JSContext;

typedef bool(*JSNativeFn)(JSContext* c, uint16_t argc);

typedef enum cora_op_t : uint8_t {
    cora_op_nop,            // ip++
    cora_op_push_k,         // chunk[konst_id] --> ..., ^k
    cora_op_push_l,         // stack[bp + l_offset] --> ..., ^l
    cora_op_dup1,           // a -> a, a
    cora_op_dup2,           // a, b -> a, a, b
    cora_op_npop,           // a, ...values[N] -> a
    cora_op_swap,           // a, b -> b, a
    cora_op_ref_this,       // ... -> ..., this
    cora_op_mk_this,        // this = new Object()
    cora_op_mk_obj,         // ... -> new Object()
    cora_op_ref_local,      // ... -> &stack[bp + l_offset]
    cora_op_ref_upval,      // ... -> &chunk.upvals[upval_id]
    cora_op_ref_prop,       // obj, <prop-name-ID>, <IC-id>
    cora_op_ref_dyn_prop,   // obj, computed-v, <IC-id> -> &objects[obj][computed-v]
    cora_op_set_ref,        // ...,v -> *(...) = v
    cora_op_discard,        // v -> undefined
    cora_op_numify,         // v -> ToNumber(v)
    cora_op_neg_log,        // v -> !ToBoolean(v)
    cora_op_neg_num,        // v -> -ToNumber(v)
    cora_op_mod,
    cora_op_mul,
    cora_op_div,
    cora_op_add,
    cora_op_sub,
    cora_op_eq,
    cora_op_ne,
    cora_op_lt,
    cora_op_lte,
    cora_op_gt,
    cora_op_gte,
    cora_op_jump_if,
    cora_op_jump_else,
    cora_op_jump,
    cora_op_call,           // this-v, obj, ...args[N] -> result (operand is passed arg count)
    cora_op_call_ctor,      // nil = new-this, ctor, ...args[N] -> result = new-this (operand is passed arg count)
    cora_op_call_native,    // nil, native, ...args[N] -> result (operand is passed arg count)
    cora_op_ret,            // vm.restore_caller_state() --> vm.frames.pop() --> if frames.empty(): vm.update_status(status), vm.quit()
    cora_op_leave,          // (same as ret but leaves result in `stack[0]`)
} JSOp;

typedef struct cora_inst_t {
    uint16_t a1, a2, a3;
    uint8_t at;
    JSOp op;
} JSInst;

void cora_inst_print(FILE* f, JSInst i);

typedef struct cora_chunk_t {
    JSInst* code;
    JSValue* konsts;
    uint32_t* upvals_meta;
    uint16_t code_n;
    uint16_t code_cap;
    uint16_t konsts_n;
    uint16_t konsts_cap;
    uint16_t upvals_n;
    uint16_t upvals_cap;
} JSChunk;

void cora_chunk_print(FILE* f, const JSChunk* chunk);
void cora_chunk_del(void* chunk);

typedef struct cora_program_t {
    JSResPool objects;      // JSObject[]
    JSResPool strings;      // JSString[]
    JSResPool closures;     // JSClosure[], no deleter since closures just view upval windows...
    DynArray chunks;
    uint16_t entry_id;
} JSProg;

void cora_prog_print(FILE* f, const JSProg* pg);
void cora_prog_del(void* pg);
