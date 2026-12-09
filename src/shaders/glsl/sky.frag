#version 450

layout(set = 0, binding = 0) uniform FrameUBO {
    mat4 viewProj;
    vec4 cameraPos;   // xyz = eye, w = time
    vec4 screenInfo;  // x = w, y = h, z = aspect, w = goa
    vec4 lightPos[4];
    vec4 lightColor[4];
    vec4 starInfo;    // x = brightness, y = posOffX, z = posOffY, w = twinkleBoost
    vec4 starExtra;   // x = streakTailLen, y = streakDirX, z = streakDirY, w = heavensBoost
} ubo;

layout(location = 0) in vec2 vUV;
layout(location = 0) out vec4 outColor;

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

void main() {
    float time   = ubo.cameraPos.w;
    float aspect = ubo.screenInfo.z;
    float goa    = ubo.screenInfo.w; // 0 during chiptune, ~0.8..1.1 pulsing during Goa Trance!
    vec2 uv = vUV;
    vec2 p = (uv - 0.5) * vec2(aspect, 1.0);

    // Deep rich velvet Christmas midnight-blue gradient
    vec3 skyBottom = vec3(0.014, 0.028, 0.088);
    vec3 skyMid    = vec3(0.005, 0.012, 0.048);
    vec3 skyTop    = vec3(0.002, 0.004, 0.018);
    vec3 col = mix(skyBottom, skyMid, smoothstep(0.0, 0.52, uv.y));
    col = mix(col, skyTop, smoothstep(0.45, 1.0, uv.y));

    // Christmas Aurora / Northern Lights -> lively Goa Trance ribbons pulsing to the beat!
    float aSpeed = 1.0 + goa * 2.2;
    float wave1 = sin(p.x * 2.8 + time * 0.35 * aSpeed) * 0.10 + sin(p.x * 5.7 - time * 0.25 * aSpeed) * 0.04;
    float band1 = exp(-pow((uv.y - (0.78 + wave1)) * 8.5, 2.0));
    float wave2 = cos(p.x * 2.1 - time * 0.28 * aSpeed) * 0.08 + sin(p.x * 4.3 + time * 0.42 * aSpeed) * 0.03;
    float band2 = exp(-pow((uv.y - (0.68 + wave2)) * 7.0, 2.0));
    float shimmer = 0.72 + 0.28 * sin(p.x * 9.0 + time * (1.1 + goa * 3.5));
    vec3 aurCol1 = mix(vec3(0.015, 0.115, 0.105), vec3(0.02, 0.24, 0.22), clamp(goa, 0.0, 1.0));
    vec3 aurCol2 = mix(vec3(0.065, 0.035, 0.130), vec3(0.24, 0.05, 0.28), clamp(goa, 0.0, 1.0));
    col += aurCol1 * band1 * shimmer * (0.60 + 0.55 * goa);
    col += aurCol2 * band2 * (0.42 + 0.55 * goa);

    // Warm golden festive halo glowing gently behind the central golden carousel!
    vec2 centerOff = p - vec2(0.0, 0.04);
    float radialGlow = exp(-dot(centerOff, centerOff) * 3.8);
    col += vec3(0.16, 0.085, 0.018) * radialGlow * (0.72 + 0.08 * sin(time * 2.2) + 0.38 * goa);

    // Distant snowy pine silhouette hills near the horizon (above scroller ribbon)
    float hill1 = 0.20 + 0.045 * sin(p.x * 2.6 + 0.4) + 0.02 * sin(p.x * 7.5);
    float hillMask = smoothstep(hill1 + 0.015, hill1 - 0.005, uv.y);
    vec3 hillCol = vec3(0.007, 0.014, 0.038) + vec3(0.025, 0.018, 0.008) * radialGlow;
    col = mix(col, hillCol, hillMask * 0.90);

    // Multi-layer twinkling winter starfield (above the hills)
    float heavensBoost = ubo.starExtra.w;
    if (uv.y > hill1 - 0.02) {
        float starMask = smoothstep(hill1 - 0.01, hill1 + 0.08, uv.y);
        for (int layer = 0; layer < 2; ++layer) {
            float scale = (layer == 0) ? 58.0 : 105.0;
            vec2 gv = p * scale + vec2(float(layer) * 19.3, float(layer) * 7.1);
            vec2 id = floor(gv);
            vec2 f  = fract(gv) - 0.5;
            float rnd = hash21(id + float(layer) * 31.7);
            if (rnd > 0.84) {
                vec2 jitter = (vec2(hash21(id * 1.7), hash21(id * 2.3)) - 0.5) * 0.65;
                float d = length(f - jitter);
                float twinkle = 0.55 + 0.45 * sin(time * (2.2 + rnd * 4.5) + rnd * 62.8);
                float star = smoothstep(0.11, 0.01, d) * twinkle;
                // Tiny cross-sparkle on brightest stars
                if (rnd > 0.965) {
                    vec2 q = abs(f - jitter);
                    float crossGlow = exp(-q.x * 42.0) * exp(-q.y * 8.0) + exp(-q.y * 42.0) * exp(-q.x * 8.0);
                    star += crossGlow * (0.45 + 0.45 * heavensBoost) * twinkle;
                }
                vec3 starTint = mix(vec3(0.80, 0.90, 1.0), vec3(1.0, 0.92, 0.72), fract(rnd * 13.7));
                col += starTint * star * starMask * ((layer == 0) ? 0.95 : 0.65) * (1.0 + 0.65 * heavensBoost);
            }
        }
    }

    // Story-synchronized Star of Bethlehem gleaming in the upper-right sky
    // (dims, streaks down behind the old forest, disappears, rises back up & shines brighter than ever!)
    float starBright = ubo.starInfo.x;
    if (starBright > 0.001) {
        vec2 starPos = vec2(0.56 * aspect * 0.5, 0.34) + ubo.starInfo.yz;
        vec2 sp = p - starPos;
        float sd = length(sp);

        float twinkleBoost = ubo.starInfo.w;
        float extraBright  = max(starBright - 1.0, 0.0);
        // Keep core crisp like a real gleaming diamond star; expand soft golden halo & needle-sharp rays!
        float haloExpand   = 1.0 + extraBright * 0.42 + twinkleBoost * 0.35;
        float rayLenExpand = 1.0 + extraBright * 0.65 + twinkleBoost * 0.85;
        float coreAmp      = min(starBright, 1.35);
        float bethCore     = exp(-sd * 30.0) * 0.85 * coreAmp
                           + exp(-sd * (8.0 / haloExpand)) * (0.20 + 0.14 * extraBright) * min(starBright, 1.65);
        float bethCross    = (exp(-abs(sp.x) * 92.0) * exp(-abs(sp.y) * (10.5 / rayLenExpand))
                            + exp(-abs(sp.y) * 92.0) * exp(-abs(sp.x) * (10.5 / rayLenExpand)))
                           * 0.55 * min(starBright, 1.75);

        // Diagonal 8-point diamond sparkle rays during radiant climax & "one final twinkle"!
        float diagRays = 0.0;
        if (twinkleBoost > 0.01 || starBright > 1.10) {
            vec2 dp = vec2(sp.x + sp.y, sp.x - sp.y) * 0.70710678;
            float rayAmp = max(twinkleBoost * 0.95, (starBright - 1.10) * 0.65);
            diagRays = (exp(-abs(dp.x) * 84.0) * exp(-abs(dp.y) * (12.0 / rayLenExpand))
                      + exp(-abs(dp.y) * 84.0) * exp(-abs(dp.x) * (12.0 / rayLenExpand))) * 0.62 * rayAmp;
        }

        // Luminous shooting-star / rising-star golden trail along streakDir!
        float streakGlow = 0.0;
        float streakLen  = ubo.starExtra.x;
        if (streakLen > 0.002) {
            vec2 sDir = ubo.starExtra.yz;
            float along = dot(sp, sDir);
            float tClamped = clamp(along, 0.0, streakLen);
            float perp = length(sp - sDir * tClamped);
            float fade = pow(clamp(1.0 - tClamped / streakLen, 0.0, 1.0), 1.65);
            float widthK = mix(115.0, 46.0, tClamped / streakLen);
            streakGlow = exp(-perp * widthK) * fade * 1.25;
        }

        // Slight sad flicker when dimmed, lively shimmer when bright!
        float flickerFreq = (starBright < 0.5) ? 7.5 : 3.1;
        float flickerAmp  = (starBright < 0.5) ? 0.22 : 0.12;
        float bethPulse   = (1.0 - flickerAmp) + flickerAmp * sin(time * flickerFreq);
        float horizonVis  = smoothstep(hill1 - 0.05, hill1 + 0.04, uv.y);

        vec3 starCol = mix(vec3(1.0, 0.90, 0.62), vec3(1.0, 0.96, 0.80), clamp(starBright * 0.45 + twinkleBoost * 0.35, 0.0, 1.0));
        col += starCol * ((bethCore + bethCross + diagRays) * bethPulse + streakGlow * max(starBright, 0.40)) * horizonVis;
    }

    // Gentle edge vignette
    float vig = 1.0 - dot(uv - 0.5, uv - 0.5) * 0.42;
    col *= vig;

    // Gamma encode (swapchain is UNORM)
    col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2));
    outColor = vec4(col, 1.0);
}
