#include "runtime/bytecode.h"



static const char* js_opcode_names[] = {
    "nop",
    "push_undef",
    "push_null",
    "push_bool",
    "push_k",
    "push_l",
    "push_slt",
    "dup1",
    "dup2",
    "npop",
    "swap",
    "ref_this",
    "ref_global_this",
    "mk_this",
    "mk_obj",
    "ref_global",
    "ref_local",
    "ref_upval",
    "init_prop",
    "init_dyn_prop",
    "ref_prop",
    "ref_dyn_prop",
    "deref",
    "set_ref",
    "binop_set_ref",
    "discard",
    "numify",
    "neg_log",
    "neg_num",
    "chk_inst",
    "mod",
    "mul",
    "div",
    "add",
    "sub",
    "bit_shl",
    "bit_shr",
    "eq",
    "ne",
    "lt",
    "lte",
    "gt",
    "gte",
    "jump_if",
    "jump_else",
    "jump",
    "call",
    "call_ctor",
    "call_native",
    "ret",
    "leave",
};

void cora_inst_print(FILE* f, JSInst i, uint8_t arity) {
    fprintf(f, "%s  ", js_opcode_names[i.op]);

    switch (arity) {
        case 0: fprintf(f, "\n"); break;
        case 1: fprintf(f, "%u\n", i.a1); break;
        case 2: fprintf(f, "%u, %u\n", i.a1, i.a2); break;
        case 3: fprintf(f, "%u, %u, %u\n", i.a1, i.a2, i.a3); break;
        default: fprintf(f, "...\n"); break;
    }
}

void cora_chunk_print(FILE* f, const JSChunk* chunk) {
    const auto code_count = chunk->code_n;
    const auto konsts_count = chunk->konsts_n;
    const auto upval_metadata_count = chunk->upvals_n;
    
    fputs("----- INSTRUCTIONS -----\n", f);
    
    for (uint16_t ipos = 0; ipos < code_count; ipos++) {
        const JSInst next_inst = chunk->code[ipos];

        fprintf(f, "%u: ", ipos);

        switch (next_inst.op) {
            case cora_op_nop: cora_inst_print(f, next_inst, 0); break;
            case cora_op_push_undef: cora_inst_print(f, next_inst, 0); break;
            case cora_op_push_null: cora_inst_print(f, next_inst, 0); break;
            case cora_op_push_bool: cora_inst_print(f, next_inst, 1); break;
            case cora_op_push_k: cora_inst_print(f, next_inst, 1); break;
            case cora_op_push_l: cora_inst_print(f, next_inst, 1); break;
            case cora_op_push_slt: cora_inst_print(f, next_inst, 1); break;
            case cora_op_dup1: cora_inst_print(f, next_inst, 0); break;
            case cora_op_dup2: cora_inst_print(f, next_inst, 0); break;
            case cora_op_npop: cora_inst_print(f, next_inst, 1); break;
            case cora_op_swap: cora_inst_print(f, next_inst, 0); break;
            case cora_op_ref_this: cora_inst_print(f, next_inst, 0); break;
            case cora_op_ref_global_this: cora_inst_print(f, next_inst, 0); break;
            case cora_op_mk_this: cora_inst_print(f, next_inst, 0); break;
            case cora_op_mk_obj: cora_inst_print(f, next_inst, 0); break;
            case cora_op_ref_global: cora_inst_print(f, next_inst, 1); break;
            case cora_op_ref_local: cora_inst_print(f, next_inst, 1); break;
            case cora_op_ref_upval: cora_inst_print(f, next_inst, 1); break;
            case cora_op_init_prop: cora_inst_print(f, next_inst, 0); break;
            case cora_op_init_dyn_prop: cora_inst_print(f, next_inst, 0); break;
            case cora_op_ref_prop: cora_inst_print(f, next_inst, 1); break;
            case cora_op_ref_dyn_prop: cora_inst_print(f, next_inst, 1); break;
            case cora_op_deref: cora_inst_print(f, next_inst, 0); break;
            case cora_op_set_ref: cora_inst_print(f, next_inst, 0); break;
            case cora_op_binop_set_ref: cora_inst_print(f, next_inst, 1); break;
            case cora_op_discard: cora_inst_print(f, next_inst, 0); break;
            case cora_op_numify: cora_inst_print(f, next_inst, 0); break;
            case cora_op_neg_log: cora_inst_print(f, next_inst, 0); break;
            case cora_op_neg_num: cora_inst_print(f, next_inst, 0); break;
            case cora_op_chk_inst: cora_inst_print(f, next_inst, 0); break;
            case cora_op_mod: cora_inst_print(f, next_inst, 0); break;
            case cora_op_mul: cora_inst_print(f, next_inst, 0); break;
            case cora_op_div: cora_inst_print(f, next_inst, 0); break;
            case cora_op_add: cora_inst_print(f, next_inst, 0); break;
            case cora_op_sub: cora_inst_print(f, next_inst, 0); break;
            case cora_op_bit_shl: cora_inst_print(f, next_inst, 0); break;
            case cora_op_bit_shr: cora_inst_print(f, next_inst, 0); break;
            case cora_op_eq: cora_inst_print(f, next_inst, 0); break;
            case cora_op_ne: cora_inst_print(f, next_inst, 0); break;
            case cora_op_lt: cora_inst_print(f, next_inst, 0); break;
            case cora_op_lte: cora_inst_print(f, next_inst, 0); break;
            case cora_op_gt: cora_inst_print(f, next_inst, 0); break;
            case cora_op_gte: cora_inst_print(f, next_inst, 0); break;
            case cora_op_bit_and: cora_inst_print(f, next_inst, 0); break;
            case cora_op_bit_xor: cora_inst_print(f, next_inst, 0); break;
            case cora_op_bit_or: cora_inst_print(f, next_inst, 0); break;
            case cora_op_jump_if: cora_inst_print(f, next_inst, 1); break;
            case cora_op_jump_else: cora_inst_print(f, next_inst, 1); break;
            case cora_op_jump: cora_inst_print(f, next_inst, 1); break;
            case cora_op_call: cora_inst_print(f, next_inst, 1); break;
            case cora_op_call_ctor: cora_inst_print(f, next_inst, 1); break;
            case cora_op_call_native: cora_inst_print(f, next_inst, 1); break;
            case cora_op_ret: cora_inst_print(f, next_inst, 0); break;
            case cora_op_leave: cora_inst_print(f, next_inst, 0); break;
            default: break;
        }
    }
    
    fputs("----- CONSTANTS -----\n", f);

    for (uint16_t kpos = 0; kpos < konsts_count; kpos++) {
        const auto kv = chunk->konsts[kpos];
        fprintf(f, "%u: ", kpos);

        switch (kv.tag) {
            case cora_vt_undefined: fprintf(f, "undefined\n"); break;
            case cora_vt_null: fprintf(f, "null\n"); break;
            case cora_vt_boolean: fprintf(f, "%s\n", (kv.b) ? "true" : "false"); break;
            case cora_vt_number: fprintf(f, "%f\n", kv.n); break;
            case cora_vt_string: fprintf(f, "string-ID-%d\n", kv.e); break;
            case cora_vt_object: fprintf(f, "object-ID-%d\n", kv.e); break;
            default: fprintf(f, "(unknown)\n"); break;
        }
    }

    fputs("----- UPVALUES -----\n", f);

    for (uint16_t upos = 0; upos < upval_metadata_count; upos++) {
        // ! IMPORTANT: upvalues are pre-tracked as locations: CHUNK-ID (LOWER BYTE) and LOCAL-BP-OFFSET (UPPER BYTE).
        const uint32_t upvalue_metadata = chunk->upvals_meta[upos];
        const uint16_t upvalue_chunk = upvalue_metadata & 0x0000ffff;
        const uint16_t upvalue_local = (upvalue_metadata & 0xffff0000) >> 16;

        fprintf(f, "%u: Chunk-Local(%u, %u)\n", upos, upvalue_chunk, upvalue_local);
    }
}

void cora_chunk_del(void* chunk) {
    JSChunk* c = chunk;

    if (c->code != nullptr) {
        free(c->code);
        c->code = nullptr;
    }

    if (c->konsts != nullptr) {
        free(c->konsts);
        c->konsts = nullptr;
    }

    if (c->upvals_meta != nullptr) {
        free(c->upvals_meta);
        c->upvals_meta = nullptr;
    }
}

void cora_prog_print(FILE* f, const JSProg* pg) {
    fputs("------- PROGRAM -------\n", f);

    const JSChunk* chunks = pg->chunks.data;
    const uint32_t chunk_count = pg->chunks.n;
    const uint32_t main_chunk_id = pg->entry_id;

    fprintf(f, "------ MAIN CHUNK (%u) ------\n", main_chunk_id);

    cora_chunk_print(f, chunks + main_chunk_id);

    fputs("------ OTHER CHUNKS ------", f);

    for (uint32_t chunk_id = 0; chunk_id < main_chunk_id; chunk_id++) {
        fprintf(f, "------ CHUNK (%u) ------\n", chunk_id);
        cora_chunk_print(f, chunks + chunk_id);
    }

    for (uint32_t chunk_id = main_chunk_id + 1; chunk_id < chunk_count; chunk_id++) {
        fprintf(f, "------ CHUNK (%u) ------\n", chunk_id);
        cora_chunk_print(f, chunks + chunk_id);
    }
}

void cora_prog_del(void* pg) {
    JSProg* prgm = pg;

    DynArr_del(&prgm->chunks, cora_chunk_del);
}
