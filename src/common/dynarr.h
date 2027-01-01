#pragma once

#include "common/utils.h"



typedef struct cora_dynarr_t {
    void* data;
    uint32_t item_sz;
    uint32_t n;
    uint32_t cap;
} DynArray;

[[nodiscard]]
DynArray DynArr_new(uint32_t initial_cap, uint32_t item_size);

void DynArr_del(DynArray* da, cora_deleter_t d);

void DynArr_del_ptrs(DynArray* da, cora_deleter_t d);

[[nodiscard]]
CORA_INLINE uint32_t DynArr_len(const DynArray* da) {
    return da->n;
}

[[nodiscard]]
CORA_INLINE const void* DynArr_get(const DynArray* da, uint32_t pos) {
    if (pos >= da->n) {
        return nullptr;
    }

    return (const uint8_t*) da->data + (da->item_sz * pos);
}

[[nodiscard]]
CORA_INLINE void* DynArr_get_mut(DynArray* da, uint32_t pos) {
    if (pos >= da->n) {
        return nullptr;
    }

    return (uint8_t*) da->data + (da->item_sz * pos);
}

[[nodiscard]]
CORA_INLINE const void* DynArr_last(const DynArray* da) {
    if (da->n <= 0) {
        return nullptr;
    }

    return (const uint8_t*) da->data + (da->item_sz * (da->n - 1));
}

[[nodiscard]]
CORA_INLINE void* DynArr_last_mut(DynArray* da) {
    if (da->n <= 0) {
        return nullptr;
    }

    return (uint8_t*) da->data + (da->item_sz * (da->n - 1));
}

[[nodiscard]]
CORA_INLINE const void* DynArr_get_unchecked(const DynArray* da, uint32_t pos) {
    return (const uint8_t*) da->data + (da->item_sz * pos);
}

[[nodiscard]]
CORA_INLINE void* DynArr_get_unchecked_mut(const DynArray* da, uint32_t pos) {
    return (uint8_t*) da->data + (da->item_sz * pos);
}

void* DynArr_push(DynArray* da, const void* item);

void DynArr_pop(DynArray* da, cora_deleter_t d);
