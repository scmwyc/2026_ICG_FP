#version 330 core
// Input of the point based effects: one vertex = one smoke puff / spark / wind line / sheet of paper
layout (location = 0) in vec4 aPosSize;
layout (location = 1) in vec4 aDirParam;
layout (location = 2) in vec4 aColor;
out VS_PT { vec3 pos; float size; vec3 dir; float param; vec4 color; } vs_out;

void main() {
    vs_out.pos = aPosSize.xyz; vs_out.size = aPosSize.w;
    vs_out.dir = aDirParam.xyz; vs_out.param = aDirParam.w;
    vs_out.color = aColor;
    gl_Position = vec4(aPosSize.xyz, 1.0);
}
