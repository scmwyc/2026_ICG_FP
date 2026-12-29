#version 330 core
#include "common.glsl"
// GS 2: transformation. Every triangle leaves the surface, becomes a small glowing tetrahedron
// (3 new side faces) and whirls around the body. morphP = 0: original mesh, 1: everything has flown away.
// The student is drawn with morphP 0 -> 1 while the missile is drawn with morphP 1 -> 0.
layout (triangles) in;
layout (triangle_strip, max_vertices = 12) out;
#include "solid.glsl"

uniform float morphP;
uniform vec3 morphCenter;       // the axis of the whirl passes through this point
uniform float seed;

void main() {
    vec3 c = (gs_in[0].pos + gs_in[1].pos + gs_in[2].pos) / 3.0;
    vec3 h = hash3(float(gl_PrimitiveIDIn) + seed);
    // stagger: from the feet to the head, plus some randomness
    float order = 0.55 * clamp((c.y - morphCenter.y) / 1.6, 0.0, 1.0) + 0.25 * h.x;
    float p = clamp(morphP * 1.8 - order, 0.0, 1.0);
    if (p <= 0.0) { emitToon(); return; }
    if (p >= 1.0) return;

    vec3 a = gs_in[0].pos - c, b = gs_in[1].pos - c, d = gs_in[2].pos - c;
    vec3 n = normalize(cross(b - a, d - a) + vec3(1e-9));
    float size = max(length(a), max(length(b), length(d)));

    // position of the piece: rotate around the vertical axis, move out, rise
    vec3 q = c - morphCenter;
    float ang = p * p * (5.0 + 3.0 * h.y);
    q.xz = mat2(cos(ang), sin(ang), -sin(ang), cos(ang)) * (q.xz * (1.0 + 2.2 * p) + normalize(q.xz + vec2(1e-4)) * 0.75 * p * (0.4 + h.z));
    q.y += sin(p * 3.14159) * 0.35 * (h.x - 0.3) + p * 0.35;
    vec3 o = morphCenter + q;

    // own rotation, pieces grow to an equal size then vanish
    mat3 R = rotAxis(normalize(h - 0.5), p * 14.0 * (0.4 + h.y));
    float s = mix(1.0, 0.035 / max(size, 1e-3), smoothstep(0.0, 0.35, p)) * (1.0 - smoothstep(0.65, 1.0, p));
    vec3 v[4];
    v[0] = o + R * a * s; v[1] = o + R * b * s; v[2] = o + R * d * s;
    v[3] = o - R * n * s * size * 1.1 * smoothstep(0.0, 0.3, p);       // the new 4th vertex
    vec3 col = mix((gs_in[0].color + gs_in[1].color + gs_in[2].color) / 3.0, vec3(1.0, 0.42, 0.08), smoothstep(0.05, 0.5, p));
    float glow = 1.6 * smoothstep(0.1, 0.6, p);
    int idx[12] = int[12](0, 1, 2, 0, 3, 1, 1, 3, 2, 2, 3, 0);
    for (int f = 0; f < 4; f++) {
        vec3 x = v[idx[f * 3]], y = v[idx[f * 3 + 1]], z = v[idx[f * 3 + 2]];
        vec3 fn = normalize(cross(y - x, z - x) + vec3(1e-9));
        put(x, fn, col, vec2(0), 0.0, glow); put(y, fn, col, vec2(0), 0.0, glow); put(z, fn, col, vec2(0), 0.0, glow);
        EndPrimitive();
    }
}
