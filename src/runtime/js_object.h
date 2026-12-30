#pragma once

#include "common/dynarr.h"
#include "runtime/values.h"



typedef struct cora_object_t {
    JSValue* pvals;
    JSValue* ivals;
    int32_t props_n;
    int32_t items_n;
    int32_t shape;      // refers to layout by ID
    int32_t proto_in;   // refers `[[Prototype]]`
    int32_t proto_out;  // refers `.prototype`
    int32_t closure;    // refsrs closure by ID (see `./src/runtime/js_closure.h`)
    bool global;        // is this the global object?
} JSObject;

void cora_js_object_del(void* obj);
