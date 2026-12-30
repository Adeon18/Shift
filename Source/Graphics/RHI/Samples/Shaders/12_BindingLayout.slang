struct Tint
{
    float4 color;
};

struct PushConstants
{
    uint row;
};

[[vk::push_constant]] PushConstants pc : register(b999);

//! D3D12: space = set, register = binding, and an array of N takes N registers
[[vk::binding(0, 0)]] ConstantBuffer<Tint> tintA : register(b0, space0);
[[vk::binding(1, 0)]] ConstantBuffer<Tint> tintB : register(b1, space0);
[[vk::binding(0, 1)]] Texture2D textures[2] : register(t0, space1);
[[vk::binding(2, 1)]] SamplerState samplers[2] : register(s2, space1);
[[vk::binding(4, 1)]] ConstantBuffer<Tint> tintC : register(b4, space1);

struct VSOutput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
    nointerpolation uint column : TEXCOORD1;
};

static const float2 CORNERS[6] = {
    float2(0.0, 0.0), float2(1.0, 0.0), float2(1.0, 1.0),
    float2(1.0, 1.0), float2(0.0, 1.0), float2(0.0, 0.0)
};

VSOutput mainVS(uint vertexId : SV_VertexID, uint column : SV_InstanceID)
{
    const float2 corner = CORNERS[vertexId];
    const float2 origin = float2(-0.96 + 0.39 * column, pc.row == 0 ? 0.1 : -0.8);

    VSOutput output;
    output.position = float4(origin + corner * float2(0.36, 0.7), 0.0, 1.0);
    output.uv = float2(corner.x, 1.0 - corner.y);
    output.column = column;
    return output;
}

float4 mainPS(VSOutput input) : SV_Target
{
    switch (input.column)
    {
        case 0: return tintA.color;
        case 1: return tintB.color;
        case 2: return textures[0].SampleLevel(samplers[0], input.uv, 0.0);
        case 3: return textures[1].SampleLevel(samplers[1], input.uv, 0.0);
        default: return tintC.color;
    }
}
