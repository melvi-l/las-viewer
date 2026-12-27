[Flags]
enum ShaderFlags : uint {
    X_ENABLED = 1u << 0,
    Y_ENABLED = 1u << 1,
    GRID = 1u << 2,
};
struct GridParams {
    float ideal_spacing; // computed once per frame on CPU from viewport center
    uint flags;
    bool enabled(ShaderFlags flag) {
        return (flags & uint(flag)) != 0u;
    }
}
struct UniformBuffer {
    float4x4 view_proj;
    float4x4 view_proj_inv;
    GridParams grid_params;
};
ConstantBuffer<UniformBuffer> ubo;

struct VertexOutput {
    float4 position: SV_Position;
    float3 near;
    float3 far;  
};

static const float2 positions[3] =
{
    float2(-1., -1),
    float2(3.,  -1),
    float2(-1.,  3),
};
[shader("vertex")]
VertexOutput vertexMain(uint vertexID : SV_VertexID) {
    float2 clipSpace = positions[vertexID];

    VertexOutput output;
    float4 near_h = mul(ubo.view_proj_inv, float4(clipSpace, 0.0, 1.0));
    output.near = near_h.xyz / near_h.w;
    float4 far_h = mul(ubo.view_proj_inv, float4(clipSpace, 1.0, 1.0));
    output.far = far_h.xyz / far_h.w;

    output.position = float4(clipSpace, 0., 1.);

    return output;
}

struct GridLevel {
    float world_cell_size;
    float line_px_width;
    float opacity;
}
static const uint LOD_COUNT = 5;
static const GridLevel lod[LOD_COUNT] = {
    {  0.1, 1.0, 0.2},
    {  0.2, 1.0, 0.3},
    {  1.0, 2.0, 0.4},
    { 10.0, 2.0, 0.6},
    {100.0, 3.0, 0.8},
};
static const float low_threshold_spacing = 1., high_threshold_spacing = 8.;
float get_grid_pattern(float2 position, float2 footprint, GridLevel level) {
    float2 derivatives = footprint / max(level.world_cell_size, eps);
    float2 dist = abs(frac(position / level.world_cell_size + 0.5) - 0.5);
    float2 pixel_dist = dist / max(derivatives, float2(eps, eps));

    float d = min(pixel_dist.x, pixel_dist.y);
    float half_width = level.line_px_width * 0.5;
    float coverage = 1.0 - smoothstep(
        half_width - 0.5,
        half_width + 0.5,
        d
    );

    float pixel_footprint = max(max(footprint.x, footprint.y), eps);
    float visibility = smoothstep(low_threshold_spacing, high_threshold_spacing, level.world_cell_size / pixel_footprint);

    return coverage * level.opacity * visibility;
}

struct AxisParams {
    float line_px_width;
    float3 x_color;
    float3 y_color;
};
static const AxisParams axis_params = {
    1.,
    float3(1,0,0),
    float3(0,1,0),
};

static const float eps = 1e-6;

[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target0 {
    float3 near = input.near, far = input.far;

    // @grid
    // plane point
    float t = - near.z / (far.z - near.z);
    float3 position = near + (far - near) * t;
    float2 footprint = fwidth(position.xy);
    if (t < 0 || t > 1) discard;

    // color
    float2 s = step(0.0, position.xy);
    float3 color = float3(0);

    // @grid
    if (ubo.grid_params.enabled(ShaderFlags.GRID)) {
        uint lower = 0;
        [unroll]
        for (uint i = 0; i < LOD_COUNT - 1; i++) {
            lower = (ubo.grid_params.ideal_spacing.x >= lod[i].world_cell_size) ? i : lower;
        }
        uint upper = lower + 1;

        float grid = max(
            get_grid_pattern(position.xy, footprint, lod[lower]),
            get_grid_pattern(position.xy, footprint, lod[upper])
        );
        color = float(.5) * grid;
    }

    // @axis 
    float2 axis_px_dist = abs(position.yx) / max(fwidth(position.yx), eps);
    float2 axis_coverage = float2(1.0) - smoothstep(
            float2(axis_params.line_px_width * 0.5 - 0.5),
            float2(axis_params.line_px_width * 0.5 + 0.5),
            axis_px_dist,
            );
    if (ubo.grid_params.enabled(ShaderFlags.X_ENABLED)) {
        color = lerp(color, axis_params.x_color, axis_coverage.x);
    }
    if (ubo.grid_params.enabled(ShaderFlags.Y_ENABLED)) {
        color = lerp(color, axis_params.y_color, axis_coverage.y);
    }

    float dist = distance(position, near);
    float fade = 1.0 - smoothstep(30.0, 50.0, dist);

    color *= fade;

    return float4(color, 1.);
}
