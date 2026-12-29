// small helpers shared by several shaders
uniform mat4 viewProj;
uniform vec3 viewPos;
uniform float time;

float hash1(float n) { return fract(sin(n * 12.9898 + 4.1414) * 43758.5453); }
vec3 hash3(float n) { return vec3(hash1(n), hash1(n + 17.31), hash1(n + 71.77)); }
float hash2(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }

float vnoise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash2(i), hash2(i + vec2(1, 0)), f.x), mix(hash2(i + vec2(0, 1)), hash2(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) {
    float s = 0.0, a = 0.5;
    for (int i = 0; i < 4; i++) { s += a * vnoise(p); p = p * 2.03 + 7.1; a *= 0.5; }
    return s;
}

// rotation around a unit axis (Rodrigues)
mat3 rotAxis(vec3 a, float ang) {
    float c = cos(ang), s = sin(ang), k = 1.0 - c;
    return mat3(c + a.x * a.x * k, a.y * a.x * k + a.z * s, a.z * a.x * k - a.y * s,
                a.x * a.y * k - a.z * s, c + a.y * a.y * k, a.z * a.y * k + a.x * s,
                a.x * a.z * k + a.y * s, a.y * a.z * k - a.x * s, c + a.z * a.z * k);
}
