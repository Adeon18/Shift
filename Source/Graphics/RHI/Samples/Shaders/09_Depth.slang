struct PushConstants
{
    float4 color;
    float2 center;
    float2 halfSize;
    float depthLeft;
    float depthRight;
};

[[vk::push_constant]] PushConstants pc : register(b999);

static const float2 CORNERS[6] = {
    float2(-1.0, -1.0), float2(1.0, -1.0), float2(1.0, 1.0),
    float2(1.0, 1.0), float2(-1.0, 1.0), float2(-1.0, -1.0)
};

float4 mainVS(uint vertexId : SV_VertexID) : SV_Position
{
    const float2 corner = CORNERS[vertexId];
    return float4(pc.center + corner * pc.halfSize, lerp(pc.depthLeft, pc.depthRight, corner.x * 0.5 + 0.5), 1.0);
}

float4 mainPS() : SV_Target
{
    return pc.color;
}
