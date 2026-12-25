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

    // checkerboard
    float cell_size = .5;
    int2 cell = int2(floor(position.xy / cell_size));
    int parity = (cell.x + cell.y) & 1;
    
    float3 color = lerp(
        base,
        float3(0, 0, 0),
        float(parity)
    );

    // attenuation
    float attenuation = distance(position, near); 

    return float4(color / attenuation, 1.);
}
