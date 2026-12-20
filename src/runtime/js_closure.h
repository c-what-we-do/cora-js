#pragma once

#include "runtime/values.h"



typedef struct cora_upvalue_t JSUpvalue;

typedef struct cora_upvalue_t {
    JSValue* ref;
    JSValue v;
    JSUpvalue* next;
} JSUpvalue;

typedef struct cora_closure_t {
    JSUpvalue* upvalues;
    int32_t upvalues_n;
    int32_t chunk_id;
} JSClosure;
