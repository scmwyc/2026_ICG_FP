#version 330 core
#include "common.glsl"
// Every solid object. The position is kept in WORLD space, the geometry shaders project it at the end,
// so that they can move / create vertices in metres instead of in clip space.
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aSmooth;      // smooth normal, direction in which the outline is pushed out
layout (location = 3) in vec3 aColor;
layout (location = 4) in vec2 aUV;

uniform mat4 model;
uniform mat3 normalMat;
uniform vec3 sway;          // wind on hair: the tips (aUV.x = 1) move, the roots (0) do not
uniform float waveAmp;      // wind on the exam paper
uniform bool heldAtSide;    // the hand holds the left edge (aUV.x = 0) instead of the bottom

out VS_OUT {
    vec3 pos;
    vec3 normal;
    vec3 smoothN;
    vec3 color;
    vec2 uv;
} vs_out;

void main() {
    vec3 p = aPos;
    if (waveAmp > 0.0 && heldAtSide) {
        float w = pow(aUV.x, 1.4);          // the free side flutters and hangs down a little
        p.z += waveAmp * w * (sin(aUV.x * 6.0 - time * 17.0 + aUV.y * 2.0) + 0.4 * sin(aUV.y * 8.0 + time * 23.0));
        p.y -= 0.045 * aUV.x * aUV.x;
    } else if (waveAmp > 0.0) {
        float w = pow(aUV.y, 1.5);          // the bottom is held by the hands
        p.z += waveAmp * w * (sin(aUV.y * 7.0 - time * 17.0 + aUV.x * 2.0) + 0.5 * sin(aUV.x * 9.0 + time * 23.0));
    }
    vec4 w = model * vec4(p, 1.0);
    if (dot(sway, sway) > 0.0) {
        float k = aUV.x * aUV.x;
        float f = sin(time * 13.0 + aPos.x * 9.0 + aPos.y * 7.0);
        w.xyz += sway * k * (1.0 + 0.35 * f) + vec3(0, 1, 0) * length(sway) * k * 0.25 * f;
    }
    vs_out.pos = w.xyz;
    vs_out.normal = normalize(normalMat * aNormal);
    vs_out.smoothN = dot(aSmooth, aSmooth) > 0.0 ? normalize(normalMat * aSmooth) : vec3(0.0);
    vs_out.color = aColor;
    vs_out.uv = aUV;
    gl_Position = viewProj * w;             // only used by the shadow pass (no geometry shader there)
}
