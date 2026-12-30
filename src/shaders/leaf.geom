#version 330 core
#include "common.glsl"
// GS 8: leaves and exam papers in the wind. One point -> two quads that bend along the middle line
layout (points) in;
layout (triangle_strip, max_vertices = 8) out;
in VS_PT { vec3 pos; float size; vec3 dir; float param; vec4 color; } gs_in[];
out GS_OUT { vec3 pos; vec3 normal; vec3 color; vec2 uv; float outline; float glow; } gs_out;

void main() {
    float s = min(gs_in[0].size, 0.06 * distance(viewPos, gs_in[0].pos)), aspect = gs_in[0].color.a;
    // (the size limit: a sheet that flies past the lens may not cover the picture)
    vec3 e = gs_in[0].dir;          // euler angles of the tumbling sheet
    mat3 R = rotAxis(vec3(0, 1, 0), e.y) * rotAxis(vec3(1, 0, 0), e.x) * rotAxis(vec3(0, 0, 1), e.z);
    float bend = 0.75 * sin(gs_in[0].param);
    for (int k = -1; k <= 1; k += 2) {
        vec3 wing = R * vec3(float(k) * cos(bend), 0.0, sin(bend)) * s;
        vec3 l = R * vec3(0, 1, 0) * s * aspect;
        vec3 n = normalize(cross(wing, l));
        if (dot(n, viewPos - gs_in[0].pos) < 0.0) n = -n;
        for (int i = 0; i < 4; i++) {
            float x = float(i & 1), y = float(i >> 1) * 2.0 - 1.0;
            vec3 p = gs_in[0].pos + wing * x * (aspect > 1.45 ? 1.0 - 0.8 * step(0.0, y) : 1.0) + l * y;   // leaves are pointed
            gs_out.pos = p; gs_out.normal = n; gs_out.color = gs_in[0].color.rgb; gs_out.uv = vec2(0); gs_out.outline = 0.0; gs_out.glow = 0.0;
            gl_Position = viewProj * vec4(p, 1.0);
            EmitVertex();
        }
        EndPrimitive();
    }
}
