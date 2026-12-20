#include <string.h>
#include "runtime/shape_manager.h"



void cora_js_shape_transit_del(void* transit) {
    JSShapeTransits* st = transit;

    if (st->khashes) {
        free(st->khashes);
        st->khashes = nullptr;
    }

    if (st->child_shape_ids) {
        free(st->child_shape_ids);
        st->child_shape_ids = nullptr;
    }
}

[[nodiscard]]
static int32_t jssm_next_id(JSShapeManager* sm) {
    const auto next_id = sm->next_id;

    if (sm->next_id >= sm->max_id) {
        CORA_PANIC("Exhausted shape interning IDs in jssm_next_id.");
    }

    sm->next_id++;

    return next_id;
}

[[nodiscard]]
JSShapeManager cora_jssm_new(int32_t capacity) {
    CORA_CALLOC(JSShapeTransits, capacity, temp_transits, "Failed to allocate temp_transits in cora_jssm_new(...)")
    CORA_CALLOC(JSShape, capacity, temp_shapes, "Failed to allocate temp_shapes in cora_jssm_new(...)")

    return (JSShapeManager) {
        .transits = temp_transits,
        .shapes = temp_shapes,
        .next_id = 0,
        .max_id = capacity
    };
}

void cora_jssm_del(JSShapeManager* sm) {
    if (sm->transits) {
        for (int32_t st_id = 0; st_id < sm->next_id; st_id++) {
            cora_js_shape_transit_del(sm->transits + st_id);
        }

        free(sm->transits);
        sm->transits = nullptr;
    }

    if (sm->shapes) {
        for (int32_t shape_id = 0; shape_id < sm->next_id; shape_id++) {
            cora_js_shape_del(sm->shapes + shape_id);
        }

        free(sm->shapes);
        sm->shapes = nullptr;
    }
}

[[nodiscard]]
int32_t cora_jssm_store(JSShapeManager* sm, const JSShape* shape) {
    const auto target_id = jssm_next_id(sm);

    CORA_CALLOC(size_t, 4, temp_khashes, "Failed to allocate temp_khashes here.")
    CORA_CALLOC(int32_t, 4, temp_child_sids, "Failed to allocate temp_child_sids here.")

    sm->transits[target_id] = (JSShapeTransits) {
        .khashes = temp_khashes,
        .child_shape_ids = temp_child_sids,
        .children_n = 0,
        .children_cap = 4
    };
    memcpy(&sm->shapes[target_id], shape, sizeof(JSShape));

    return target_id;
}
