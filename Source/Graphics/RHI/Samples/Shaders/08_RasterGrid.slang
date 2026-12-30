struct PushConstants
{
    uint shape;
};

[[vk::push_constant]] PushConstants pc : register(b999);

//! Counter-clockwise, then clockwise
static const float2 TRIANGLES[6] = {
    float2(-0.9, -0.7), float2(-0.1, -0.7), float2(-0.5, 0.7),
    float2(0.1, -0.7), float2(0.5, 0.7), float2(0.9, -0.7)
};

float2 ShapePosition(uint id)
{
    switch (pc.shape)
    {
        case 1: return float2(-0.9 + 0.3 * id, (id & 1) == 0 ? -0.7 : 0.7);
        case 2: return float2((id & 1) == 0 ? -0.9 : 0.9, -0.9 + 0.028 * (id / 2) + ((id & 1) == 0 ? 0.0 : 0.1));
        case 3: return float2(-0.9 + 1.8 * id / 128.0, (id & 1) == 0 ? -0.8 : 0.8);
        case 4: return float2(-0.9 + 1.8 * (id % 64) / 63.0, -0.9 + 1.8 * (id / 64) / 63.0);
        default: return TRIANGLES[id];
    }
}

struct VSOutput
{
    float4 position : SV_Position;
#ifdef SAMPLE_POINT_SIZE
    //! Vulkan requires it for point lists, D3D12 has no such semantic
    float pointSize : SV_PointSize;
#endif
};

VSOutput mainVS(uint vertexId : SV_VertexID)
{
    VSOutput output;
    output.position = float4(ShapePosition(vertexId), 0.0, 1.0);
#ifdef SAMPLE_POINT_SIZE
    output.pointSize = 1.0;
#endif
    return output;
}

float4 mainPS(bool isFront : SV_IsFrontFace) : SV_Target
{
    return isFront ? float4(0.2, 0.9, 0.3, 1.0) : float4(1.0, 0.5, 0.1, 1.0);
}
