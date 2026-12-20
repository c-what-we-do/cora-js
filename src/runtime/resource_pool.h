#pragma once

#include "common/utils.h"
#include "common/dynarr.h"



typedef enum cora_ent_flags_t : uint16_t {
    cora_ent_reached = 0x1000,
    cora_ent_tenured = 0x2000,
} JSEntityFlags;

static constexpr uint16_t cora_entity_mask_age = 0x0fff;
static constexpr uint16_t cora_entity_mask_flags = 0xf000;

typedef struct cora_res_handle_mut_t {
    void* p;
    int32_t id;
} JSResHandleMut;

typedef struct cora_res_handle_t {
    const void* p;
    int32_t id;
} JSResHandle;

[[nodiscard]]
CORA_INLINE JSResHandle cora_res_handle_from_mut(JSResHandleMut* handle_mut) {
    return (JSResHandle) {
        .p = handle_mut->p,
        .id = handle_mut->id
    };
}

static constexpr JSResHandleMut cora_dud_entity_handle_mut = {
    .p = nullptr,
    .id = -1
};

static constexpr JSResHandle cora_dud_entity_handle = {
    .p = nullptr,
    .id = -1
};

typedef struct cora_res_pool_t {
    DynArray young_ids;
    DynArray free_ids;
    void* mem;
    uint16_t* metadata;
    size_t unit_cost;
    size_t cost;
    size_t gc_cost;
    int32_t next_id;
    int32_t max_id;
    int32_t meta_cap;
} JSResPool;

[[nodiscard]]
JSResPool res_pool_new(int32_t capacity, size_t item_size, const size_t gc_ratio[]);

void res_pool_del(JSResPool* pool, cora_deleter_t d);

[[nodiscard]]
CORA_INLINE bool res_pool_ripe(const JSResPool* pool) {
    return pool->cost > pool->gc_cost;
}

[[nodiscard]]
CORA_INLINE const void* res_pool_get(const JSResPool* pool, int32_t id) {
    if (id < 0 || id >= pool->next_id) {
        return nullptr;
    }

    return ((const uint8_t*) pool->mem) + ((size_t) id * pool->unit_cost);
}

[[nodiscard]]
CORA_INLINE void* res_pool_get_mut(JSResPool* pool, int32_t id) {
    if (id < 0 || id >= pool->next_id) {
        return nullptr;
    }

    return ((uint8_t*) pool->mem) + ((size_t) id * pool->unit_cost);
}

[[nodiscard]]
CORA_INLINE const void* res_pool_get_fast(const JSResPool* pool, int32_t id) {
    return ((const uint8_t*) pool->mem) + ((size_t) id * pool->unit_cost);
}

[[nodiscard]]
CORA_INLINE void* res_pool_get_mut_fast(JSResPool* pool, int32_t id) {
    return ((uint8_t*) pool->mem) + ((size_t) id * pool->unit_cost);
}

[[nodiscard]]
CORA_INLINE JSResHandle res_pool_get_handle(const JSResPool* pool, int32_t id) {
    if (id < 0 || id >= pool->next_id) {
        return cora_dud_entity_handle;
    }

    return (JSResHandle) {
        .p = ((const uint8_t*) pool->mem) + ((size_t) id * pool->unit_cost),
        .id = id
    };
}

[[nodiscard]]
CORA_INLINE JSResHandleMut res_pool_get_mut_handle(JSResPool* pool, int32_t id) {
    if (id < 0 || id >= pool->next_id) {
        return cora_dud_entity_handle_mut;
    }

    return (JSResHandleMut) {
        .p = ((uint8_t*) pool->mem) + ((size_t) id * pool->unit_cost),
        .id = id
    };
}

[[nodiscard]]
CORA_INLINE JSResHandle res_pool_get_handle_fast(const JSResPool* pool, int32_t id) {
    return (JSResHandle) {
        .p = ((const uint8_t*) pool->mem) + ((size_t) id * pool->unit_cost),
        .id = id
    };
}

[[nodiscard]]
CORA_INLINE JSResHandleMut res_pool_get_mut_handle_fast(JSResPool* pool, int32_t id) {
    return (JSResHandleMut) {
        .p = ((uint8_t*) pool->mem) + ((size_t) id * pool->unit_cost),
        .id = id
    };
}

[[nodiscard]]
JSResHandleMut res_pool_store(JSResPool* pool, const void* res);

void res_pool_erase(JSResPool* pool, int32_t id, cora_deleter_t d);
