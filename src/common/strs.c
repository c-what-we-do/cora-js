#include <string.h>
#include "common/strs.h"



[[nodiscard]]
String String_new(uint32_t cap) {
    CORA_CALLOC(char, cap, temp_data, "Could not allocate buffer for String here.")
    memset(temp_data, '\0', cap);

    return (String) {
        .s = temp_data,
        .n = 0,
        .cap = cap
    };
}

[[nodiscard]]
String String_from_raw(const char* cstr, uint32_t n) {
    const auto real_cap = n + 1;
    CORA_CALLOC(char, real_cap, temp_data, "Could not allocate buffer for String from cstr here.")
    memcpy(temp_data, cstr, n * sizeof(char));
    temp_data[real_cap - 1] = '\0';

    return (String) {
        .s = temp_data,
        .n = n,
        .cap = n
    };
}

[[nodiscard]]
String String_from_Str(const Str* s) {
    return String_from_raw(s->s, s->n);
}

void String_del(void* s) {
    auto string_self = (String*) s;

    if (string_self->s) {
        free(string_self->s);
        string_self->s = nullptr;
    }
}

static void String_grow_to(String* s, uint32_t new_cap) {
    const auto real_new_cap = new_cap;
    char* new_data = realloc(s->s, sizeof(char) * new_cap);
    if (!new_data) {
        CORA_PANIC("Failed to grow String here.");
    }

    s->s = new_data;
    s->cap = real_new_cap;
}

void String_append_raw(String* s, const char* cstr, uint32_t n) {
    const uint32_t next_pos = s->n;
    const uint32_t curr_cap = s->cap;
    const uint32_t next_cap = (3 * (s->cap + n)) / 2;

    if (next_pos >= curr_cap) {
        String_grow_to(s, next_cap);
    }

    memcpy(s->s + next_pos, cstr, n);
    s->s[next_pos + n] = '\0';
    s->n += n;
}

void String_append_Str(String* s, const Str* src) {
    String_append_raw(s, src->s, src->n);
}

[[nodiscard]]
uint32_t String_eq(const String* lhs, const String* rhs) {
    if (lhs->n != rhs->n) {
        return false;
    }

    return !strncmp(lhs->s, rhs->s, lhs->n);
}

void String_print(FILE* f, const String* s) {
    fwrite(s->s, sizeof(char), s->n, f);
}



[[nodiscard]]
Str Str_from_raw(const char* cstr, uint32_t n) {
    return (Str) {
        .s = cstr,
        .n = n
    };
}

[[nodiscard]]
Str Str_from_String(const String* s) {
    return (Str) {
        .s = s->s,
        .n = s->n
    };
}

[[nodiscard]]
bool Str_eq_Str(const Str* lhs, const Str* rhs) {
    if (lhs->n != rhs->n) {
        return false;
    }

    return lhs->s == rhs->s || !strncmp(lhs->s, rhs->s, lhs->n);
}

[[nodiscard]]
bool Str_eq_String(const Str* lhs, const String* rhs) {
    if (lhs->n != rhs->n) {
        return false;
    }

    return lhs->s == rhs->s || !strncmp(lhs->s, rhs->s, lhs->n);
}

void Str_print(FILE* f, const Str* s) {
    fwrite(s->s, sizeof(char), s->n, f);
}
