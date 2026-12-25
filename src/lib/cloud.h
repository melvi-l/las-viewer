#include "common/base.h"

typedef struct Camera {
    f32 fov_deg, near, far;
    m_vec3 position;
    f64 elapsed;
} Camera;

typedef struct Point { // 10
    i16 x, y, z;       // 2 * 3 = 6
    u8 r, g, b, a;     // 4 * 1 = 4
} Point;

typedef struct Cloud {
    Arena *arena;
    u64 point_count;
    Point *points;
} Cloud;
