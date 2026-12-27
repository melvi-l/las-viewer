#include "common/common.h"
#include "tracy/Tracy.hpp"

static u64 max_point_count = 1ULL << 24;

#define FACTOR INT16_MAX

// @cloud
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

// @grid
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
const f32 radius = 10;
static bool camera_update(Camera *camera, f64 delta_time) {
    ZoneScopedN("camera_update");
    camera->elapsed += delta_time;
    camera->position = {
        radius * MM_COS((f32)camera->elapsed / 10000.f),
        radius * MM_SIN((f32)camera->elapsed / 10000.f),
        radius / 4,
    };
    return true;
}

// @grid
static bool grid_init(Grid *grid) {
    *grid = {
        .ideal_spacing = 1.,
        .flags = GRID_ENABLED | X_ENABLED | Y_ENABLED,
    };
    return true;
}
static bool grid_update(Grid *grid) {
    (void)grid;
    return true;
}

static bool cd_ndc_to_plane(m_mat4 view_proj_inv, f32 ndc_x, f32 ndc_y, m_vec3 *out) {
    m_vec4 near_h = m_linear_combine_m4_v4(view_proj_inv, m_vec4{ndc_x, ndc_y, 0.0f, 1.0f});
    m_vec4 far_h = m_linear_combine_m4_v4(view_proj_inv, m_vec4{ndc_x, ndc_y, 1.0f, 1.0f});
    m_vec3 near = m_vec3{near_h.x / near_h.w, near_h.y / near_h.w, near_h.z / near_h.w};
    m_vec3 far = m_vec3{far_h.x / far_h.w, far_h.y / far_h.w, far_h.z / far_h.w};

    f32 t = -near.z / (far.z - near.z);
    if (t < 0.0f || t > 1.0f) return false; // ray misses the ground plane

    *out = m_add_v3(near, m_mul_v3(m_sub_v3(far, near), m_vec3{t, t, t}));
    return true;
}

static bool get_globals(Application *app) {
    RdGlobalUniform *out = &app->renderer.global_uniform;

    Camera *camera = &app->camera;
    Size size = app->platform.api.get_framebuffer_size(&app->platform);

    {
        ZoneScopedN("globals::camera");
        f32 aspect_ratio = (f32)size.width / (f32)size.height;
        m_mat4 proj = m_perspective_m4(camera->fov_deg, aspect_ratio, camera->near, camera->far);
        m_mat4 view = m_look_at(camera->position, m_vec3{}, m_vec3{0., 0., 1.});
        out->view_proj = m_mul_mat4(proj, view);
        out->view_proj_inv = m_inv_m4(out->view_proj);
    }

    {
        ZoneScopedN("globals::grid");
        Grid *grid = &app->grid;
        m_vec3 center = {}, px = {}, py = {};
        bool hit = cd_ndc_to_plane(out->view_proj_inv, 0.0f, 0.0f, &center) &&
                   cd_ndc_to_plane(out->view_proj_inv, 2.0f / (f32)size.width, 0.0f, &px) &&
                   cd_ndc_to_plane(out->view_proj_inv, 0.0f, 2.0f / (f32)size.height, &py);
        if (hit) {
            m_vec3 dx = m_sub_v3(px, center);
            m_vec3 dy = m_sub_v3(py, center);
            f32 world_per_pixel = MAX(m_sqrt(m_dot_v3(dx, dx)), m_sqrt(m_dot_v3(dy, dy)));
            if (world_per_pixel > 0.0f && MM_IS_FINITE(world_per_pixel)) {
                grid->ideal_spacing = world_per_pixel * 20.0f;
            }
        }
        out->grid.ideal_space = grid->ideal_spacing;
        out->grid.flags = grid->flags;
    }

    return true;
}
