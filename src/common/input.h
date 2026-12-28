#ifndef INPUT_H
#define INPUT_H

#include "common/base.h"
typedef enum InputKind {
    KIND_NONE,
    KIND_PRESS,
    KIND_RELEASE,
    KIND_MOUSEMOVE,
    KIND_SCROLL,
} InputKind;
typedef enum InputModifiers {
    MOD_NONE = 0,
    MOD_CTRL = 1u << 1,
    MOD_MAJ = 1u << 2,
    MOD_ALT = 1u << 3,
} InputModifiers;
typedef enum InputKey {
    MOUSE_LEFT,
    MOUSE_MIDDLE,
    MOUSE_RIGHT,
} InputKey;
typedef struct Input {
    u64 timestamp; // TODO: impl
    InputKind kind;
    u32 modifiers;
    InputKey key;
    u32 code_point;

    f32 mouse_x;
    f32 mouse_y;

    f32 scroll_x;
    f32 scroll_y;
} Input;

#define INPUT_RING_CAPACITY 256
typedef struct InputRing {
    Input elements[INPUT_RING_CAPACITY];
    u32 read_pos;
    u32 write_pos;
} InputRing;

static inline bool input_push(InputRing *ring, Input input) {
    // TODO improve
    if (ring->write_pos - ring->read_pos == 256) {
        printf("[INPUT] warning: dropping input ring buffer element.\n");
        return false;
    }

    ring->elements[ring->write_pos & (INPUT_RING_CAPACITY - 1)] = input;
    ring->write_pos++;

    return true;
};

static inline bool input_pop(InputRing *ring, Input *input) {
    if (ring->write_pos == ring->read_pos) {
        return false;
    }
    *input = ring->elements[ring->read_pos & (INPUT_RING_CAPACITY - 1)];
    ring->read_pos++;
    return true;
};

static inline const char *input_kind_str(InputKind kind) {
    switch (kind) {
    case KIND_NONE:
        return "NONE";
    case KIND_PRESS:
        return "PRESS";
    case KIND_RELEASE:
        return "RELEASE";
    case KIND_MOUSEMOVE:
        return "MOUSEMOVE";
    case KIND_SCROLL:
        return "SCROLL";
    default:
        return "UNKNOWN";
    }
};

static inline void input_print(Input input) {
    printf("[INPUT] kind=%s mods=%u key=%u cp=%u mouse=(%.3f, %.3f) scroll=(%.3f, %.3f)\n",
           input_kind_str(input.kind),
           input.modifiers,
           input.key,
           input.code_point,
           input.mouse_x,
           input.mouse_y,
           input.scroll_x,
           input.scroll_y);
};

#endif
