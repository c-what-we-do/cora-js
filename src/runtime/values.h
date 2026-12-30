#pragma once

#include <stdint.h>
#include <string.h>
#include <math.h>
#include "common/utils.h"



const double cora_qnan = __builtin_nan("0x7ffc000000000000");
static const int32_t cora_dud_eid = -1;

typedef enum cora_vtag_t : uint8_t {
    cora_vt_undefined,
    cora_vt_null,
    cora_vt_boolean,
    cora_vt_number,
    cora_vt_string,
    cora_vt_object,
    cora_vt_v_ref,
} JSValTag;

typedef struct cora_jsval_t JSValue;

typedef struct cora_jsval_t {
    union {
        uint8_t b;
        int32_t e;
        double n;
        JSValue* ref;
    };
    JSValTag tag;
} JSValue;

[[nodiscard]]
CORA_INLINE JSValue cora_mkval_undefined() {
    return (JSValue) {
        .b = 0,
        .tag = cora_vt_undefined
    };
}

[[nodiscard]]
CORA_INLINE JSValue cora_mkval_null() {
    return (JSValue) {
        .b = 0,
        .tag = cora_vt_null
    };
}

[[nodiscard]]
CORA_INLINE JSValue cora_mkval_boolean(bool b) {
    return (JSValue) {
        .b = (uint8_t) b,
        .tag = cora_vt_boolean
    };
}

[[nodiscard]]
CORA_INLINE JSValue cora_mkval_entity(int32_t eid, JSValTag tag) {
    return (JSValue) {
        .e = eid,
        .tag = tag
    };
}

[[nodiscard]]
CORA_INLINE JSValue cora_mkval_ref(JSValue* ref_ptr) {
    return (JSValue) {
        .ref = ref_ptr,
        .tag = cora_vt_v_ref
    };
}
