#pragma once

#include <stdint.h>
#include <string.h>
#include <math.h>
#include "common/utils.h"



static const double cora_qnan = NAN;
static const int32_t cora_dud_eid = -1;

typedef enum cora_vtag_t {
    cora_vt_undefined = 0b001,
    cora_vt_null = 0b010,
    cora_vt_boolean = 0b011,
    // cora_value_number,
    cora_vt_string = 0b100,
    cora_vt_object = 0b101,
} JSValTag;

typedef uint64_t JSValue;

[[nodiscard]]
CORA_INLINE bool cora_value_is_nan(JSValue v) {
    return isnan(v);
}

[[nodiscard]]
CORA_INLINE JSValTag cora_value_get_tag(JSValue v) {
    return v & 0b111;
}

[[nodiscard]]
CORA_INLINE JSValue cora_mkval_undefined() {
    uint64_t bits = {0};

    memcpy(&bits, &cora_qnan, sizeof(double));

    return bits | cora_vt_undefined;
}

[[nodiscard]]
CORA_INLINE JSValue cora_mkval_null() {
    uint64_t bits = {0};

    memcpy(&bits, &cora_qnan, sizeof(double));

    return bits | cora_vt_null;
}

[[nodiscard]]
CORA_INLINE JSValue cora_mkval_boolean(bool b) {
    uint64_t bits = {0};

    memcpy(&bits, &cora_qnan, sizeof(double));

    return bits | cora_vt_undefined | (uint64_t) ((uint8_t) b << 3);
}

[[nodiscard]]
CORA_INLINE JSValue cora_mkval_entity(int32_t eid, JSValTag tag) {
    uint64_t bits = {0};

    memcpy(&bits, &cora_qnan, sizeof(double));

    return bits | tag | (((uint64_t)eid) << 3);
}

[[nodiscard]]
CORA_INLINE uint8_t cora_value_get_low_byte(JSValue v) {
    if (cora_value_is_nan(v)) {
        return 0x00;    // ? 0 is a dud value for undefined, null, booleans...
    }

    switch (cora_value_get_tag(v)) {
        case cora_vt_boolean: return (v & 0x00000000000007fc) >> 3;
        default: return 0x00;
    }
}

[[nodiscard]]
CORA_INLINE int32_t cora_value_get_eid(JSValue v) {
    if (cora_value_is_nan(v)) {
        return cora_dud_eid;
    }

    switch (cora_value_get_tag(v)) {
        case cora_vt_string:
        case cora_vt_object: return (int32_t) ((v & 0x00000007fffffffc) >> 3);
        default: return cora_dud_eid;
    }
}
