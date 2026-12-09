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

layout(set = 0, binding = 1) uniform sampler2D fontAtlas;

layout(push_constant) uniform Push2D {
    vec4 mode; // x > 0.5 => sample fontAtlas, else untextured UI ribbon
} pc;

layout(location = 0) in vec2 vUV;
layout(location = 1) in vec4 vColor;
layout(location = 2) in vec2 vNDC;

layout(location = 0) out vec4 outColor;

void main() {
    if (pc.mode.x > 0.5) {
        vec4 tex = texture(fontAtlas, vUV);
        if (tex.a < 0.02) discard;
        // Subtle traveling festive gold-ice shimmer across the snowy letters!
        float time = ubo.cameraPos.w;
        float sweep = exp(-pow(sin(vNDC.x * 2.5 - time * 1.4), 2.0) * 18.0);
        vec3 col = tex.rgb * vColor.rgb + vec3(0.18, 0.16, 0.10) * sweep * tex.a;
        outColor = vec4(clamp(col, 0.0, 1.0), tex.a * vColor.a);
    } else {
        outColor = vColor;
    }
}
