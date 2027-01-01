#include <string.h>
#include <assert.h>
#include "common/dynarr.h"



[[nodiscard]]
DynArray DynArr_new(uint32_t initial_cap, uint32_t item_size) {
    CORA_CALLOC(uint8_t, item_size * initial_cap, temp_data, "Failed to allocate DynArray data here.")

    return (DynArray) {
        .data = temp_data,
        .item_sz = item_size,
        .n = 0,
        .cap = initial_cap
    };
}

void DynArr_del(DynArray* da, cora_deleter_t d) {
    if (!da->data) {
        return;
    }

    if (d != nullptr) {
        const uint32_t item_size = da->item_sz;
        const uint32_t del_end_pos = da->n;

        for (uint32_t del_pos = 0; del_pos < del_end_pos; del_pos++) {
            auto target_item_addr = (uint8_t*) da->data + item_size * del_pos;

            d(target_item_addr);
        }
    }

    free(da->data);
    da->data = nullptr;
}

void DynArr_del_ptrs(DynArray* da, cora_deleter_t d) {
    if (!da->data) {
        return;
    }

#ifdef CORAJS_ENABLE_RUNTIME_DIAGNOSIS
    assert(sizeof(void*) == da->item_sz);
#endif

    if (d != nullptr) {
        const uint32_t item_size = da->item_sz;
        const uint32_t del_end_pos = da->n;

        for (uint32_t del_pos = 0; del_pos < del_end_pos; del_pos++) {
            auto target_item_addr_ptr = (void**) da->data + item_size * del_pos;

            d(target_item_addr_ptr[0]);
        }
    }

    free(da->data);
    da->data = nullptr;
}

static void DynArr_grow_to(DynArray* da, uint32_t new_cap) {
    uint8_t* new_data = realloc(da->data, da->item_sz * new_cap);
    if (!new_data) {
        CORA_PANIC("Could not reallocate DynArray data here, possibly from invalid size.");
    }

    da->data = new_data;
    da->cap = new_cap;
}

void* DynArr_push(DynArray* da, const void* item) {
    const uint32_t next_pos = da->n;
    const uint32_t curr_cap = da->cap;
    const uint32_t next_cap = da->cap * 2;

    if (next_pos >= curr_cap) {
        DynArr_grow_to(da, next_cap);
    }

    const auto item_sizing = da->item_sz;
    uint8_t* target_addr = (uint8_t*) da->data + item_sizing * next_pos;

    memcpy(target_addr, item, item_sizing);
    da->n++;

    return target_addr;
}

void DynArr_pop(DynArray* da, cora_deleter_t d) {
    if (da->n <= 0) {
        return;
    }

    if (d != nullptr) {
        d(DynArr_last_mut(da));
    }

    da->n--;
}
