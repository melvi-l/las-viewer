struct UniformBuffer {
    float4x4 view_proj;
    float4x4 view_proj_inv;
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

static const float ideal_px_spacing = 20.0;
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

float get_grid_pattern(float2 position, GridLevel level) {
    float2 uv = position.xy / level.world_cell_size;
    float2 dist = abs(frac(uv + 0.5) - 0.5);
    float2 pixel_dist = dist / fwidth(uv);

    float d = min(pixel_dist.x, pixel_dist.y);
    float half_width = level.line_px_width * 0.5;
    
    return level.opacity * (1.0 - smoothstep(
        half_width - 0.5,
        half_width + 0.5,
        d
    ));
}
[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target0 {
    float3 near = input.near, far = input.far;
    
    // plane point
    float t = - near.z / (far.z - near.z);
    if (t < 0 || t > 1) discard;
    float3 position = near + (far - near) * t;

    // color
    float2 s = step(0.0, position.xy);
    float3 base = lerp(
        lerp(float3(0, 0, 1), float3(1, 1, 0), s.x),
        lerp(float3(0, 1, 0), float3(1, 0, 0), s.x),
        s.y
    );

    // lod selection
    float2 footprint = fwidth(position.xy);
    // float world_per_pixel = max(footprint.x, footprint.y);
    // float ideal_world_spacing = ideal_px_spacing * world_per_pixel;
    // uint lower = 0;
    // [unroll]
    // for (uint i = 0; i < LOD_COUNT - 1; i++) {
    //     lower = ideal_world_spacing >= lod[i].world_cell_size ? i : lower;
    // }
    // uint upper = lower + 1;
    // 
    // float small = get_grid_pattern(position.xy, lod[lower]);
    // float big = get_grid_pattern(position.x, footprint, lod[upper]);

    // float grid = max(small, big);
    
    float grid = max(get_grid_pattern(position.xy, lod[2]), get_grid_pattern(position.xy, lod[1]));

    float3 color = base * grid;

    // attenuation
    float attenuation = distance(position, near); 

    return float4(color / attenuation, 1.);
}
