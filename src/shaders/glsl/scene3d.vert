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

layout(push_constant) uniform PushObj {
    mat4 model;
    vec4 params; // x = glint/emissive scale, y = isSnowflake
} obj;

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec3 inColor;
layout(location = 3) in vec3 inMat; // metallic, roughness, emissive

layout(location = 0) out vec3 vWorldPos;
layout(location = 1) out vec3 vNormal;
layout(location = 2) out vec3 vColor;
layout(location = 3) out vec3 vMat;
layout(location = 4) out vec4 vParams;

void main() {
    vec4 wp = obj.model * vec4(inPos, 1.0);
    vWorldPos = wp.xyz;
    // Normal transform (works cleanly with uniform scaling & rotations)
    vNormal = normalize(mat3(obj.model) * inNormal);
    vColor  = inColor;
    vMat    = inMat;
    vParams = obj.params;
    gl_Position = ubo.viewProj * wp;
}
