#pragma once



#include "common/dynarr.h"
#include "runtime/shape.h"



// JS shape transitions to track known layout relations, thus saving memory.
typedef struct cora_shape_transits_t {
    size_t* khashes;
    int32_t* child_shape_ids;
    int32_t children_n;
    int32_t children_cap;
} JSShapeTransits;

void cora_js_shape_transit_del(void* transit);

typedef struct cora_shape_manager_t {
    // DynArray free_ids;
    JSShapeTransits* transits;
    JSShape* shapes;
    int32_t next_id;
    int32_t max_id;
} JSShapeManager;

[[nodiscard]]
JSShapeManager cora_jssm_new(int32_t capacity);

void cora_jssm_del(JSShapeManager* sm);

[[nodiscard]]
int32_t cora_jssm_store(JSShapeManager* sm, const JSShape* shape);

[[nodiscard]]
CORA_INLINE const JSShape* cora_jssm_get(const JSShapeManager* sm, int32_t id) {
    if (id < 0 || id >= sm->next_id) {
        CORA_PANIC("Invalid shape ID passed to cora_jssm_get(...)");
    }

    return sm->shapes + id;
}

[[nodiscard]]
CORA_INLINE JSShape* cora_jssm_get_mut(JSShapeManager* sm, int32_t id) {
    if (id < 0 || id >= sm->next_id) {
        CORA_PANIC("Invalid shape ID passed to cora_jssm_get(...)");
    }

    return sm->shapes + id;
}

[[nodiscard]]
CORA_INLINE JSShape* cora_jssm_get_fast(const JSShapeManager* sm, int32_t id) {
    return sm->shapes + id;
}

[[nodiscard]]
CORA_INLINE JSShape* cora_jssm_get_mut_fast(JSShapeManager* sm, int32_t id) {
    return sm->shapes + id;
}

[[nodiscard]]
CORA_INLINE const JSShapeTransits* cora_jssm_get_transits_fast(const JSShapeManager* sm, int32_t id) {
    return sm->transits + id;
}

[[nodiscard]]
CORA_INLINE JSShapeTransits* cora_jssm_get_mut_transits_fast(JSShapeManager* sm, int32_t id) {
    return sm->transits + id;
}
