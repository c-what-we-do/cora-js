#pragma once

#include "common/utils.h"



typedef struct cora_str_t Str;

typedef struct cora_string_t {
    char* s;
    uint32_t n;
    uint32_t cap;
} String;

[[nodiscard]]
String String_new(uint32_t cap);

[[nodiscard]]
String String_from_raw(const char* cstr, uint32_t n);

[[nodiscard]]
String String_from_Str(const Str* s);

void String_del(void* s);

[[nodiscard]]
CORA_INLINE uint32_t String_len(const String* s) {
    return s->n;
}

[[nodiscard]]
CORA_INLINE const char* String_data(const String* s) {
    return s->s;
}

void String_append_raw(String* s, const char* cstr, uint32_t n);

void String_append_Str(String* s, const Str* src);

[[nodiscard]]
uint32_t String_eq(const String* lhs, const String* rhs);

void String_print(FILE* f, const String* s);



typedef struct cora_str_t {
    const char* s;
    uint32_t n;
} Str;

[[nodiscard]]
Str Str_from_raw(const char* cstr);

[[nodiscard]]
Str Str_from_String(const String* s);

[[nodiscard]]
bool Str_eq_Str(const Str* lhs, const Str* rhs);

[[nodiscard]]
bool Str_eq_String(const Str* lhs, const String* rhs);

[[nodiscard]]
CORA_INLINE bool Str_eq_raw(const Str* lhs, const char* cstr) {
    const auto temp = Str_from_raw(cstr);

    return Str_eq_Str(lhs, &temp);
}

void Str_print(FILE* f, const Str* s);

[[nodiscard]]
double Str_to_f64(const Str* s);
