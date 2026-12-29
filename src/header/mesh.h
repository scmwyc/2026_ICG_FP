#pragma once
// Procedural modelling: every object of the film is built from these primitives, no downloaded model is used.
#include "shader.h"
#include <glm/gtc/matrix_transform.hpp>
using glm::vec2; using glm::vec3; using glm::vec4; using glm::mat3; using glm::mat4;
using std::sin; using std::cos; using std::tan; using std::sqrt; using std::pow; using std::exp; using std::fabs;     // float versions

const float PI = 3.14159265f;

// deterministic pseudo random numbers: the same frame always gives the same picture
inline float rnd(int i, int k = 0) {
    unsigned x = (unsigned)i * 374761393u + (unsigned)k * 668265263u + 1274126177u;
    x = (x ^ (x >> 13)) * 1274126177u; x ^= x >> 16;
    return (x & 0xffffff) / 16777216.0f;
}
inline float rnd2(int i, int k = 0) { return rnd(i, k) * 2 - 1; }
inline float smooth(float a, float b, float x) { x = glm::clamp((x - a) / (b - a), 0.f, 1.f); return x * x * (3 - 2 * x); }
inline mat4 T(vec3 v) { return glm::translate(mat4(1), v); }
inline mat4 S(vec3 v) { return glm::scale(mat4(1), v); }
inline mat4 R(float deg, vec3 a) { return glm::rotate(mat4(1), glm::radians(deg), a); }
const vec3 X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);

struct Vertex { vec3 p, n, s, c; vec2 uv; };    // position, normal, outline direction, colour, texture coordinate

struct Mesh {
    GLuint vao = 0, vbo = 0; int count = 0;
    void upload(const std::vector<Vertex>& v) {
        count = (int)v.size();
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(Vertex), v.data(), GL_STATIC_DRAW);
        int size[5] = {3, 3, 3, 3, 2}, off = 0;
        for (int a = 0; a < 5; off += size[a++]) {
            glVertexAttribPointer(a, size[a], GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(off * sizeof(float)));
            glEnableVertexAttribArray(a);
        }
        glBindVertexArray(0);
    }
};

class MeshBuilder {
public:
    std::vector<Vertex> v;
    mat4 M = mat4(1);
    vec3 col = vec3(1);

    MeshBuilder& color(float r, float g, float b) { col = vec3(r, g, b); return *this; }
    MeshBuilder& color(vec3 c) { col = c; return *this; }
    MeshBuilder& at(const mat4& m) { M = m; return *this; }
    Mesh build() { Mesh m; m.upload(v); return m; }

    void tri(Vertex a, Vertex b, Vertex c) {
        if (glm::dot(glm::cross(b.p - a.p, c.p - a.p), a.n + b.n + c.n) < 0) std::swap(b, c);     // CCW from outside
        mat3 N = glm::transpose(glm::inverse(mat3(M)));
        Vertex* t[3] = {&a, &b, &c};
        for (Vertex* q : t) {
            q->p = vec3(M * vec4(q->p, 1)); q->n = glm::normalize(N * q->n);
            if (glm::dot(q->s, q->s) > 0) q->s = glm::normalize(N * q->s);
            v.push_back(*q);
        }
    }
    void quadV(const Vertex& a, const Vertex& b, const Vertex& c, const Vertex& d) { tri(a, b, c); tri(a, c, d); }

    // flat rectangle: corner o, edges e1 and e2, normal e1 x e2, texture (0,0) at o
    void quad(vec3 o, vec3 e1, vec3 e2, int n1 = 1, int n2 = 1) {
        vec3 n = glm::normalize(glm::cross(e1, e2));
        auto V = [&](int i, int j) { vec2 t((float)i / n1, (float)j / n2); return Vertex{o + e1 * t.x + e2 * t.y, n, vec3(0), col, t}; };
        for (int i = 0; i < n1; i++) for (int j = 0; j < n2; j++) quadV(V(i, j), V(i + 1, j), V(i + 1, j + 1), V(i, j + 1));
    }
    void box(vec3 c, vec3 size) {
        vec3 h = size * 0.5f;
        for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) {
            int b = (a + 1) % 3, d = (a + 2) % 3;
            Vertex q[4]; int sb[4] = {-1, 1, 1, -1}, sd[4] = {-1, -1, 1, 1};
            for (int i = 0; i < 4; i++) {
                vec3 k; k[a] = s; k[b] = sb[i]; k[d] = sd[i];
                vec3 n(0); n[a] = s;
                q[i] = {c + k * h, n, glm::normalize(k), col, vec2(0)};
            }
            quadV(q[0], q[1], q[2], q[3]);
        }
    }
    // box with rounded edges; k: steps in a rounded edge, m: steps in the flat part
    void rbox(vec3 c, vec3 size, float r, int k = 3, int m = 1) {
        vec3 h = size * 0.5f; r = std::min(r, std::min(h.x, std::min(h.y, h.z)));
        auto coords = [&](float hh) {
            std::vector<float> x;
            for (int i = 0; i < k; i++) x.push_back(-hh + r * (1 - tan(PI / 4 * (1 - (float)i / k))));
            for (int i = 0; i <= m; i++) x.push_back(-(hh - r) + 2 * (hh - r) * i / m);
            for (int i = k - 1; i >= 0; i--) x.push_back(hh - r * (1 - tan(PI / 4 * (1 - (float)i / k))));
            return x;
        };
        for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) {
            int b = (a + 1) % 3, d = (a + 2) % 3;
            auto xb = coords(h[b]), xd = coords(h[d]);
            auto V = [&](int i, int j) {
                vec3 p; p[a] = s * h[a]; p[b] = xb[i]; p[d] = xd[j];
                vec3 in = glm::clamp(p, -(h - r), h - r), n = glm::normalize(p - in);
                return Vertex{c + in + n * r, n, n, col, vec2(0)};
            };
            for (size_t i = 0; i + 1 < xb.size(); i++) for (size_t j = 0; j + 1 < xd.size(); j++)
                quadV(V(i, j), V(i + 1, j), V(i + 1, j + 1), V(i, j + 1));
        }
    }
    // keep(centre of the triangle, relative to c): lets us cut holes (hair cap)
    void ellipsoid(vec3 c, vec3 r, int nu = 24, int nv = 16, std::function<bool(vec3)> keep = nullptr) {
        auto V = [&](int i, int j) {
            float a = 2 * PI * i / nu, b = PI * j / nv - PI / 2;
            vec3 d(cos(b) * sin(a), sin(b), cos(b) * cos(a)), n = glm::normalize(d / r);
            return Vertex{c + d * r, n, n, col, vec2(0)};
        };
        for (int i = 0; i < nu; i++) for (int j = 0; j < nv; j++) {
            Vertex q[4] = {V(i, j), V(i + 1, j), V(i + 1, j + 1), V(i, j + 1)};
            if (keep && !keep((q[0].p + q[1].p + q[2].p + q[3].p) * 0.25f - c)) continue;
            if (j > 0) tri(q[0], q[1], q[2]);
            if (j < nv - 1) tri(q[0], q[2], q[3]);
        }
    }
    // surface of revolution around y; prof = (radius, y) from bottom to top. sub: extra rings per segment
    void lathe(const std::vector<vec2>& prof, int seg = 24, bool hard = false, std::function<vec3(float, float)> colf = nullptr, int sub = 1) {
        std::vector<vec2> pr;
        for (size_t i = 0; i + 1 < prof.size(); i++) for (int k = 0; k < sub; k++) pr.push_back(glm::mix(prof[i], prof[i + 1], (float)k / sub));
        pr.push_back(prof.back());
        int m = (int)pr.size();
        auto segN = [&](int i) { vec2 d = pr[i + 1] - pr[i]; return glm::normalize(vec2(d.y, -d.x) + vec2(1e-6f, 0)); };
        auto smoothN = [&](int i) { vec2 n(0); if (i > 0) n += segN(i - 1); if (i < m - 1) n += segN(i); return glm::normalize(n); };
        for (int j = 0; j + 1 < m; j++) for (int i = 0; i < seg; i++) {
            auto V = [&](int a, int b) {
                float t = 2 * PI * a / seg; vec3 d(sin(t), 0, cos(t));
                vec2 n = hard ? segN(j) : smoothN(b), s = smoothN(b);
                float ym = (pr[j].y + pr[j + 1].y) / 2, am = 2 * PI * (i + 0.5f) / seg;
                return Vertex{d * pr[b].x + Y * pr[b].y, d * n.x + Y * n.y, d * s.x + Y * s.y, colf ? colf(ym, am) : col, vec2((float)a / seg, (float)b / (m - 1))};
            };
            Vertex q[4] = {V(i, j), V(i + 1, j), V(i + 1, j + 1), V(i, j + 1)};
            if (pr[j].x > 1e-5f) tri(q[0], q[1], q[2]);
            if (pr[j + 1].x > 1e-5f) tri(q[0], q[2], q[3]);
        }
    }
    // capsule from a (radius ra) to b (radius rb)
    void capsule(vec3 a, vec3 b, float ra, float rb, int seg = 14, int sub = 3) {
        float len = glm::length(b - a); std::vector<vec2> p;
        for (int i = 0; i <= 4; i++) { float t = PI / 2 * i / 4; p.push_back({ra * sin(t), -ra * cos(t)}); }
        for (int i = 1; i < sub; i++) p.push_back({glm::mix(ra, rb, (float)i / sub), len * i / sub});
        for (int i = 0; i <= 4; i++) { float t = PI / 2 * i / 4; p.push_back({rb * cos(t), len + rb * sin(t)}); }
        p.front().x = p.back().x = 0;
        mat4 old = M; M = M * T(a) * align(glm::normalize(b - a)); lathe(p, seg); M = old;
    }
    // bent cone (a lock of hair); uv.x = 0 at the root, 1 at the tip: weight of the wind
    void spike(vec3 a, vec3 b, float r, vec3 bend = vec3(0), int seg = 5, int side = 6, float flat = 0.55f) {
        vec3 mid = (a + b) * 0.5f + bend, ax = glm::normalize(b - a);
        vec3 u = glm::normalize(glm::cross(ax, fabs(ax.y) < 0.9 ? Y : X)), w = glm::cross(ax, u);
        auto V = [&](int i, int j) {
            float t = (float)j / seg, g = 2 * PI * i / side, rr = r * pow(1 - t, 0.75f);
            vec3 c = (1 - t) * (1 - t) * a + 2 * t * (1 - t) * mid + t * t * b;
            vec3 n = u * cos(g) + w * sin(g) * flat, d = glm::normalize(u * cos(g) * flat + w * sin(g) + ax * 0.25f);
            return Vertex{c + n * rr, d, d, col, vec2(t, 0)};
        };
        for (int i = 0; i < side; i++) for (int j = 0; j < seg; j++) {
            tri(V(i, j), V(i + 1, j), V(i + 1, j + 1));
            if (j < seg - 1) tri(V(i, j), V(i + 1, j + 1), V(i, j + 1));
        }
    }
    // rotation that maps +y to d
    static mat4 align(vec3 d) {
        float c = d.y;
        if (c > 0.9999f) return mat4(1);
        if (c < -0.9999f) return R(180, X);
        return glm::rotate(mat4(1), acosf(c), glm::normalize(glm::cross(Y, d)));
    }
};
