#version 330 core
#include "common.glsl"
// toon shading: directional light + shadow map + one point light (fire), both cut into flat bands
in GS_OUT { vec3 pos; vec3 normal; vec3 color; vec2 uv; float outline; float glow; } fs_in;
out vec4 FragColor;

uniform int texMode;            // 0: vertex colour, 1: texture, 2: transparent decal (faces)
uniform sampler2D tex;
uniform sampler2DShadow shadowMap;
uniform mat4 lightVP;
uniform vec3 lightDir, lightColor, ambSky, ambGround;
uniform vec3 pointPos, pointColor;
uniform float pointRadius;
uniform vec3 tint, emissive, fogColor;
uniform float fogNear, fogFar;
uniform float soot, shine, eyeGlow;

float shadow(vec3 p, vec3 n) {
    vec4 q = lightVP * vec4(p + n * 0.02, 1.0);
    vec3 s = q.xyz / q.w * 0.5 + 0.5;
    if (any(lessThan(s, vec3(0.0))) || any(greaterThan(s, vec3(1.0)))) return 1.0;
    float r = 0.0; vec2 px = 1.0 / vec2(textureSize(shadowMap, 0));
    for (int x = -1; x <= 1; x++) for (int y = -1; y <= 1; y++)
        r += texture(shadowMap, vec3(s.xy + vec2(x, y) * px, s.z - 0.0015));
    return smoothstep(0.35, 0.65, r / 9.0);
}

void main() {
    float dist = distance(viewPos, fs_in.pos);
    float fog = smoothstep(fogNear, fogFar, dist);
    if (fs_in.outline > 0.5) { FragColor = vec4(mix(vec3(0.07, 0.05, 0.08), fogColor, fog), 1.0); return; }

    vec3 albedo = fs_in.color; float eye = 0.0;
    if (texMode > 0) {
        vec4 t = texture(tex, fs_in.uv);
        if (texMode == 2 && t.a < 0.35) discard;
        albedo = t.rgb;
        if (texMode == 2) { albedo = t.rgb; eye = eyeGlow * step(0.62, t.r - t.b) * step(0.3, t.g); }
    }
    albedo *= tint;
    vec3 N = normalize(fs_in.normal), V = normalize(viewPos - fs_in.pos), L = -lightDir;
    if (soot > 0.0 && texMode != 2) {
        float k = fbm((fs_in.pos.xy + fs_in.pos.zy * vec2(0.8, -0.65)) * (soot > 0.7 ? 13.0 : 4.5));
        albedo = mix(albedo, vec3(0.22, 0.19, 0.19), soot * smoothstep(soot > 0.7 ? 0.42 : 0.36, soot > 0.7 ? 0.56 : 0.72, k));
    }
    float ndl = dot(N, L);
    float lit = smoothstep(-0.02, 0.05, ndl) * shadow(fs_in.pos, N);
    float hi = lit * smoothstep(0.55, 0.60, ndl);
    vec3 c = albedo * (mix(ambGround, ambSky, N.y * 0.5 + 0.5) + lightColor * (0.80 * lit + 0.20 * hi));

    vec3 pl = pointPos - fs_in.pos; float d = length(pl);
    float k = clamp(1.0 - d / max(pointRadius, 1e-3), 0.0, 1.0);
    c += albedo * pointColor * k * (0.25 + 0.75 * smoothstep(0.0, 0.08, dot(N, pl / max(d, 1e-3))));

    if (texMode != 2) {
        vec3 H = normalize(L + V);
        c += shine * lightColor * lit * smoothstep(0.93, 0.95, dot(N, H));
        c += shine * 0.35 * smoothstep(0.62, 0.70, 1.0 - max(dot(N, V), 0.0)) * ambSky;      // rim
    }
    c += emissive * albedo + fs_in.glow * fs_in.color + eye * albedo * 1.3;
    FragColor = vec4(mix(c, fogColor, fog), 1.0);
}
