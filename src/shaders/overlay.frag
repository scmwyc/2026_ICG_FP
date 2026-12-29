#version 330 core
in vec2 uv;
uniform sampler2D tex;
uniform float alpha;
uniform vec4 solid;         // a > 0: plain colour (cinema bars)
out vec4 FragColor;
void main() { vec4 t = solid.a > 0.0 ? solid : texture(tex, uv); FragColor = vec4(t.rgb, t.a * alpha); }
