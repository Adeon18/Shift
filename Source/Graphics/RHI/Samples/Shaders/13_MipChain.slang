struct PushConstants
{
    float2 center;
    float2 halfSize;
    float lod;
};

[[vk::push_constant]] PushConstants pc : register(b999);

[[vk::binding(0, 0)]] Texture2D mipTexture : register(t0, space0);
[[vk::binding(1, 0)]] SamplerState mipSampler : register(s1, space0);

struct VSOutput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

static const float2 CORNERS[6] = {
    float2(0.0, 0.0), float2(1.0, 0.0), float2(1.0, 1.0),
    float2(1.0, 1.0), float2(0.0, 1.0), float2(0.0, 0.0)
};

VSOutput mainVS(uint vertexId : SV_VertexID)
{
    const float2 corner = CORNERS[vertexId];

    VSOutput output;
    output.position = float4(pc.center + (corner * 2.0 - 1.0) * pc.halfSize, 0.0, 1.0);
    output.uv = float2(corner.x, 1.0 - corner.y);
    return output;
}

float4 mainPS(VSOutput input) : SV_Target
{
    return mipTexture.SampleLevel(mipSampler, input.uv, pc.lod);
}
