#version 330 core
#include "common.glsl"
// GS 4: burning aura. Each selected triangle of the body grows one flame tongue (1 triangle -> strip of 10 vertices)
layout (triangles) in;
layout (triangle_strip, max_vertices = 12) out;

in VS_OUT { vec3 pos; vec3 normal; vec3 smoothN; vec3 color; vec2 uv; } gs_in[];
out vec2 fUV;
out float fHeat;

uniform float flameLen;         // metres
uniform float flameWidth;
uniform float flameDensity;     // fraction of the triangles that burn
uniform vec3 flameDir;          // where the flames go (up, or backwards for the engine)

void main() {
    float id = float(gl_PrimitiveIDIn);
    float cycle = time * (2.2 + hash1(id) * 1.6) + hash1(id + 5.0);
    float life = fract(cycle);
    vec3 h = hash3(id * 1.7 + floor(cycle) * 13.1);     // a new random tongue in each cycle
    if (h.x > flameDensity) return;

    vec3 base = (gs_in[0].pos + gs_in[1].pos + gs_in[2].pos) / 3.0;
    vec3 n = normalize(gs_in[0].normal + gs_in[1].normal + gs_in[2].normal);
    vec3 dir = normalize(flameDir + n * 0.45);
    vec3 view = normalize(viewPos - base);
    vec3 side = normalize(cross(dir, view) + vec3(1e-5));
    float len = flameLen * (0.5 + 0.9 * h.y) * sin(life * 3.14159);
    base += dir * life * flameLen * 0.35 + n * 0.02;
    float w = flameWidth * (0.6 + 0.8 * h.z);

    const int SEG = 5;
    for (int i = 0; i <= SEG; i++) {
        float s = float(i) / float(SEG);
        float bend = sin(s * 5.0 - time * 14.0 + id) * 0.18 * s * len;
        vec3 p = base + dir * len * s + side * bend;
        float ww = w * (s < 0.25 ? 0.7 + 1.2 * s : pow(max(1.0 - s, 0.0), 0.8) * 1.24);
        fHeat = 1.0 - life * 0.5;
        fUV = vec2(-1.0, s); gl_Position = viewProj * vec4(p - side * ww, 1.0); EmitVertex();
        fUV = vec2( 1.0, s); gl_Position = viewProj * vec4(p + side * ww, 1.0); EmitVertex();
    }
    EndPrimitive();
}
