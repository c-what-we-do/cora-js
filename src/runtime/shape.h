#pragma once

#include "common/dynarr.h"



typedef struct cora_js_string_t JSString;

typedef enum cora_prop_flag_t : uint8_t {
    cora_pf_writable = 0b001,
    cora_pf_configurable = 0b010,
    cora_pf_iterable = 0b100
} JSPropFlag;

typedef struct cora_shape_entry_t {
    int32_t shape_id;
    int32_t offset;
    int32_t reciever;
} JSShapeEntry;

typedef struct cora_shape_t {
    DynArray entries;   // holds JSShapeEntry[]
    JSPropFlag* metadata;
    int32_t metas_n;
    int32_t metas_cap;
    int32_t id;     // shape ID from `JSShapeManager`
} JSShape;

void cora_js_shape_del(void* shape);
