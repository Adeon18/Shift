struct PushConstants
{
    float2 center;
    float2 halfSize;
    float uvMin;
    float uvMax;
    //! w at the top edge, 1 = facing the camera
    float tilt;
    uint samplerIdx;
};

[[vk::push_constant]] PushConstants pc : register(b999);

[[vk::binding(0, 0)]] SamplerState samplers[];
[[vk::binding(1, 0)]] Texture2D textures[];

//! D3D12 has no registers for bindless, the slot indexes the descriptor heap directly
float4 SampleBindless(uint textureIdx, uint samplerIdx, float2 uv)
{
    __target_switch
    {
        case hlsl:
            return DescriptorHandle<Texture2D>(uint2(textureIdx, 0)).Sample(DescriptorHandle<SamplerState>(uint2(samplerIdx, 0)), uv);
        default:
            return textures[textureIdx].Sample(samplers[samplerIdx], uv);
    }
}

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
    const float w = lerp(1.0, pc.tilt, corner.y);

    VSOutput output;
    output.position = float4((pc.center + (corner * 2.0 - 1.0) * pc.halfSize) * w, 0.0, w);
    output.uv = lerp(float2(pc.uvMin), float2(pc.uvMax), float2(corner.x, 1.0 - corner.y));
    return output;
}

float4 mainPS(VSOutput input) : SV_Target
{
    return SampleBindless(0, pc.samplerIdx, input.uv);
}
