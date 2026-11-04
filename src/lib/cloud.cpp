#include "common/common.h"
#include "tracy/Tracy.hpp"

static u64 max_point_count = 1ULL << 24;

#define FACTOR INT16_MAX

static bool cd_init(Cloud *cloud) {
    ZoneScopedN("cloud_init");
    srand(69);
    cloud->arena = arena_create(ARENA_DEFAULT_BLOCK_SIZE);
    cloud->point_count = max_point_count;
    printf("[CD] creating %lu\n", cloud->point_count);
    printf("[CD] alea %d\n", rand());
    cloud->points = ARENA_PUSH_ARRAY(cloud->arena, cloud->point_count, Point);
    for (u64 i = 0; i < cloud->point_count; i++) {
        Point *point = &cloud->points[i];
        point->x = (i16)(2 * (rand() % FACTOR)) - (i16)FACTOR;
        point->y = (i16)(2 * (rand() % FACTOR)) - (i16)FACTOR;
        point->z = 1;

        u8 grad = (u8)point->x;
        point->r = grad;
        point->g = grad;
        point->b = grad;
        point->a = 255;
    }
    return true;
}
static bool cd_update(Cloud *cloud, f64 delta_time) {
    ZoneScopedN("update_cloud");
    for (u64 i = 0; i < cloud->point_count; i++) {
        Point *point = &cloud->points[i];
        point->x += i16(delta_time * 10);
        point->y += i16(delta_time * 10);
        // point->z += 1;
    }
    return true;
}
// static bool cd_destroy(Cloud *cloud) {
//     (void)cloud;
//     return true;
// }
