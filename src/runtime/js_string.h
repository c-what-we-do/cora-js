#pragma once

#include <string.h>
#include "common/utils.h"
#include "common/strs.h"



typedef struct cora_js_string_t {
    char* data;
    size_t hash;
    uint32_t length;
    uint32_t cap;
} JSString;



[[nodiscard]]
JSString cora_js_string_from_str(const Str* s);

CORA_INLINE void cora_js_string_del(JSString* s) {
    if (s->data) {
        free(s->data);
        s->data = nullptr;
    }
}

[[nodiscard]]
CORA_INLINE bool cora_js_string_is_empty(const JSString* s) {
    return s->length == 0;
}

[[nodiscard]]
CORA_INLINE bool cora_js_string_equals(const JSString* s, const JSString* s2) {
    if (s == s2) return true;

    if (s->length != s2->length) return false;

    if ((s->hash & s2->hash) != 0) return true;

    return !strncmp(s->data, s2->data, s->length);
}

[[nodiscard]]
size_t cora_js_string_hash_fn(const JSString* s);