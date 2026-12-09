#pragma once
// Auto-generated embedded HLSL sources (from shaders/hlsl/*.hlsl)

namespace xmas::hlsl {

inline constexpr const char* sky_hlsl = R"HLSL(
cbuffer FrameUBO : register(b0) {
    column_major float4x4 viewProj;
    float4 cameraPos;   // xyz = eye, w = time
    float4 screenInfo;  // x = w, y = h, z = aspect, w = goa
    float4 lightPos[4];
    float4 lightColor[4];
    float4 starInfo;    // x = brightness, y = posOffX, z = posOffY, w = twinkleBoost
    float4 starExtra;   // x = streakTailLen, y = streakDirX, z = streakDirY, w = heavensBoost
};

struct VSOut {
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

VSOut VSMain(uint vid : SV_VertexID) {
    float2 positions[3] = {
        float2(-1.0, -1.0),
        float2( 3.0, -1.0),
        float2(-1.0,  3.0)
    };
    VSOut o;
    float2 p = positions[vid];
    o.pos = float4(p, 0.9999, 1.0);
    o.uv  = p * 0.5 + 0.5;
    return o;
}

float hash21(float2 p) {
    p = frac(p * float2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return frac(p.x * p.y);
}

float4 PSMain(VSOut inp) : SV_TARGET {
    float time   = cameraPos.w;
    float aspect = screenInfo.z;
    float goa    = screenInfo.w;
    float2 uv    = inp.uv;
    float2 p     = (uv - 0.5) * float2(aspect, 1.0);

    float3 skyBottom = float3(0.014, 0.028, 0.088);
    float3 skyMid    = float3(0.005, 0.012, 0.048);
    float3 skyTop    = float3(0.002, 0.004, 0.018);
    float3 col = lerp(skyBottom, skyMid, smoothstep(0.0, 0.52, uv.y));
    col = lerp(col, skyTop, smoothstep(0.45, 1.0, uv.y));

    float aSpeed = 1.0 + goa * 2.2;
    float wave1 = sin(p.x * 2.8 + time * 0.35 * aSpeed) * 0.10 + sin(p.x * 5.7 - time * 0.25 * aSpeed) * 0.04;
    float band1 = exp(-pow((uv.y - (0.78 + wave1)) * 8.5, 2.0));
    float wave2 = cos(p.x * 2.1 - time * 0.28 * aSpeed) * 0.08 + sin(p.x * 4.3 + time * 0.42 * aSpeed) * 0.03;
    float band2 = exp(-pow((uv.y - (0.68 + wave2)) * 7.0, 2.0));
    float shimmer = 0.72 + 0.28 * sin(p.x * 9.0 + time * (1.1 + goa * 3.5));
    float3 aurCol1 = lerp(float3(0.015, 0.115, 0.105), float3(0.02, 0.24, 0.22), saturate(goa));
    float3 aurCol2 = lerp(float3(0.065, 0.035, 0.130), float3(0.24, 0.05, 0.28), saturate(goa));
    col += aurCol1 * band1 * shimmer * (0.60 + 0.55 * goa);
    col += aurCol2 * band2 * (0.42 + 0.55 * goa);

    float2 centerOff = p - float2(0.0, 0.04);
    float radialGlow = exp(-dot(centerOff, centerOff) * 3.8);
    col += float3(0.16, 0.085, 0.018) * radialGlow * (0.72 + 0.08 * sin(time * 2.2) + 0.38 * goa);

    float hill1 = 0.20 + 0.045 * sin(p.x * 2.6 + 0.4) + 0.02 * sin(p.x * 7.5);
    float hillMask = smoothstep(hill1 + 0.015, hill1 - 0.005, uv.y);
    float3 hillCol = float3(0.007, 0.014, 0.038) + float3(0.025, 0.018, 0.008) * radialGlow;
    col = lerp(col, hillCol, hillMask * 0.90);

    float heavensBoost = starExtra.w;
    if (uv.y > hill1 - 0.02) {
        float starMask = smoothstep(hill1 - 0.01, hill1 + 0.08, uv.y);
        [unroll]
        for (int layer = 0; layer < 2; ++layer) {
            float scale = (layer == 0) ? 58.0 : 105.0;
            float2 gv = p * scale + float2((float)layer * 19.3, (float)layer * 7.1);
            float2 id = floor(gv);
            float2 f  = frac(gv) - 0.5;
            float rnd = hash21(id + (float)layer * 31.7);
            if (rnd > 0.84) {
                float2 jitter = (float2(hash21(id * 1.7), hash21(id * 2.3)) - 0.5) * 0.65;
                float d = length(f - jitter);
                float twinkle = 0.55 + 0.45 * sin(time * (2.2 + rnd * 4.5) + rnd * 62.8);
                float star = smoothstep(0.11, 0.01, d) * twinkle;
                if (rnd > 0.965) {
                    float2 q = abs(f - jitter);
                    float crossGlow = exp(-q.x * 42.0) * exp(-q.y * 8.0) + exp(-q.y * 42.0) * exp(-q.x * 8.0);
                    star += crossGlow * (0.45 + 0.45 * heavensBoost) * twinkle;
                }
                float3 starTint = lerp(float3(0.80, 0.90, 1.0), float3(1.0, 0.92, 0.72), frac(rnd * 13.7));
                col += starTint * star * starMask * ((layer == 0) ? 0.95 : 0.65) * (1.0 + 0.65 * heavensBoost);
            }
        }
    }

    float starBright = starInfo.x;
    if (starBright > 0.001) {
        float2 starPos = float2(0.56 * aspect * 0.5, 0.34) + starInfo.yz;
        float2 sp = p - starPos;
        float sd = length(sp);

        float twinkleBoost = starInfo.w;
        float extraBright  = max(starBright - 1.0, 0.0);
        float haloExpand   = 1.0 + extraBright * 0.42 + twinkleBoost * 0.35;
        float rayLenExpand = 1.0 + extraBright * 0.65 + twinkleBoost * 0.85;
        float coreAmp      = min(starBright, 1.35);
        float bethCore     = exp(-sd * 30.0) * 0.85 * coreAmp
                           + exp(-sd * (8.0 / haloExpand)) * (0.20 + 0.14 * extraBright) * min(starBright, 1.65);
        float bethCross    = (exp(-abs(sp.x) * 92.0) * exp(-abs(sp.y) * (10.5 / rayLenExpand))
                            + exp(-abs(sp.y) * 92.0) * exp(-abs(sp.x) * (10.5 / rayLenExpand)))
                           * 0.55 * min(starBright, 1.75);

        float diagRays = 0.0;
        if (twinkleBoost > 0.01 || starBright > 1.10) {
            float2 dp = float2(sp.x + sp.y, sp.x - sp.y) * 0.70710678;
            float rayAmp = max(twinkleBoost * 0.95, (starBright - 1.10) * 0.65);
            diagRays = (exp(-abs(dp.x) * 84.0) * exp(-abs(dp.y) * (12.0 / rayLenExpand))
                      + exp(-abs(dp.y) * 84.0) * exp(-abs(dp.x) * (12.0 / rayLenExpand))) * 0.62 * rayAmp;
        }

        float streakGlow = 0.0;
        float streakLen  = starExtra.x;
        if (streakLen > 0.002) {
            float2 sDir = starExtra.yz;
            float along = dot(sp, sDir);
            float tClamped = clamp(along, 0.0, streakLen);
            float perp = length(sp - sDir * tClamped);
            float fade = pow(saturate(1.0 - tClamped / streakLen), 1.65);
            float widthK = lerp(115.0, 46.0, tClamped / streakLen);
            streakGlow = exp(-perp * widthK) * fade * 1.25;
        }

        float flickerFreq = (starBright < 0.5) ? 7.5 : 3.1;
        float flickerAmp  = (starBright < 0.5) ? 0.22 : 0.12;
        float bethPulse   = (1.0 - flickerAmp) + flickerAmp * sin(time * flickerFreq);
        float horizonVis  = smoothstep(hill1 - 0.05, hill1 + 0.04, uv.y);

        float3 starCol = lerp(float3(1.0, 0.90, 0.62), float3(1.0, 0.96, 0.80), saturate(starBright * 0.45 + twinkleBoost * 0.35));
        col += starCol * ((bethCore + bethCross + diagRays) * bethPulse + streakGlow * max(starBright, 0.40)) * horizonVis;
    }

    float vig = 1.0 - dot(uv - 0.5, uv - 0.5) * 0.42;
    col *= vig;
    col = pow(saturate(col), 1.0 / 2.2);
    return float4(col, 1.0);
}

)HLSL";

inline constexpr const char* scene3d_hlsl = R"HLSL(
cbuffer FrameUBO : register(b0) {
    column_major float4x4 viewProj;
    float4 cameraPos;
    float4 screenInfo;
    float4 lightPos[4];
    float4 lightColor[4];
    float4 starInfo;
    float4 starExtra;
};

cbuffer ObjPush : register(b1) {
    column_major float4x4 model;
    float4 params; // x = glint/emissive scale, y = isSnowflake
};

struct VSIn {
    float3 pos    : POSITION;
    float3 normal : NORMAL;
    float3 color  : COLOR;
    float3 mat    : TEXCOORD0;
};

struct VSOut {
    float4 pos      : SV_POSITION;
    float3 worldPos : TEXCOORD0;
    float3 normal   : TEXCOORD1;
    float3 color    : TEXCOORD2;
    float3 mat      : TEXCOORD3;
    float4 params   : TEXCOORD4;
};

VSOut VSMain(VSIn inp) {
    VSOut o;
    float4 wp = mul(model, float4(inp.pos, 1.0));
    o.worldPos = wp.xyz;
    o.normal   = normalize(mul((float3x3)model, inp.normal));
    o.color    = inp.color;
    o.mat      = inp.mat;
    o.params   = params;
    o.pos      = mul(viewProj, wp);
    return o;
}

static const float PI = 3.14159265359;

float3 sampleFestiveEnv(float3 R, float roughness) {
    float up = saturate(R.y * 0.5 + 0.5);
    float3 env = lerp(float3(0.08, 0.06, 0.12), float3(0.09, 0.15, 0.30), up);
    float horiz = exp(-abs(R.y) * 4.5);
    env += float3(0.65, 0.45, 0.18) * horiz * 0.65;
    float specSpot1 = pow(max(dot(R, normalize(float3( 0.55, 0.62,  0.56))), 0.0), lerp(36.0, 4.0, roughness));
    float specSpot2 = pow(max(dot(R, normalize(float3(-0.60, 0.45,  0.65))), 0.0), lerp(24.0, 4.0, roughness));
    float specSpot3 = pow(max(dot(R, normalize(float3( 0.00, 0.85, -0.52))), 0.0), lerp(18.0, 4.0, roughness));
    env += float3(1.0, 0.88, 0.62) * specSpot1 * 1.45;
    env += float3(0.58, 0.82, 1.0) * specSpot2 * 0.95;
    env += float3(1.0, 0.72, 0.35) * specSpot3 * 0.80;
    return env;
}

float3 acesToneMap(float3 x) {
    return saturate((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14));
}

float4 PSMain(VSOut inp, bool isFrontFace : SV_IsFrontFace) : SV_TARGET {
    float3 N = normalize(inp.normal);
    if (!isFrontFace) N = -N;
    float3 V = normalize(cameraPos.xyz - inp.worldPos);
    float NdotV = max(dot(N, V), 0.001);

    float3 albedo    = inp.color;
    float  metallic  = saturate(inp.mat.x);
    float  roughness = clamp(inp.mat.y, 0.06, 0.98);
    float  emissive  = inp.mat.z;
    bool   isSnow    = (inp.params.y > 0.5);

    float3 F0 = lerp(float3(0.04, 0.04, 0.04), albedo, metallic);
    float shininess = lerp(160.0, 6.0, roughness * roughness);

    float3 directLight = float3(0.0, 0.0, 0.0);
    [unroll]
    for (int i = 0; i < 4; ++i) {
        float3 toLight = lightPos[i].xyz - inp.worldPos;
        float  dist    = length(toLight);
        float3 L       = toLight / max(dist, 0.0001);
        float  radius  = max(lightColor[i].w, 1.0);
        float  atten   = saturate(1.0 - (dist / radius));
        atten = atten * atten * lightPos[i].w;

        float NdotL    = max(dot(N, L), 0.0);
        float wrap     = isSnow ? 0.35 : 0.12;
        float diffTerm = max((dot(N, L) + wrap) / (1.0 + wrap), 0.0);

        float3 H = normalize(L + V);
        float NdotH = max(dot(N, H), 0.0);
        float VdotH = max(dot(V, H), 0.0);
        float3 F = F0 + (1.0 - F0) * pow(1.0 - VdotH, 5.0);

        float normSpec = (shininess + 8.0) / (8.0 * PI);
        float3 specular = F * normSpec * pow(NdotH, shininess) * (isSnow ? 1.55 : 1.0);
        float3 kD = (1.0 - F) * (1.0 - metallic);
        float3 diffuse = kD * albedo / PI;

        directLight += (diffuse * diffTerm + specular * max(NdotL, isSnow ? 0.25 : 0.0))
                     * lightColor[i].rgb * atten;
    }

    float3 R = reflect(-V, N);
    float3 envSpec = sampleFestiveEnv(R, roughness);
    float3 F_env = F0 + (max(float3(1.0 - roughness, 1.0 - roughness, 1.0 - roughness), F0) - F0) * pow(1.0 - NdotV, 5.0);

    float3 hemiAmb = lerp(float3(0.11, 0.09, 0.14), float3(0.24, 0.28, 0.42), N.y * 0.5 + 0.5);
    float3 ambient = (1.0 - metallic) * albedo * hemiAmb * 0.92
                   + F_env * envSpec * lerp(1.05, 0.30, roughness);

    float3 color = ambient + directLight;

    if (isSnow) {
        float fresnel = pow(1.0 - NdotV, 2.4);
        float glint = pow(max(dot(R, normalize(float3(0.4, 0.6, 0.7))), 0.0), 28.0);
        color += float3(0.62, 0.88, 1.00) * fresnel * 0.78 * inp.params.x;
        color += float3(1.00, 0.98, 0.94) * glint * 0.85 * inp.params.x;
    }

    if (inp.params.z > 0.5) {
        float time = cameraPos.w;
        float facetSpark = pow(max(dot(N, normalize(float3(sin(time * 3.1), 0.75, cos(time * 2.7)))), 0.0), 10.0);
        float rimSpark   = pow(1.0 - NdotV, 2.0);
        color += float3(1.00, 0.96, 0.78) * (0.35 + 1.15 * facetSpark + 0.65 * rimSpark) * inp.params.x;
    }

    if (emissive > 0.001) {
        color += albedo * emissive * inp.params.x;
    }

    float camDist = length(cameraPos.xyz - inp.worldPos);
    float fog = clamp((camDist - 9.5) / 14.0, 0.0, 0.72);
    color = lerp(color, float3(0.03, 0.055, 0.14), fog);

    color = acesToneMap(color);
    color = pow(color, 1.0 / 2.2);
    return float4(color, 1.0);
}

)HLSL";

inline constexpr const char* scroller2d_hlsl = R"HLSL(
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

)HLSL";

} // namespace xmas::hlsl
