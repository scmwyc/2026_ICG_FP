#pragma once
// The student, the professors and the missile
#include "renderer.h"

struct Pose {
    vec3 pos = vec3(0); float yaw = 0, lean = 0, crouch = 0, twist = 0;
    float headYaw = 0, headPitch = 0, headRoll = 0;
    vec3 handL = vec3(0.27f, -0.05f, 0.05f), handR = vec3(-0.27f, -0.05f, 0.05f);     // relative to the hips
    vec3 footL = vec3(0.11f, 0, 0), footR = vec3(-0.11f, 0, 0);                       // relative to pos
    vec3 wind = vec3(0);
};
struct Look { std::string face; float soot = 0, eyeGlow = 0; bool head = true, body = true; float morphP = 0; float outline = 2.6f; bool torso = true; vec3 tint = vec3(1), faceTint = vec3(1); };

class Character {
public:
    static constexpr float HIP = 0.56f;
    vec3 skin; bool student;

    Character(bool isStudent, vec3 hairColor = vec3(0.92f), vec3 top = vec3(0.23f, 0.36f, 0.30f), bool bald = true) : student(isStudent) {
        skin = isStudent ? vec3(0.969f, 0.804f, 0.675f) : vec3(0.941f, 0.769f, 0.643f);
        buildHead(hairColor, bald); buildBody(top);
    }

    mat4 torso(const Pose& p) const { return T(p.pos + Y * (HIP - p.crouch)) * R(p.yaw, Y) * R(p.twist, Y) * R(p.lean, X); }
    mat4 headM(const Pose& p) const { return torso(p) * T(vec3(0, 0.44f, 0)) * R(p.headYaw, Y) * R(p.headPitch, X) * R(p.headRoll, Z) * T(vec3(0, 0.25f, 0.015f)); }

    void drawHead(Frame& f, Renderer& r, const mat4& H, const Look& k, vec3 wind) const {
        Material m; m.soot = k.soot; m.outline = k.outline; m.tint = k.tint;
        f.add(headMesh, H, m);
        m.sway = wind; f.add(hairMesh, H, m); m.sway = vec3(0);
        Material d; d.tex = r.tex(k.face); d.texMode = 2; d.outline = 0; d.shadow = false; d.eyeGlow = k.eyeGlow; d.tint = k.faceTint;
        f.add(faceMesh, H, d);
    }

    void draw(Frame& f, Renderer& r, const Pose& p, const Look& k) const {
        mat4 B = torso(p);
        if (k.head) drawHead(f, r, headM(p), k, p.wind);
        if (!k.body) return;
        Material m; m.soot = k.soot; m.outline = k.outline; m.tint = k.tint;
        if (k.morphP > 0) { m.kind = MORPH; m.morphP = k.morphP; m.morphCenter = p.pos; }
        for (auto& part : parts(p)) { if (!k.torso && part.first == &torsoMesh) continue; m.seed += 101; f.add(*part.first, part.second, m); }
    }

    // body parts and their matrices, also used as emitters of the flames
    std::vector<std::pair<const Mesh*, mat4>> parts(const Pose& p) const {
        std::vector<std::pair<const Mesh*, mat4>> out;
        mat4 B = torso(p); out.push_back({&torsoMesh, B});
        for (int s = 0; s < 2; s++) {
            float sx = s ? -1.f : 1.f;
            vec3 sh(sx * 0.175f, 0.335f, 0), h = s ? p.handR : p.handL, e;
            ik(sh, h, 0.22f, 0.22f, vec3(sx * 0.7f, -0.6f, -0.6f), e);
            out.push_back({&upperArm, B * bone(sh, e)}); out.push_back({&foreArm, B * bone(e, h)});
            mat4 root = T(p.pos) * R(p.yaw, Y);
            vec3 hip(sx * 0.09f, HIP - p.crouch - 0.02f, 0), ft = (s ? p.footR : p.footL) + vec3(0, 0.07f, 0), kn;
            ik(hip, ft, 0.24f, 0.24f, vec3(sx * 0.15f, 0, 1), kn);
            out.push_back({&thigh, root * bone(hip, kn)}); out.push_back({&shin, root * bone(kn, ft)});
            out.push_back({&foot, root * T(ft)});
        }
        return out;
    }
    const Mesh& hair() const { return hairMesh; }
    const Mesh& eyeDisc() const { return eyes; }
    const Mesh& arm() const { return foreArm; }         // elbow at the origin, hand at y = 0.235

private:
    Mesh headMesh, hairMesh, faceMesh, torsoMesh, upperArm, foreArm, thigh, shin, foot, eyes;
    const vec3 HR = vec3(0.30f, 0.285f, 0.28f);     // radii of the head

    static mat4 bone(vec3 a, vec3 b) { return T(a) * MeshBuilder::align(glm::normalize(b - a)); }
    // two bone inverse kinematics: moves the target into reach (h) and returns the joint in the middle (e)
    static void ik(vec3 a, vec3& h, float l1, float l2, vec3 pole, vec3& e) {
        vec3 d = h - a; float L = glm::clamp(glm::length(d), 0.05f, (l1 + l2) * 0.999f);
        d = glm::normalize(d); h = a + d * L;
        float x = (l1 * l1 - l2 * l2 + L * L) / (2 * L), y = sqrt(std::max(l1 * l1 - x * x, 0.f));
        vec3 n = pole - d * glm::dot(pole, d); e = a + d * x + glm::normalize(n) * y;
    }

    void buildHead(vec3 hc, bool bald) {
        MeshBuilder b; b.color(skin); b.ellipsoid(vec3(0), HR, 32, 24);
        for (int s = -1; s <= 1; s += 2) b.ellipsoid(vec3(s * 0.295f, -0.02f, -0.01f), vec3(0.045f, 0.07f, 0.05f), 10, 8);
        b.ellipsoid(vec3(0, -0.055f, 0.285f), vec3(0.022f, 0.022f, 0.022f), 8, 6);
        headMesh = b.build();

        MeshBuilder h; h.color(student ? vec3(0.17f, 0.12f, 0.13f) : hc);
        if (student || !bald) {
            h.ellipsoid(vec3(0, 0.012f, -0.012f), HR * 1.055f, 28, 20, [](vec3 p) { return p.y > 0.115f || (p.z < -0.03f && p.y > -0.17f) || (p.z < 0.05f && p.y > 0.0f); });
            for (int i = 0; i < 9; i++) {       // fringe
                float x = (i - 4) * 0.058f, len = 0.10f + 0.05f * rnd(i, 1);
                vec3 a(x, 0.205f - 0.6f * x * x, 0.215f - 1.4f * x * x);
                vec3 e(x * 1.18f + 0.05f * rnd2(i, 2), a.y - len, 0.30f - 1.9f * x * x);
                h.spike(a, e, 0.052f, vec3(0, 0.02f, 0.055f));
            }
            for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 2; i++)
                h.spike(vec3(s * 0.285f, 0.10f - 0.02f * i, 0.09f - 0.09f * i), vec3(s * 0.315f, -0.09f - 0.03f * i, 0.09f - 0.08f * i), 0.045f, vec3(s * 0.03f, 0, 0));
        }
        if (student) {
            for (int i = 0; i < 26; i++) {      // messy top and back
                float a = i * 2.39996f, y = 0.95f - 1.05f * i / 26.f, q = sqrt(std::max(1 - y * y, 0.f));
                vec3 d(q * sin(a), y, q * cos(a)); if (d.z > 0.35f && y < 0.75f) continue;
                vec3 base = d * HR * 0.92f, t = glm::normalize(d + vec3(0.25f * rnd2(i, 5), 0.35f + 0.2f * rnd(i, 6), -0.45f));
                if (y < 0.2f) t = glm::normalize(d + vec3(0, -0.9f, -0.2f));
                h.spike(base, base + t * (0.16f + 0.07f * rnd(i, 7)), 0.085f, d * 0.03f);
            }
        } else if (bald) {
            for (int s = -1; s <= 1; s += 2) for (int i = 0; i < 5; i++)
                h.ellipsoid(vec3(s * (0.285f - 0.028f * i), 0.03f - 0.012f * i, -0.02f - 0.062f * i), vec3(0.062f, 0.085f, 0.062f), 10, 8);
            h.spike(vec3(-0.02f, 0.27f, 0.03f), vec3(0.10f, 0.39f, 0.02f), 0.016f, vec3(-0.03f, 0.04f, 0)); // the last hair
            h.spike(vec3(0.03f, 0.27f, 0.0f), vec3(0.15f, 0.35f, 0.0f), 0.014f, vec3(-0.02f, 0.04f, 0));
        }
        hairMesh = h.build();

        MeshBuilder d; const int n = 28; const float q = 0.235f;         // front of the head for the face decal
        auto V = [&](int i, int j) {
            vec2 t((float)i / n, (float)j / n); float x = (t.x * 2 - 1) * q, y = (t.y * 2 - 1) * q - 0.012f;
            vec3 r = HR * 1.008f; float z = r.z * sqrt(std::max(1 - x * x / (r.x * r.x) - y * y / (r.y * r.y), 0.f));
            vec3 p(x, y, z), nn = glm::normalize(p / (r * r));
            return Vertex{p, nn, vec3(0), vec3(1), t};
        };
        for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) d.quadV(V(i, j), V(i + 1, j), V(i + 1, j + 1), V(i, j + 1));
        faceMesh = d.build();

        MeshBuilder e;
        for (int s = -1; s <= 1; s += 2) e.at(T(vec3(s * 0.085f, 0.0f, 0.268f))).ellipsoid(vec3(0), vec3(0.03f, 0.03f, 0.008f), 8, 5);
        eyes = e.build();
    }

    void buildBody(vec3 top) {
        const vec3 navy(0.20f, 0.33f, 0.62f), white(0.95f, 0.95f, 0.93f), blue(0.12f, 0.36f, 0.80f);
        MeshBuilder b; b.at(mat4(1)).color(skin).capsule(vec3(0, 0.36f, 0), vec3(0, 0.54f, 0.01f), 0.07f, 0.07f);
        b.at(S(vec3(1, 1, 0.78f)));
        if (student) {                          // hoodie
            b.color(navy).lathe({{0, -0.07f}, {0.17f, -0.07f}, {0.198f, -0.035f}, {0.195f, 0.04f}, {0.188f, 0.18f}, {0.172f, 0.30f}, {0.13f, 0.375f}, {0.075f, 0.42f}, {0, 0.43f}}, 26, false, nullptr, 2);
            b.at(mat4(1)).color(navy * 0.86f).ellipsoid(vec3(0, 0.385f, -0.07f), vec3(0.16f, 0.075f, 0.10f), 18, 10);
            b.rbox(vec3(0, 0.055f, 0.135f), vec3(0.20f, 0.11f, 0.05f), 0.022f);
            b.color(white); for (int s = -1; s <= 1; s += 2) b.capsule(vec3(s * 0.04f, 0.35f, 0.125f), vec3(s * 0.05f, 0.22f, 0.150f), 0.008f, 0.010f, 8, 1);
        } else {                                // shirt, vest and tie
            b.color(white).lathe({{0, -0.07f}, {0.18f, -0.07f}, {0.215f, 0.0f}, {0.222f, 0.10f}, {0.195f, 0.26f}, {0.14f, 0.365f}, {0.08f, 0.42f}, {0, 0.43f}}, 26);
            b.color(top).lathe({{0.186f, -0.075f}, {0.223f, 0.0f}, {0.230f, 0.10f}, {0.203f, 0.26f}, {0.165f, 0.335f}}, 26);
            b.at(mat4(1)).color(0.72f, 0.16f, 0.18f).spike(vec3(0, 0.37f, 0.105f), vec3(0, 0.10f, 0.185f), 0.036f, vec3(0, 0, 0.02f), 5, 8, 0.4f);
            b.color(white); for (int i = 0; i < 2; i++) b.ellipsoid(vec3(0.045f, 0.05f - i * 0.06f, 0.176f), vec3(0.009f), 6, 4);
        }
        torsoMesh = b.build();
        vec3 sleeve = student ? navy : white;
        MeshBuilder u; u.color(sleeve).capsule(vec3(0), vec3(0, 0.22f, 0), 0.066f, 0.056f, 14, 4); upperArm = u.build();
        MeshBuilder a; a.color(sleeve).capsule(vec3(0), vec3(0, 0.155f, 0), 0.056f, 0.056f, 14, 3);
        a.color(sleeve * 0.86f).capsule(vec3(0, 0.150f, 0), vec3(0, 0.168f, 0), 0.050f, 0.050f, 12, 1);
        a.color(skin).ellipsoid(vec3(0, 0.235f, 0), vec3(0.052f, 0.058f, 0.045f), 14, 10); a.ellipsoid(vec3(0, 0.222f, 0.042f), vec3(0.018f, 0.030f, 0.020f), 8, 6);
        foreArm = a.build();
        MeshBuilder t; t.color(student ? vec3(0.42f, 0.40f, 0.38f) : vec3(0.36f, 0.27f, 0.22f)).capsule(vec3(0), vec3(0, 0.215f, 0), 0.088f, student ? 0.084f : 0.07f, 14, 4); thigh = t.build();
        MeshBuilder s; s.color(student ? skin : vec3(0.36f, 0.27f, 0.22f)).capsule(vec3(0), vec3(0, 0.24f, 0), student ? 0.05f : 0.07f, student ? 0.042f : 0.066f, 12, 3); shin = s.build();
        MeshBuilder k;                          // the foot points to +z, sole at y = -0.07
        if (student) {                          // blue and white slippers
            k.color(skin).ellipsoid(vec3(0, -0.020f, 0.045f), vec3(0.052f, 0.036f, 0.098f), 14, 8);
            k.color(white).rbox(vec3(0, -0.056f, 0.045f), vec3(0.122f, 0.028f, 0.235f), 0.013f, 2, 3);
            k.color(blue).at(S(vec3(1, 1, 1))).ellipsoid(vec3(0, -0.020f, 0.082f), vec3(0.061f, 0.045f, 0.040f), 14, 8);
        } else k.color(0.16f, 0.13f, 0.14f).rbox(vec3(0, -0.028f, 0.045f), vec3(0.12f, 0.085f, 0.24f), 0.04f, 3, 2);
        foot = k.build();
    }
};

// rocket body below the head of the student. Local axis +y = direction of flight, origin = neck
class Missile {
public:
    Mesh body, decal, nozzle;
    static constexpr float PAPER_Y = -0.70f;        // centre of the exam paper
    Missile() {
        MeshBuilder b;
        auto paint = [](float y, float) {
            if (y > -0.13f) return vec3(0.20f, 0.33f, 0.62f);
            if (y > -0.24f) return vec3(0.86f, 0.17f, 0.16f);
            if (y < -1.14f && y > -1.24f) return vec3(0.86f, 0.17f, 0.16f);
            if (y < -1.40f) return vec3(0.30f, 0.30f, 0.34f);
            return vec3(0.95f, 0.94f, 0.91f);
        };
        b.lathe({{0, -1.50f}, {0.13f, -1.50f}, {0.17f, -1.41f}, {0.215f, -1.39f}, {0.245f, -1.24f}, {0.25f, -1.14f}, {0.25f, -0.60f}, {0.25f, -0.24f}, {0.225f, -0.13f}, {0.15f, 0.02f}, {0, 0.05f}}, 28, false, paint, 3);
        for (int i = 0; i < 4; i++) {
            b.at(R(45.f + 90 * i, Y)).color(0.86f, 0.17f, 0.16f);
            const vec2 o[4] = {{0.22f, -0.95f}, {0.52f, -1.38f}, {0.52f, -1.62f}, {0.20f, -1.36f}};
            vec3 c(0); for (auto& q : o) c += vec3(q, 0) * 0.25f;
            for (int s = -1; s <= 1; s += 2) {
                Vertex v[4]; for (int k = 0; k < 4; k++) v[k] = {vec3(o[k], s * 0.02f), vec3(0, 0, s), glm::normalize(vec3(o[k], 0) - c + vec3(0, 0, s * 0.15f)), b.col, vec2(0)};
                b.quadV(v[0], v[1], v[2], v[3]);
            }
            for (int k = 0; k < 4; k++) {
                vec2 p = o[k], q = o[(k + 1) % 4], e = q - p; vec3 n = glm::normalize(vec3(-e.y, e.x, 0)); if (glm::dot(n, vec3(p, 0) - c) < 0) n = -n;
                auto V = [&](vec2 w, float z) { return Vertex{vec3(w, z), n, glm::normalize(vec3(w, 0) - c + vec3(0, 0, z * 7)), b.col, vec2(0)}; };
                b.quadV(V(p, -0.02f), V(q, -0.02f), V(q, 0.02f), V(p, 0.02f));
            }
        }
        body = b.build();
        MeshBuilder d; const int n = 14;                // the exam paper, taped on the front
        for (int i = 0; i < n; i++) {
            auto V = [&](int a, int j) {
                float t = -0.82f + 1.64f * a / n; vec3 q(sin(t), 0, cos(t));
                return Vertex{q * 0.257f + Y * (PAPER_Y - 0.28f + 0.56f * j), q, vec3(0), vec3(1), vec2((float)a / n, j)};
            };
            d.quadV(V(i, 0), V(i + 1, 0), V(i + 1, 1), V(i, 1));
        }
        decal = d.build();
        MeshBuilder z; z.at(T(vec3(0, -1.50f, 0))).ellipsoid(vec3(0), vec3(0.13f, 0.03f, 0.13f), 18, 6); nozzle = z.build();
    }
    // paperYaw: turns the exam paper around the body, towards the camera of the shot
    // tilt: 0 = the face looks sideways (standing on the roof), 90 = the face looks ahead (flying)
    void draw(Frame& f, Renderer& r, const Character& who, vec3 neck, vec3 dir, float roll, float tilt, const Look& k, float morphP, float engine, vec3 hairWind, float paperYaw = 0) const {
        mat4 M = T(neck) * MeshBuilder::align(glm::normalize(dir)) * R(roll, Y);
        Material m; m.shine = 0.35f; m.soot = k.soot; m.outline = k.outline;
        if (morphP > 0) { m.kind = MORPH; m.morphP = morphP; m.morphCenter = vec3(neck.x, 0, neck.z); m.seed = 999; }
        f.add(body, M, m);
        if (morphP <= 0) { Material d; d.tex = r.tex("paper_taped"); d.texMode = 2; d.outline = 0; d.shadow = false; f.add(decal, M * R(paperYaw, Y), d); }
        if (k.head) who.drawHead(f, r, M * T(vec3(0, 0.25f, 0)) * R(-tilt, X), k, hairWind);
        if (engine > 0) {
            f.flames.push_back({&nozzle, M, 1.5f * engine, 0.12f * std::min(engine, 1.3f), 0.95f, -glm::normalize(dir)});
        }
    }
};
