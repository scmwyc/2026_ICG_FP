#version 330 core
#include "common.glsl"
// GS 6: sparks and speed lines. One point + direction -> one long thin diamond facing the camera
layout (points) in;
layout (triangle_strip, max_vertices = 4) out;
in VS_PT { vec3 pos; float size; vec3 dir; float param; vec4 color; } gs_in[];
out vec4 fColor;
out float fSide;

void main() {
    vec3 a = gs_in[0].pos, b = a - gs_in[0].dir, m = mix(a, b, 0.25);
    vec3 side = normalize(cross(gs_in[0].dir, viewPos - m) + vec3(1e-6)) * gs_in[0].size;
    fColor = gs_in[0].color; fSide = 0.0;
    gl_Position = viewProj * vec4(a, 1.0); EmitVertex();
    fSide = -1.0; gl_Position = viewProj * vec4(m - side, 1.0); EmitVertex();
    fSide = 1.0; gl_Position = viewProj * vec4(m + side, 1.0); EmitVertex();
    fSide = 0.0; fColor.a = 0.0; gl_Position = viewProj * vec4(b, 1.0); EmitVertex();
    EndPrimitive();
}
