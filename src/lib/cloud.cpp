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
        point->z = (i16)(2 * (rand() % FACTOR)) - (i16)FACTOR;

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
    (void)cloud;
    (void)delta_time;
    // for (u64 i = 0; i < cloud->point_count; i++) {
    //     Point *point = &cloud->points[i];
    //     point->x += i16(delta_time * 10);
    //     point->y += i16(delta_time * 10);
    //     // point->z += 1;
    // }
    return true;
}
// static bool cd_destroy(Cloud *cloud) {
//     (void)cloud;
//     return true;
// }
//
static bool camera_init(Camera *camera) {
    ZoneScopedN("camera_init");
    *camera = {
        .fov_deg = 45,
        .near = .1f,
        .far = 1000,
        .position = {
            1.,
            1.,
            1.,
        },
    };
    return true;
}

const i32 radius = 10;
static bool camera_update(Camera *camera, f64 delta_time) {
    ZoneScopedN("camera_update");
    camera->elapsed += delta_time;
    camera->position = {
        radius * MM_COS((f32)camera->elapsed / 10000.f),
        radius * MM_SIN((f32)camera->elapsed / 10000.f),
        2,
    };
    return true;
}

static bool camera_get_globals(Camera *camera, Size size, RdGlobalUniform *out) {
    ZoneScopedN("camera_get_globals");
    f32 aspect_ratio = (f32)size.width / (f32)size.height;
    m_mat4 proj = m_perspective_m4(camera->fov_deg, aspect_ratio, camera->near, camera->far);
    m_mat4 view = m_look_at(camera->position, m_vec3{}, m_vec3{0., 0., 1.});
    out->view_proj = m_mul_mat4(proj, view);
    out->view_proj_inv = m_inv_m4(out->view_proj);
    return true;
}
