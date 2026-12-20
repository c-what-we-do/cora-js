#include <string.h>
#include "runtime/resource_pool.h"



static constexpr size_t cora_max_ent_pool_cap = 0xffff;

[[nodiscard]]
static int32_t res_pool_gen_id(JSResPool* pool) {
    if (DynArr_len(&pool->free_ids) <= 0) {
        const auto next_id = pool->next_id;

        if (next_id < pool->max_id) {
            pool->next_id++;
        } else {
            CORA_PANIC("Exhausted ResPool: no IDs available!");
        }

        return next_id;
    } else {
        const int32_t* next_free_id = DynArr_last(&pool->free_ids);
        const auto next_id_2 = *next_free_id;

        DynArr_pop(&pool->free_ids, nullptr);

        return next_id_2;
    }
}



[[nodiscard]]
JSResPool res_pool_new(int32_t capacity, size_t item_size, const size_t gc_ratio[]) {
    const size_t checked_capacity = (capacity < 0 || capacity > cora_max_ent_pool_cap) ? cora_max_ent_pool_cap : (size_t) capacity;

    void* mem = calloc(checked_capacity, item_size);
    if (!mem) {
        CORA_PANIC("Could not allocate memory for JSResPool here.");
    }

    auto young_ids = DynArr_new(8, sizeof(int32_t));
    auto free_ids = DynArr_new(8, sizeof(int32_t));
    CORA_CALLOC(uint16_t, checked_capacity, metadata_buf, "Could not allocate metadata buffer for JSResPool here.");

    return (JSResPool) {
        .young_ids = young_ids,
        .free_ids = free_ids,
        .mem = mem,
        .metadata = metadata_buf,
        .unit_cost = item_size,
        .cost = 0,
        .gc_cost = ((gc_ratio[0] * item_size) / gc_ratio[1]),
        .next_id = 0,
        .max_id = checked_capacity,
        .meta_cap = checked_capacity
    };
}

void res_pool_del(JSResPool* pool, cora_deleter_t d) {
    if (pool->metadata) {
        free(pool->metadata);
        pool->metadata = nullptr;
    }

    if (pool->mem) {
        const auto pool_last_id = pool->next_id;

        for (int32_t pos = 0; pos < pool_last_id; pos++) {
            d(res_pool_get_mut_fast(pool, pos));
        }

        free(pool->mem);
        pool->mem = nullptr;
    }
    
    DynArr_del(&pool->free_ids, nullptr);
    DynArr_del(&pool->young_ids, nullptr);
}

[[nodiscard]]
JSResHandleMut res_pool_store(JSResPool* pool, const void* res) {
    const auto next_id = res_pool_gen_id(pool);
    const auto mem_copy_size = pool->unit_cost;

    uint8_t* dest_ptr = ((uint8_t*) pool->mem) + ((size_t) next_id * mem_copy_size);
    memcpy(dest_ptr, res, mem_copy_size);
    pool->cost += mem_copy_size;

    DynArr_push(&pool->young_ids, &next_id);

    return (JSResHandleMut) {
        .p = dest_ptr,
        .id = next_id
    };
}

void res_pool_erase(JSResPool* pool, int32_t id, cora_deleter_t d) {
    if (id < 0 || id >= pool->next_id) {
        return;
    }

    d(res_pool_get_mut_fast(pool, id));
    pool->cost -= pool->unit_cost;

    DynArr_push(&pool->free_ids, &id);
}
