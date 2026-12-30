#include "runtime/js_object.h"

void cora_js_object_del(void* obj) {
    JSObject* o = obj;

    if (!o->global) {
        if (o->pvals) {
            free(o->pvals);
            o->pvals = nullptr;
        }
    }

    if (o->ivals) {
        free(o->ivals);
        o->ivals = nullptr;
    }
}