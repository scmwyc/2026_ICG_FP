#version 330 core
#include "common.glsl"
// the quad is shaded like a lumpy ball, in 3 flat tones (cartoon smoke, no blending or sorting needed)
in vec2 fUV; in vec4 fColor; in float fSeed; in vec3 fPos;
uniform vec3 camRight, camUp, lightDir, lightColor;
uniform vec3 ambSky;
uniform vec3 pointPos, pointColor;
uniform float pointRadius;
out vec4 FragColor;

void main() {
    float r = length(fUV);
    float n = fbm(fUV * 1.7 + fSeed * 13.0);
    float edge = 0.98 - 0.36 * n;
    if (r > edge) discard;
    if (fbm(fUV * 2.6 + fSeed * 31.0) + 0.25 * (1.0 - r) < fColor.a * 1.15) discard;     // dissolve
    float a = fSeed;
    vec3 R = camRight * cos(a) + camUp * sin(a), U = camUp * cos(a) - camRight * sin(a);
    vec3 F = cross(camRight, camUp);
    vec2 q = fUV / edge + (vec2(n, vnoise(fUV * 3.0 + fSeed)) - 0.5) * 0.5;
    vec3 N = normalize(R * q.x + U * q.y + F * sqrt(max(1.0 - dot(q, q), 0.05)));
    float l = dot(N, -lightDir);
    float band = 0.62 + 0.20 * step(-0.15, l) + 0.18 * step(0.40, l);
    vec3 c = fColor.rgb * (ambSky * 0.78 + lightColor * 0.82) * band;
    vec3 pl = pointPos - fPos; float d = length(pl);
    float k = clamp(1.0 - d / max(pointRadius, 1e-3), 0.0, 1.0) * (0.35 + 0.65 * step(0.1, dot(N, pl / max(d, 1e-3))));
    c += fColor.rgb * pointColor * k;
    FragColor = vec4(c, 1.0);
}
