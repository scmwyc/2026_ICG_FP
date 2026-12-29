#version 330 core
in vec2 fUV;
in float fHeat;
out vec4 FragColor;

void main() {
    float k = (1.0 - fUV.y) * fHeat - abs(fUV.x) * 0.42;       // hot core, cold border: cut into flat colour bands
    vec3 c = vec3(0.80, 0.10, 0.04);
    c = mix(c, vec3(1.45, 0.38, 0.06), step(0.08, k));
    c = mix(c, vec3(1.70, 0.95, 0.18), step(0.32, k));
    c = mix(c, vec3(2.00, 1.75, 0.95), step(0.56, k));
    float a = (1.0 - smoothstep(0.8, 1.0, abs(fUV.x))) * 0.88;
    FragColor = vec4(c, a);
}
