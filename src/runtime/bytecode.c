#include "runtime/bytecode.h"



static const char* js_opcode_names[] = {
    "nop",
    "push_k",
    "push_l",
    "dup1",
    "dup2",
    "npop",
    "swap",
    "ref_this",
    "mk_this",
    "mk_obj",
    "ref_local",
    "ref_upval",
    "ref_prop",
    "ref_dyn_prop",
    "set_ref",
    "discard",
    "numify",
    "neg_log",
    "neg_num",
    "mod",
    "mul",
    "div",
    "add",
    "sub",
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

static uint8_t js_opcode_arities[] = {
    0,
    1,
    1,
    0,
    0,
    1,
    0,
    0,
    0,
    0,
    1,
    1,
    2,
    1,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    1,
    1,
    1,
    1,
    1,
    1,
    0,
    0,
};

void cora_inst_print(FILE* f, JSInst i) {
    fprintf(f, "%s  ", js_opcode_names[i.op]);

    switch (js_opcode_arities[i.op]) {
        case 0: break;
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
        fprintf(f, "%u: ", ipos);

        cora_inst_print(f, chunk->code[ipos]);
    }
    
    fputs("----- CONSTANTS -----\n", f);

    for (uint16_t kpos = 0; kpos < code_count; kpos++) {
        const auto kv = chunk->konsts[kpos];
        fprintf(f, "%u: ", kpos);

        if (!cora_value_is_nan(kv)) {
            fprintf(f, "%f\n", (double) kv);
        } else {
            switch (cora_value_get_tag(kv)) {
                case cora_vt_undefined: fprintf(f, "undefined\n");
                case cora_vt_null: fprintf(f, "null\n");
                case cora_vt_boolean: fprintf(f, "%s\n", cora_value_get_low_byte(kv) ? "true" : "false");
                case cora_vt_string: fprintf(f, "string-ID-%d\n", cora_value_get_eid(kv));
                case cora_vt_object: fprintf(f, "object-ID-%d\n", cora_value_get_eid(kv));
                default: fprintf(f, "(unknown)\n"); break;
            }
        }
    }

    fputs("----- UPVALUES -----\n", f);

    for (uint16_t upos = 0; upos < code_count; upos++) {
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
    ;
}

void cora_prog_del(void* pg) {
    JSProg* prgm = pg;

    DynArr_del(&prgm->chunks, cora_chunk_del);
}
