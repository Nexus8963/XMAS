#version 450

layout(location = 0) out vec2 vUV;

void main() {
    // Fullscreen triangle covering NDC [-1, 1] x [-1, 1] with +Y up
    vec2 pos[3] = vec2[](
        vec2(-1.0, -1.0),
        vec2( 3.0, -1.0),
        vec2(-1.0,  3.0)
    );
    vec2 p = pos[gl_VertexIndex];
    gl_Position = vec4(p, 0.9999, 1.0);
    // UV: (0,0) bottom-left, (1,1) top-right
    vUV = p * 0.5 + 0.5;
}
