#pragma once

#include "runtime/values.h"
#include "runtime/inline_cache.h"
#include "runtime/resource_pool.h"



typedef struct cora_context_t JSContext;

typedef bool(*JSNativeFn)(JSContext* c, uint16_t argc);

typedef enum cora_op_t : uint8_t {
    cora_op_nop,            // ip++
    cora_op_push_undef,     // ... -> ^undefined
    cora_op_push_null,      // ... -> ..., ^null
    cora_op_push_bool,      // ... <boolean> -> ..., ^<b = boolean == 1>
    cora_op_push_k,         // chunk[konst_id] --> ..., ^k
    cora_op_push_l,         // stack[bp + l_offset] --> ..., ^l
    cora_op_push_slt,       // global_strings[<string-id>] --> ..., ^<string>
    cora_op_dup1,           // a -> a, a
    cora_op_dup2,           // a, b -> a, a, b
    cora_op_npop,           // a, ...values[N] -> a
    cora_op_swap,           // a, b -> b, a
    cora_op_ref_this,       // ... -> ..., this
    cora_op_ref_global_this,    // ... -> ..., globalThis: object
    cora_op_mk_this,        // this = new Object()
    cora_op_mk_obj,         // ... -> new Object()
    cora_op_ref_global,     // ..., <global-ID> -> &gv
    cora_op_ref_local,      // ..., <local ID> -> &stack[bp + l_offset]
    cora_op_ref_upval,      // ..., <upval-ID> -> &chunk.upvals[upval_id]
    cora_op_init_prop,      // ..., object, prop-string, v -> object[<prop-string>] = v
    cora_op_init_dyn_prop,  // ..., object, dyn-prop-key-v, v -> object[<dyn-prop-key-v>] = v
    cora_op_ref_prop,       // obj, prop-string, <IC-ID>, <should-create-prop = 0 / 1> --> ^<obj-prop-ref>
    cora_op_ref_dyn_prop,   // obj, computed-v, <IC-id> -> &objects[obj][computed-v]
    cora_op_deref,          // &v -> v
    cora_op_set_ref,        // ..., v -> *(...) = v
    cora_op_binop_set_ref,  // ..., &v, v2 -> *(&v) <op> v2
    cora_op_discard,        // v -> undefined
    cora_op_numify,         // v -> ToNumber(v)
    cora_op_neg_log,        // v -> !ToBoolean(v)
    cora_op_neg_num,        // v -> -ToNumber(v)
    cora_op_chk_inst,       // lhs, rhs -> vm.checkProtoChain(lhs.[[Prototype]], rhs.prototype)
    cora_op_mod,
    cora_op_mul,
    cora_op_div,
    cora_op_add,
    cora_op_sub,
    cora_op_bit_shl,
    cora_op_bit_shr,
    cora_op_eq,
    cora_op_ne,
    cora_op_lt,
    cora_op_lte,
    cora_op_gt,
    cora_op_gte,
    cora_op_bit_and,
    cora_op_bit_xor,
    cora_op_bit_or,
    cora_op_jump_if,        // vm.ip = <abs-bc_offset> IF ToBoolean(vm.stack.top()) ELSE vm.ip++
    cora_op_jump_else,      // vm.ip = <abs-bc_offset> IF !ToBoolean(vm.stack.top()) ELSE vm.ip++
    cora_op_jump,           // vm.ip = <abs-bc_offset>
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

void cora_inst_print(FILE* f, JSInst i, uint8_t arity);

typedef struct cora_chunk_t {
    JSInst* code;
    JSValue* konsts;
    uint32_t* upvals_meta;
    JSIC* caches;
    uint16_t code_n;
    uint16_t code_cap;
    uint16_t konsts_n;
    uint16_t konsts_cap;
    uint16_t upvals_n;
    uint16_t upvals_cap;
    uint16_t caches_n;
    uint16_t caches_cap;
} JSChunk;

void cora_chunk_print(FILE* f, const JSChunk* chunk);
void cora_chunk_del(void* chunk);

typedef struct cora_program_t {
    JSResPool objects;      // JSObject[]
    JSResPool strings;      // JSString[]
    JSResPool closures;     // JSClosure[], no deleter since closures just view upval windows...
    DynArray chunks;            // JSChunk[]
    DynArray* preload_globals;   // JSValue[] for global values to stack-load upon VM creation. `this.foo` at global level would desugar to `get_global id(foo)`.
    uint16_t entry_id;
    bool ok;
} JSProg;

void cora_prog_print(FILE* f, const JSProg* pg);
void cora_prog_del(void* pg);
