import BufferAccess;

struct PushConstants
{
    uint64_t indices;
    uint64_t positions;
    uint64_t colors;
};

[[vk::push_constant]] PushConstants pc : register(b999);

struct VSOutput
{
    float4 position : SV_Position;
    float3 color : COLOR;
};

VSOutput mainVS(uint vertexId : SV_VertexID)
{
    const uint index = LoadAt<uint>(pc.indices, vertexId);

    VSOutput output;
    output.position = float4(LoadAt<float2>(pc.positions, index), 0.0, 1.0);
    output.color = LoadAt<float3>(pc.colors, index);
    return output;
}

float4 mainPS(VSOutput input) : SV_Target
{
    return float4(input.color, 1.0);
}
