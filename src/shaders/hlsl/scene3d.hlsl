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
