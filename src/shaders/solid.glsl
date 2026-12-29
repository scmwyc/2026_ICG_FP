// Shared by object.geom, morph.geom and shatter.geom: interface blocks + "toon" triangle output
in VS_OUT {
    vec3 pos;
    vec3 normal;
    vec3 smoothN;
    vec3 color;
    vec2 uv;
} gs_in[];

out GS_OUT {
    vec3 pos;
    vec3 normal;
    vec3 color;
    vec2 uv;
    float outline;      // 1: this triangle belongs to the black outline
    float glow;
} gs_out;

uniform float outlinePx;    // outline width in pixels (0: no outline)
uniform float outlineMax;   // upper limit in metres, far objects would turn into black blobs otherwise
uniform float pxScale;      // size of one pixel at distance 1
uniform bool flatN;         // use the triangle normal (computed here) instead of the vertex normal

void put(vec3 p, vec3 n, vec3 c, vec2 uv, float outline, float glow) {
    gs_out.pos = p; gs_out.normal = n; gs_out.color = c; gs_out.uv = uv; gs_out.outline = outline; gs_out.glow = glow;
    gl_Position = viewProj * vec4(p, 1.0);
    EmitVertex();
}

// Front faces are emitted as they are. A back face is replaced by a NEW black triangle, pushed outwards along the
// smooth normals: it is only visible around the silhouette, which draws the outline in one pass.
void emitToon() {
    vec3 fn = cross(gs_in[1].pos - gs_in[0].pos, gs_in[2].pos - gs_in[0].pos);
    if (dot(fn, fn) < 1e-16) return;
    fn = normalize(fn);
    bool front = dot(fn, viewPos - gs_in[0].pos) > 0.0;
    if (outlinePx > 0.0 && !front) {
        for (int i = 0; i < 3; i++) {
            float w = min(outlinePx * pxScale * distance(viewPos, gs_in[i].pos), outlineMax);
            put(gs_in[i].pos + gs_in[i].smoothN * w, gs_in[i].normal, vec3(0.0), gs_in[i].uv, 1.0, 0.0);
        }
    } else {
        for (int i = 0; i < 3; i++) {
            vec3 n = flatN ? fn : gs_in[i].normal;
            if (outlinePx <= 0.0 && dot(n, viewPos - gs_in[i].pos) < 0.0 && !front) n = -n;    // two sided sheets
            put(gs_in[i].pos, n, gs_in[i].color, gs_in[i].uv, 0.0, 0.0);
        }
    }
    EndPrimitive();
}
