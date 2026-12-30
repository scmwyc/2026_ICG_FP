#pragma once
// Collects everything that is visible in a frame, then draws: shadow map -> scene (MSAA, HDR) -> bloom -> post effects -> text
#include "mesh.h"
#include "stb_image.h"

struct Texture { GLuint id = 0; int w = 1, h = 1; };

enum ShaderKind { SOLID, MORPH, SHATTER };
struct Material {
    const Texture* tex = nullptr; int texMode = 0;      // 1: texture, 2: decal
    float outline = 2.6f, outlineMax = 0.012f;
    vec3 tint = vec3(1), emissive = vec3(0), sway = vec3(0);
    float soot = 0, shine = 0, eyeGlow = 0, wave = 0;
    bool flat = false, shadow = true, heldAtSide = false;
    ShaderKind kind = SOLID;
    float morphP = 0, seed = 0; vec3 morphCenter = vec3(0);
};
struct Draw { const Mesh* mesh; mat4 M; Material mat; };
struct Flame { const Mesh* mesh; mat4 M; float len, width, density; vec3 dir; };
struct Point { vec3 pos; float size; vec3 dir; float param; vec4 color; };
struct Overlay { const Texture* tex; vec2 center; float height, alpha, angle; };       // height: fraction of the screen

struct Frame {
    float time = 0;             // drives the noise in the shaders
    vec3 eye = vec3(0, 1, 5), target = vec3(0); float fov = 45, roll = 0;
    vec3 lightDir = glm::normalize(vec3(-0.35, -0.62, -0.70)), lightColor = vec3(0.62, 0.56, 0.46);
    vec3 ambSky = vec3(0.56, 0.60, 0.70), ambGround = vec3(0.42, 0.38, 0.42);
    vec3 pointPos = vec3(0), pointColor = vec3(0); float pointRadius = 1;
    vec3 fogColor = vec3(0.86, 0.87, 0.84); float fogNear = 60, fogFar = 260;
    bool sky = true; float rage = 0, dark = 0;
    vec3 shadowCenter = vec3(0); float shadowR = 4;
    std::vector<Draw> draws; std::vector<Flame> flames;
    std::vector<Point> puffs, sparks, winds, leaves, drops;       // drops: like sparks, but opaque (sweat, tea)
    float tau = -1, blastR = 1.45f; vec3 impact = vec3(0, 1.35f, 0);            // breaking wall
    float zoomBlur = 0, flash = 0, fade = 0, sepia = 0, vignette = 0.35f, impactFrame = 0, bars = 0.075f, redden = 0;
    std::vector<Overlay> overlays;
    void add(const Mesh& m, const mat4& M, const Material& mat = Material()) { draws.push_back({&m, M, mat}); }
};

class Renderer {
public:
    int W, H;
    GLuint finalFBO = 0;

    void init(int w, int h, const std::string& dir) {
        W = w; H = h; root = dir;
        solid = load({"object.vert", "object.geom", "toon.frag"});
        morph = load({"object.vert", "morph.geom", "toon.frag"});
        shatter = load({"object.vert", "shatter.geom", "toon.frag"});
        depth = load({"object.vert", "depth.frag"});
        flame = load({"object.vert", "flame.geom", "flame.frag"});
        puff = load({"point.vert", "puff.geom", "puff.frag"});
        streak = load({"point.vert", "streak.geom", "streak.frag"});
        wind = load({"point.vert", "wind.geom", "streak.frag"});
        leaf = load({"point.vert", "leaf.geom", "toon.frag"});
        skyP = load({"screen.vert", "sky.frag"}); blur = load({"screen.vert", "blur.frag"});
        post = load({"screen.vert", "post.frag"}); over = load({"screen.vert", "overlay.frag"});
        glGenVertexArrays(1, &emptyVAO);
        glGenVertexArrays(1, &ptVAO); glGenBuffers(1, &ptVBO);
        glBindVertexArray(ptVAO); glBindBuffer(GL_ARRAY_BUFFER, ptVBO);
        for (int a = 0; a < 3; a++) { glEnableVertexAttribArray(a); glVertexAttribPointer(a, 4, GL_FLOAT, GL_FALSE, sizeof(Point), (void*)(size_t)(a * 16)); }

        // multisampled HDR target
        glGenFramebuffers(1, &msFBO); glBindFramebuffer(GL_FRAMEBUFFER, msFBO);
        GLuint rb[2]; glGenRenderbuffers(2, rb);
        glBindRenderbuffer(GL_RENDERBUFFER, rb[0]); glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA16F, W, H);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb[0]);
        glBindRenderbuffer(GL_RENDERBUFFER, rb[1]); glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH_COMPONENT24, W, H);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rb[1]);
        target(hdrFBO, hdrTex, W, H, GL_RGBA16F);
        for (int i = 0; i < 2; i++) target(blurFBO[i], blurTex[i], W / 4, H / 4, GL_RGBA16F);
        target(finalFBO, finalTex, W, H, GL_RGBA8);

        glGenTextures(1, &shadowTex); glBindTexture(GL_TEXTURE_2D, shadowTex);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, SH, SH, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &shadowFBO); glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowTex, 0);
        glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    const Texture* tex(const std::string& name) {
        auto it = textures.find(name);
        if (it != textures.end()) return &it->second;
        Texture t; int n; stbi_set_flip_vertically_on_load(true);
        std::string path = root + "asset/texture/" + name + ".png";
        unsigned char* d = stbi_load(path.c_str(), &t.w, &t.h, &n, 4);
        if (!d) { std::cerr << "Failed to load texture: " << path << std::endl; t.w = t.h = 1; }
        // transparent pixels are black: give them the colour of their border to avoid dark fringes in the mip maps
        glGenTextures(1, &t.id); glBindTexture(GL_TEXTURE_2D, t.id);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, t.w, t.h, 0, GL_RGBA, GL_UNSIGNED_BYTE, d); glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, 8.0f);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        stbi_image_free(d);
        return &(textures[name] = t);
    }

    void render(const Frame& f) {
        vec3 fwd = glm::normalize(f.target - f.eye);
        vec3 up = vec3(glm::rotate(mat4(1), glm::radians(f.roll), fwd) * vec4(Y, 0));
        mat4 view = glm::lookAt(f.eye, f.target, up), proj = glm::perspective(glm::radians(f.fov), (float)W / H, 0.04f, 600.f);
        mat4 vp = proj * view;
        mat3 inv = glm::transpose(mat3(view));
        vec3 camR = inv[0], camU = inv[1];
        vec3 lup = fabs(f.lightDir.y) > 0.95 ? Z : Y;
        mat4 lvp = glm::ortho(-f.shadowR, f.shadowR, -f.shadowR, f.shadowR, 0.1f, 60.f) * glm::lookAt(f.shadowCenter - f.lightDir * 30.f, f.shadowCenter, lup);

        // 1. shadow map
        glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_CULL_FACE);
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO); glViewport(0, 0, SH, SH); glClear(GL_DEPTH_BUFFER_BIT);
        begin(depth, f, lvp);
        for (auto& d : f.draws) if (d.mat.shadow && d.mat.kind != SHATTER && d.mat.texMode != 2 && !(d.mat.kind == MORPH && d.mat.morphP > 0.4f)) { vertexUniforms(depth, d); drawMesh(*d.mesh); }

        // 2. scene
        glBindFramebuffer(GL_FRAMEBUFFER, msFBO); glViewport(0, 0, W, H);
        glClearColor(f.fogColor.r, f.fogColor.g, f.fogColor.b, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if (f.sky) {
            glDepthMask(GL_FALSE); glDisable(GL_DEPTH_TEST);
            begin(skyP, f, vp); full(skyP);
            skyP->set_uniform_value("invVP", glm::inverse(vp)); skyP->set_uniform_value("sunDir", f.lightDir); skyP->set_uniform_value("rage", f.rage); skyP->set_uniform_value("dark", f.dark);
            glBindVertexArray(emptyVAO); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
            glDepthMask(GL_TRUE); glEnable(GL_DEPTH_TEST);
        }
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, shadowTex); glActiveTexture(GL_TEXTURE0);
        shader_program_t* prog[3] = {solid, morph, shatter};
        for (int k = 0; k < 3; k++) {
            begin(prog[k], f, vp); lights(prog[k], f, lvp);
            for (auto& d : f.draws) if (d.mat.kind == k) { material(prog[k], d.mat); vertexUniforms(prog[k], d); drawMesh(*d.mesh); }
        }
        if (!f.leaves.empty()) { begin(leaf, f, vp); lights(leaf, f, lvp); material(leaf, Material()); points(f.leaves); }
        if (!f.puffs.empty()) {
            begin(puff, f, vp); lights(puff, f, lvp);
            puff->set_uniform_value("camRight", camR); puff->set_uniform_value("camUp", camU); points(f.puffs);
        }
        glEnable(GL_BLEND); glDepthMask(GL_FALSE); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        if (!f.winds.empty()) { begin(wind, f, vp); points(f.winds); }
        if (!f.drops.empty()) { begin(streak, f, vp); points(f.drops); }
        for (auto& x : f.flames) {
            begin(flame, f, vp); Draw d{x.mesh, x.M, Material()}; vertexUniforms(flame, d);
            flame->set_uniform_value("flameLen", x.len); flame->set_uniform_value("flameWidth", x.width);
            flame->set_uniform_value("flameDensity", x.density); flame->set_uniform_value("flameDir", x.dir);
            drawMesh(*x.mesh);
        }
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        if (!f.sparks.empty()) { begin(streak, f, vp); points(f.sparks); }
        glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST);

        // 3. resolve + bloom
        glBindFramebuffer(GL_READ_FRAMEBUFFER, msFBO); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, hdrFBO);
        glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        blur->use(); full(blur); blur->set_uniform_value("tex", 0);
        glViewport(0, 0, W / 4, H / 4);
        pass(blurFBO[0], hdrTex, vec2(0));
        for (int i = 0; i < 3; i++) {
            float s = 1.0f + i;
            pass(blurFBO[1], blurTex[0], vec2(s * 4 / W, 0)); pass(blurFBO[0], blurTex[1], vec2(0, s * 4 / H));
        }

        // 4. post effects
        glViewport(0, 0, W, H); glBindFramebuffer(GL_FRAMEBUFFER, finalFBO);
        post->use(); full(post);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, blurTex[0]); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, hdrTex);
        post->set_uniform_value("tex", 0); post->set_uniform_value("bloom", 1); post->set_uniform_value("zoomCenter", vec2(0.5f));
        post->set_uniform_value("zoomBlur", f.zoomBlur); post->set_uniform_value("flash", f.flash); post->set_uniform_value("fade", 0.f);
        post->set_uniform_value("sepia", f.sepia); post->set_uniform_value("vignette", f.vignette);
        post->set_uniform_value("impactFrame", f.impactFrame); post->set_uniform_value("redden", f.redden);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        // 5. cinema bars, text, fade
        glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE);
        over->use(); over->set_uniform_value("tex", 0); over->set_uniform_value("aspect", (float)W / H); over->set_uniform_value("alpha", 1.f);
        rect(vec4(0, 1 - f.bars, 1, f.bars), vec4(0, 0, 0, 1)); rect(vec4(0, -1 + f.bars, 1, f.bars), vec4(0, 0, 0, 1));
        for (auto& o : f.overlays) {
            glBindTexture(GL_TEXTURE_2D, o.tex->id); over->set_uniform_value("alpha", o.alpha);
            rect(vec4(o.center, o.height * o.tex->w / o.tex->h * H / W, o.height), vec4(0), o.angle);
        }
        over->set_uniform_value("alpha", 1.f);
        if (f.fade > 0) rect(vec4(0, 0, 1, 1), vec4(0, 0, 0, f.fade));
        glDisable(GL_BLEND);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

private:
    static const int SH = 2048;
    std::string root;
    std::map<std::string, Texture> textures;
    shader_program_t *solid, *morph, *shatter, *depth, *flame, *puff, *streak, *wind, *leaf, *skyP, *blur, *post, *over;
    GLuint emptyVAO, ptVAO, ptVBO, msFBO, hdrFBO, hdrTex, blurFBO[2], blurTex[2], finalTex, shadowFBO, shadowTex;

    shader_program_t* load(std::vector<std::string> files) {
        shader_program_t* p = new shader_program_t(); p->create();
        for (auto& f : files) {
            std::string path = root + "shaders/" + f, ext = f.substr(f.find_last_of('.'));
            p->add_shader(path, ext == ".vert" ? GL_VERTEX_SHADER : ext == ".geom" ? GL_GEOMETRY_SHADER : GL_FRAGMENT_SHADER);
        }
        p->link_shader(); return p;
    }
    void target(GLuint& fbo, GLuint& t, int w, int h, GLenum fmt) {
        glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) std::cerr << "incomplete framebuffer" << std::endl;
    }
    void begin(shader_program_t* p, const Frame& f, const mat4& vp) {
        p->use(); p->set_uniform_value("viewProj", vp); p->set_uniform_value("viewPos", f.eye); p->set_uniform_value("time", f.time);
        p->set_uniform_value("pxScale", 2 * tanf(glm::radians(f.fov) / 2) / 1080.f);
    }
    void lights(shader_program_t* p, const Frame& f, const mat4& lvp) {
        p->set_uniform_value("lightVP", lvp); p->set_uniform_value("lightDir", f.lightDir); p->set_uniform_value("lightColor", f.lightColor);
        p->set_uniform_value("ambSky", f.ambSky); p->set_uniform_value("ambGround", f.ambGround);
        p->set_uniform_value("pointPos", f.pointPos); p->set_uniform_value("pointColor", f.pointColor); p->set_uniform_value("pointRadius", f.pointRadius);
        p->set_uniform_value("fogColor", f.fogColor); p->set_uniform_value("fogNear", f.fogNear); p->set_uniform_value("fogFar", f.fogFar);
        p->set_uniform_value("tex", 0); p->set_uniform_value("shadowMap", 1);
        p->set_uniform_value("tau", f.tau); p->set_uniform_value("impact", f.impact); p->set_uniform_value("blastR", f.blastR);
        p->set_uniform_value("blastDir", vec3(0, 0, -1)); p->set_uniform_value("thick", vec3(0, 0, -0.16f)); p->set_uniform_value("floorY", 0.f);
    }
    void material(shader_program_t* p, const Material& m) {
        p->set_uniform_value("texMode", m.tex ? m.texMode : 0); if (m.tex) glBindTexture(GL_TEXTURE_2D, m.tex->id);
        p->set_uniform_value("outlinePx", m.outline); p->set_uniform_value("outlineMax", m.outlineMax); p->set_uniform_value("flatN", (int)m.flat);
        p->set_uniform_value("tint", m.tint); p->set_uniform_value("emissive", m.emissive); p->set_uniform_value("soot", m.soot);
        p->set_uniform_value("shine", m.shine); p->set_uniform_value("eyeGlow", m.eyeGlow);
        p->set_uniform_value("morphP", m.morphP); p->set_uniform_value("morphCenter", m.morphCenter); p->set_uniform_value("seed", m.seed);
    }
    void vertexUniforms(shader_program_t* p, const Draw& d) {
        p->set_uniform_value("model", d.M); p->set_uniform_value("normalMat", glm::transpose(glm::inverse(mat3(d.M))));
        p->set_uniform_value("sway", d.mat.sway); p->set_uniform_value("waveAmp", d.mat.wave); p->set_uniform_value("heldAtSide", (int)d.mat.heldAtSide);
    }
    void drawMesh(const Mesh& m) { glBindVertexArray(m.vao); glDrawArrays(GL_TRIANGLES, 0, m.count); }
    void points(const std::vector<Point>& v) {
        glBindVertexArray(ptVAO); glBindBuffer(GL_ARRAY_BUFFER, ptVBO);
        glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(Point), v.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_POINTS, 0, (int)v.size());
    }
    void full(shader_program_t* p) { p->set_uniform_value("rect", vec4(0, 0, 1, 1)); p->set_uniform_value("angle", 0.f); p->set_uniform_value("aspect", 1.f); glBindVertexArray(emptyVAO); }
    void pass(GLuint fbo, GLuint src, vec2 dir) { glBindFramebuffer(GL_FRAMEBUFFER, fbo); glBindTexture(GL_TEXTURE_2D, src); blur->set_uniform_value("dir", dir); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
    void rect(vec4 r, vec4 solidColor, float angle = 0) { over->set_uniform_value("rect", r); over->set_uniform_value("solid", solidColor); over->set_uniform_value("angle", angle); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
};
