cbuffer FrameUBO : register(b0) {
    column_major float4x4 viewProj;
    float4 cameraPos;
    float4 screenInfo;
    float4 lightPos[4];
    float4 lightColor[4];
    float4 starInfo;
    float4 starExtra;
};

cbuffer PushUI : register(b1) {
    float4 mode; // x > 0.5 => sample fontAtlas
};

Texture2D    fontAtlas : register(t0);
SamplerState fontSamp  : register(s0);

struct VSIn {
    float2 pos   : POSITION;
    float2 uv    : TEXCOORD0;
    float4 color : COLOR;
};

struct VSOut {
    float4 pos   : SV_POSITION;
    float2 uv    : TEXCOORD0;
    float4 color : COLOR;
    float2 ndc   : TEXCOORD1;
};

VSOut VSMain(VSIn inp) {
    VSOut o;
    o.pos   = float4(inp.pos, 0.0, 1.0);
    o.uv    = inp.uv;
    o.color = inp.color;
    o.ndc   = inp.pos;
    return o;
}

float4 PSMain(VSOut inp) : SV_TARGET {
    if (mode.x > 0.5) {
        float4 tex = fontAtlas.Sample(fontSamp, inp.uv);
        if (tex.a < 0.02) discard;
        float time = cameraPos.w;
        float sweep = exp(-pow(sin(inp.ndc.x * 2.5 - time * 1.4), 2.0) * 18.0);
        float3 col = tex.rgb * inp.color.rgb + float3(0.18, 0.16, 0.10) * sweep * tex.a;
        return float4(saturate(col), tex.a * inp.color.a);
    } else {
        return inp.color;
    }
}
