#version 450

layout(set = 0, binding = 0) uniform FrameUBO {
    mat4 viewProj;
    vec4 cameraPos;
    vec4 screenInfo;
    vec4 lightPos[4];
    vec4 lightColor[4];
    vec4 starInfo;
    vec4 starExtra;
} ubo;

layout(location = 0) in vec3 vWorldPos;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec3 vColor;
layout(location = 3) in vec3 vMat; // x = metallic, y = roughness, z = emissive
layout(location = 4) in vec4 vParams;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

// Procedural winter festive reflection environment so polished 24k Gold & Ice Crystals gleam!
vec3 sampleFestiveEnv(vec3 R, float roughness) {
    float up = clamp(R.y * 0.5 + 0.5, 0.0, 1.0);
    vec3 env = mix(vec3(0.08, 0.06, 0.12), vec3(0.09, 0.15, 0.30), up);
    // Warm golden horizon band & festive sparkle spots reflected in metallic gold
    float horiz = exp(-abs(R.y) * 4.5);
    env += vec3(0.65, 0.45, 0.18) * horiz * 0.65;
    float specSpot1 = pow(max(dot(R, normalize(vec3( 0.55, 0.62,  0.56))), 0.0), mix(36.0, 4.0, roughness));
    float specSpot2 = pow(max(dot(R, normalize(vec3(-0.60, 0.45,  0.65))), 0.0), mix(24.0, 4.0, roughness));
    float specSpot3 = pow(max(dot(R, normalize(vec3( 0.00, 0.85, -0.52))), 0.0), mix(18.0, 4.0, roughness));
    env += vec3(1.0, 0.88, 0.62) * specSpot1 * 1.45;
    env += vec3(0.58, 0.82, 1.0) * specSpot2 * 0.95;
    env += vec3(1.0, 0.72, 0.35) * specSpot3 * 0.80;
    return env;
}

vec3 acesToneMap(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 V = normalize(ubo.cameraPos.xyz - vWorldPos);
    float NdotV = max(dot(N, V), 0.001);

    vec3  albedo    = vColor;
    float metallic  = clamp(vMat.x, 0.0, 1.0);
    float roughness = clamp(vMat.y, 0.06, 0.98);
    float emissive  = vMat.z;
    bool  isSnow    = (vParams.y > 0.5);

    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    float shininess = mix(160.0, 6.0, roughness * roughness);

    vec3 directLight = vec3(0.0);
    for (int i = 0; i < 4; ++i) {
        vec3  toLight = ubo.lightPos[i].xyz - vWorldPos;
        float dist    = length(toLight);
        vec3  L       = toLight / max(dist, 0.0001);
        float radius  = max(ubo.lightColor[i].w, 1.0);
        float atten   = clamp(1.0 - (dist / radius), 0.0, 1.0);
        atten = atten * atten * ubo.lightPos[i].w;

        float NdotL = max(dot(N, L), 0.0);
        // Subtle wrapped diffuse for snow crystals & velvet so nothing turns harsh pitch-black
        float wrap = isSnow ? 0.35 : 0.12;
        float diffTerm = max((dot(N, L) + wrap) / (1.0 + wrap), 0.0);

        vec3 H = normalize(L + V);
        float NdotH = max(dot(N, H), 0.0);
        float VdotH = max(dot(V, H), 0.0);
        vec3 F = F0 + (1.0 - F0) * pow(1.0 - VdotH, 5.0);

        float normSpec = (shininess + 8.0) / (8.0 * PI);
        vec3 specular = F * normSpec * pow(NdotH, shininess) * (isSnow ? 1.55 : 1.0);
        vec3 kD = (1.0 - F) * (1.0 - metallic);
        vec3 diffuse = kD * albedo / PI;

        directLight += (diffuse * diffTerm + specular * max(NdotL, isSnow ? 0.25 : 0.0))
                     * ubo.lightColor[i].rgb * atten;
    }

    // Hemisphere ambient + procedural festive environment reflection
    vec3 R = reflect(-V, N);
    vec3 envSpec = sampleFestiveEnv(R, roughness);
    vec3 F_env = F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(1.0 - NdotV, 5.0);

    vec3 hemiAmb = mix(vec3(0.11, 0.09, 0.14), vec3(0.24, 0.28, 0.42), N.y * 0.5 + 0.5);
    vec3 ambient = (1.0 - metallic) * albedo * hemiAmb * 0.92
                 + F_env * envSpec * mix(1.05, 0.30, roughness);

    vec3 color = ambient + directLight;

    // Special crystalline diamond-ice Fresnel & facet glint for 3D Snowflakes!
    if (isSnow) {
        float fresnel = pow(1.0 - NdotV, 2.4);
        float glint = pow(max(dot(R, normalize(vec3(0.4, 0.6, 0.7))), 0.0), 28.0);
        color += vec3(0.62, 0.88, 1.00) * fresnel * 0.78 * vParams.x;
        color += vec3(1.00, 0.98, 0.94) * glint * 0.85 * vParams.x;
    }

    // Special dazzling twinkle shimmer for the Golden Star & Sparkles atop the carousel!
    if (vParams.z > 0.5) {
        float time = ubo.cameraPos.w;
        float facetSpark = pow(max(dot(N, normalize(vec3(sin(time * 3.1), 0.75, cos(time * 2.7)))), 0.0), 10.0);
        float rimSpark   = pow(1.0 - NdotV, 2.0);
        color += vec3(1.00, 0.96, 0.78) * (0.35 + 1.15 * facetSpark + 0.65 * rimSpark) * vParams.x;
    }

    // Self-emissive glow (fairy light bulbs, Bethlehem star finial, Rudolph's red nose!)
    if (emissive > 0.001) {
        color += albedo * emissive * vParams.x;
    }

    // Gentle winter depth fog blending distant snowflakes into the starry night
    float camDist = length(ubo.cameraPos.xyz - vWorldPos);
    float fog = clamp((camDist - 9.5) / 14.0, 0.0, 0.72);
    color = mix(color, vec3(0.03, 0.055, 0.14), fog);

    // ACES filmic tone-mapping + gamma
    color = acesToneMap(color);
    color = pow(color, vec3(1.0 / 2.2));
    outColor = vec4(color, 1.0);
}
