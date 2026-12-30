#version 330 core
#include "common.glsl"
in vec2 uv;
uniform mat4 invVP;
uniform vec3 sunDir;
uniform float dark;         // 1: the light goes out
uniform float rage;         // 0: windy afternoon, 1: the sky turns blood red
out vec4 FragColor;

void main() {
    vec4 q = invVP * vec4(uv * 2.0 - 1.0, 1.0, 1.0);
    vec3 d = normalize(q.xyz / q.w - viewPos);
    float h = clamp(d.y, -0.2, 1.0);
    vec3 top = mix(vec3(0.20, 0.47, 0.80), vec3(0.10, 0.05, 0.13), rage);
    vec3 mid = mix(vec3(0.62, 0.83, 0.94), vec3(0.40, 0.09, 0.16), rage);
    vec3 low = mix(vec3(1.00, 0.87, 0.66), vec3(0.96, 0.40, 0.16), rage);
    vec3 c = mix(low, mid, smoothstep(-0.05, 0.22, h));
    c = mix(c, top, smoothstep(0.18, 0.85, h));
    float s = dot(d, -sunDir);
    c += vec3(1.0, 0.75, 0.4) * (0.9 * smoothstep(0.9975, 0.9982, s) + 0.22 * pow(max(s, 0.0), 24.0)) * (1.0 - 0.5 * rage);
    // flat clouds, blown sideways
    vec2 p = d.xz / max(d.y + 0.13, 0.03) * 0.9 + vec2(time * (0.35 + rage), time * 0.05);
    float n = fbm(p * vec2(0.8, 1.7));
    float m = smoothstep(0.02, 0.12, d.y);
    vec3 cl = mix(vec3(1.0, 0.98, 0.94), vec3(0.30, 0.09, 0.15), rage), cs = mix(vec3(0.80, 0.86, 0.93), vec3(0.18, 0.05, 0.11), rage);
    c = mix(c, cs, m * smoothstep(0.50, 0.53, n));
    c = mix(c, cl, m * smoothstep(0.56, 0.59, n));
    c = mix(c, vec3(0.13, 0.08, 0.18) * (0.6 + 0.8 * dot(c, vec3(0.333))), dark);
    FragColor = vec4(c, 1.0);
}
