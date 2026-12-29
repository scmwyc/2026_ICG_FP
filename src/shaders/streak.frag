#version 330 core
in vec4 fColor; in float fSide;
out vec4 FragColor;
void main() { FragColor = vec4(fColor.rgb, fColor.a * (1.0 - smoothstep(0.7, 1.0, abs(fSide)))); }
