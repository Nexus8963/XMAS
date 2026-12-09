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
