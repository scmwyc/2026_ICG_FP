#version 330 core
#include "common.glsl"
// GS 5: smoke. One point -> one quad that always faces the camera
layout (points) in;
layout (triangle_strip, max_vertices = 4) out;
in VS_PT { vec3 pos; float size; vec3 dir; float param; vec4 color; } gs_in[];
uniform vec3 camRight, camUp;
out vec2 fUV;
out vec4 fColor;        // a: how much of the puff has dissolved
out float fSeed;
out vec3 fPos;

void main() {
    float a = gs_in[0].param;
    float size = min(gs_in[0].size, 0.38 * distance(viewPos, gs_in[0].pos));     // a puff may never cover the whole screen
    vec3 r = camRight * cos(a) + camUp * sin(a), u = camUp * cos(a) - camRight * sin(a);
    for (int i = 0; i < 4; i++) {
        vec2 q = vec2(i & 1, i >> 1) * 2.0 - 1.0;
        fUV = q; fColor = gs_in[0].color; fSeed = a;
        fPos = gs_in[0].pos + (r * q.x + u * q.y) * size;
        gl_Position = viewProj * vec4(fPos, 1.0);
        EmitVertex();
    }
    EndPrimitive();
}
