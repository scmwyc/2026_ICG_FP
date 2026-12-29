#version 330 core
#include "common.glsl"
// GS 7: the wind of Hsinchu. One point -> a ribbon (32 vertices) that follows a curve with a loop at its end
layout (points) in;
layout (triangle_strip, max_vertices = 34) out;
in VS_PT { vec3 pos; float size; vec3 dir; float param; vec4 color; } gs_in[];
out vec4 fColor;
out float fSide;

vec3 path(float s) {
    vec3 d = gs_in[0].dir;
    float len = length(d);
    vec3 up = vec3(0, 1, 0), f = d / len;
    vec3 p = gs_in[0].pos + d * min(s, 0.72) + up * sin(s * 5.0 + gs_in[0].pos.x) * len * 0.035;
    if (s > 0.72) {                                             // curl up and close the loop
        float a = (s - 0.72) / 0.28 * 5.4, r = len * 0.075 * (1.0 - 0.45 * (s - 0.72) / 0.28);
        p += f * sin(a) * r + up * (len * 0.075 - cos(a) * r);
    }
    return p;
}

void main() {
    const int N = 16;
    float head = gs_in[0].param * 1.5;                          // the visible window moves along the curve
    for (int i = 0; i <= N; i++) {
        float k = float(i) / float(N);
        float s = clamp(head - 0.5 + 0.5 * k, 0.0, 1.0);
        vec3 p = path(s), q = path(min(s + 0.01, 1.01));
        vec3 side = normalize(cross(q - p, viewPos - p) + vec3(1e-6)) * gs_in[0].size * sin(k * 3.14159) * 1.9;
        fColor = vec4(gs_in[0].color.rgb, gs_in[0].color.a * k);
        fSide = -1.0; gl_Position = viewProj * vec4(p - side, 1.0); EmitVertex();
        fSide = 1.0; gl_Position = viewProj * vec4(p + side, 1.0); EmitVertex();
    }
    EndPrimitive();
}
