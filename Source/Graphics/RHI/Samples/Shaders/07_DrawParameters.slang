struct VSInput
{
    float2 position : TEXCOORD0;
    float3 color : TEXCOORD1;
    float2 instanceOffset : TEXCOORD2;
};

struct VSOutput
{
    float4 position : SV_Position;
    float3 color : COLOR;
};

//! Both IDs start at 0 in every draw: a white corner on vertex 0, darker from instance 1 on
VSOutput mainVS(VSInput input, uint vertexId : SV_VertexID, uint instanceId : SV_InstanceID)
{
    VSOutput output;
    output.position = float4(input.position + input.instanceOffset, 0.0, 1.0);
    output.color = (vertexId == 0 ? float3(1.0) : input.color) * (instanceId == 0 ? 1.0 : 0.4);
    return output;
}

float4 mainPS(VSOutput input) : SV_Target
{
    return float4(input.color, 1.0);
}
