#include "runtime/js_string.h"



static constexpr size_t cora_string_hash_prime = 5;

[[nodiscard]]
JSString cora_js_string_from_str(const Str* s) {
    const char* const s_data = s->s;
    const uint32_t s_length = s->n;
    
    CORA_CALLOC(char, s_length, temp_data, "Could not allocate temp_data in cora_js_string_from_str(...)")
    memcpy(temp_data, s_data, s_length);

    JSString temp_s = {
        .data = temp_data,
        .hash = 0,
        .length = s_length,
        .cap = s_length,
    };

    temp_s.hash = cora_js_string_hash_fn(&temp_s);

    return temp_s;
}

[[nodiscard]]
size_t cora_js_string_hash_fn(const JSString* s) {
    const char* s_data = s->data;
    const auto s_len = s->length;
    size_t h = 0;
    size_t base = 1;

    for (uint32_t pos = 0; pos < s_len; pos++) {
        h += (size_t) s_data[pos] * base;
        base *= cora_string_hash_prime;
    }

    return h;
}
