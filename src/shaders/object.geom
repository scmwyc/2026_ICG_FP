#version 330 core
#include "common.glsl"
// GS 1: cartoon outline
layout (triangles) in;
layout (triangle_strip, max_vertices = 3) out;
#include "solid.glsl"

void main() { emitToon(); }
