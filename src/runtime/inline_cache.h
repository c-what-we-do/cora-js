#pragma once

#include <stdint.h>



typedef enum cora_ic_state_t : uint8_t {
    cora_ic_idle,   // the IC is awaiting its first information
    cora_ic_mono,   // the IC can cache 1 entry of property access info
    cora_ic_poly,   // the IC can cache 4 entries of property access info
    cora_ic_dead,
} ICState;

typedef enum cora_ic_leeways_t : uint16_t {
    cora_ic_leeway_idle = 1,        // after 1st miss, activate IC as monomorphic
    cora_ic_leeway_mono = 10,       // here, promote IC from monomorphic to polymorphic fast!
    cora_ic_leeway_poly = 1000,
    cora_ic_leeway_dead = 0xffff,
} JSICLeeway;

typedef enum cora_ic_windows_t : uint8_t {
    cora_ic_window_idle = 0,
    cora_ic_window_mono = 1,
    cora_ic_window_poly = 4,
    cora_ic_window_dead = 0,
} JSICWindow;

typedef struct cora_ic_t {
    int32_t shapes[4];
    int32_t offsets[4];
    int32_t recievers[4];
    JSICLeeway leeway;
    ICState state;
    bool needs_proto_refetch;
} JSIC;
