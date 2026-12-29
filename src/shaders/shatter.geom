#version 330 core
#include "common.glsl"
// GS 3: the wall breaks. A wall is only a flat grid of triangles; this shader extrudes each triangle to a prism
// (1 triangle -> 8 triangles), throws the prisms away from the impact and lets them fall on the floor.
layout (triangles) in;
layout (triangle_strip, max_vertices = 18) out;
#include "solid.glsl"

uniform float tau;              // seconds since the impact (< 0: not yet)
uniform vec3 impact;            // where the missile hits
uniform vec3 blastDir;          // direction of the missile
uniform float blastR;           // radius of the hole
uniform vec3 thick;             // thickness vector of the wall
uniform float floorY;

void main() {
    vec3 c = (gs_in[0].pos + gs_in[1].pos + gs_in[2].pos) / 3.0 + thick * 0.5;
    vec3 h = hash3(float(gl_PrimitiveIDIn) * 1.37 + 3.0);
    float d = distance(c, impact);
    bool broken = tau > 0.0 && d < blastR * (0.82 + 0.36 * h.x);
    float t = broken ? max(tau - d * 0.035, 0.0) : 0.0;

    // ballistic motion with an analytic landing time, so any moment can be rendered directly
    vec3 rad = normalize(c - impact + vec3(1e-4));
    vec3 v = blastDir * mix(9.0, 2.5, clamp(d / blastR, 0.0, 1.0)) * (0.45 + 0.8 * h.y) + rad * (1.2 + 2.2 * h.z) + vec3(0, 1.6 * h.x, 0);
    float drop = max(c.y - floorY - 0.05, 0.0);
    float land = (v.y + sqrt(max(v.y * v.y + 19.6 * drop, 0.0))) / 9.8;
    float ta = min(t, land);
    vec3 o = c + v * ta + vec3(0, -4.9 * ta * ta, 0);
    o.xz += v.xz * 0.12 * (1.0 - exp(-4.0 * max(t - land, 0.0)));       // short slide on the floor
    if (broken && t > 0.0) o.y = max(o.y, floorY + 0.03);
    mat3 R = broken ? rotAxis(normalize(h - 0.5), ta * (4.0 + 9.0 * h.z)) : mat3(1.0);

    vec3 A[3], B[3];
    for (int i = 0; i < 3; i++) {
        A[i] = o + R * (gs_in[i].pos - c);
        B[i] = o + R * (gs_in[i].pos + thick - c);
    }
    vec3 n = normalize(cross(A[1] - A[0], A[2] - A[0]));
    vec3 inside = vec3(0.62, 0.52, 0.45);       // brick / concrete colour of the new faces
    for (int i = 0; i < 3; i++) put(A[i], n, gs_in[i].color, gs_in[i].uv, 0.0, 0.0);
    EndPrimitive();
    for (int i = 2; i >= 0; i--) put(B[i], -n, gs_in[i].color, gs_in[i].uv, 0.0, 0.0);
    EndPrimitive();
    if (tau <= 0.0) return;                     // an intact wall does not need the side faces
    for (int i = 0; i < 3; i++) {
        int j = (i + 1) % 3;
        vec3 sn = normalize(cross(B[i] - A[i], A[j] - A[i]));
        put(A[i], sn, inside, vec2(0), 0.0, 0.0); put(B[i], sn, inside, vec2(0), 0.0, 0.0);
        put(A[j], sn, inside, vec2(0), 0.0, 0.0); put(B[j], sn, inside, vec2(0), 0.0, 0.0);
        EndPrimitive();
    }
}
