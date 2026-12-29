#version 330 core
// a rectangle given by its centre and half size in normalized device coordinates (default: the full screen)
uniform vec4 rect;          // cx, cy, hx, hy
uniform float angle, aspect;
out vec2 uv;
void main() {
    vec2 q = vec2(gl_VertexID & 1, gl_VertexID >> 1);
    uv = q;
    vec2 p = (q * 2.0 - 1.0) * rect.zw;
    p.x *= aspect; p = mat2(cos(angle), sin(angle), -sin(angle), cos(angle)) * p; p.x /= aspect;
    gl_Position = vec4(p + rect.xy, 0.0, 1.0);
}
