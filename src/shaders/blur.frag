#version 330 core
in vec2 uv;
uniform sampler2D tex;
uniform vec2 dir;           // (0, 0): extract the bright parts, otherwise a gaussian blur
out vec4 FragColor;
void main() {
    if (dir == vec2(0.0)) { FragColor = vec4(max(texture(tex, uv).rgb - 1.0, 0.0), 1.0); return; }
    float w[5] = float[5](0.227, 0.1946, 0.1216, 0.0541, 0.0162);
    vec3 c = texture(tex, uv).rgb * w[0];
    for (int i = 1; i < 5; i++) c += (texture(tex, uv + dir * float(i)).rgb + texture(tex, uv - dir * float(i)).rgb) * w[i];
    FragColor = vec4(c, 1.0);
}
