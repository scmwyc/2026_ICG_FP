#pragma once
// The three sets: roof of the building, corridor, office
#include "renderer.h"

class Stage {
public:
    Mesh roof, facade, city, roofFloor, signQuad;
    Mesh corridor, doors, lamps, plate, poster, wall;
    Mesh room, desk, chair, shelf, monitor, books, windowGlass, plateBox;
    Mesh room404, doorLeaf, paper, paperBack, phone, mug, thumb;

    void init() { buildRoof(); buildCity(); buildCorridor(); buildWall(); buildOffice(); buildProps(); }

    // ---------------------------------------------------------------- draw
    void drawRoof(Frame& f, Renderer& r) const {
        Material m; m.outline = 2.2f; m.outlineMax = 0.03f;
        f.add(roof, mat4(1), m);
        Material g; g.outline = 0; f.add(roofFloor, mat4(1), g);
        m.outlineMax = 0.05f; m.outline = 1.4f; f.add(facade, mat4(1), m);
        m.shadow = false; m.outlineMax = 0.12f; m.outline = 1.2f; f.add(city, mat4(1), m);
        Material s; s.outline = 0; s.tex = r.tex("sign_building"); s.texMode = 1;
        f.add(signQuad, T(vec3(-13.0f, -11.6f, 9.62f)) * S(vec3(2.4f, 9.6f, 1)), s);
    }
    // open: how far the door of E405 (the neighbour of E404) is open, 0..1
    void drawCorridor(Frame& f, Renderer& r, float open = 0) const {
        Material m; m.outline = 0; f.add(corridor, mat4(1), m);
        Material d; d.outline = 2; f.add(doors, mat4(1), d);
        f.add(doorLeaf, T(vec3(1.45f, 0, doorZ(0) + 0.5f)) * R(-90, Y) * R(100 * open, Y), d);
        Material l; l.outline = 0; l.emissive = vec3(0.75f); l.shadow = false; f.add(lamps, mat4(1), l);
        for (int i = 0; i < 10; i++) {
            float z = doorZ(i); int side = i % 2 ? -1 : 1;
            // the signs stick out of the wall above the doors, readable from both ends of the corridor
            Material s; s.outline = 0; s.texMode = 1; s.tex = r.tex("sign_" + std::to_string(i == 9 ? 403 : 405 + i));
            mat4 M = T(vec3(side * 1.17f, 2.42f, z));
            f.add(plateBox, M * T(vec3(0, 0, 0.007f)) * S(vec3(0.62f)), Material());
            for (int k = 0; k < 2; k++) f.add(plate, M * R(180.f * k, Y) * T(vec3(0, 0, 0.012f)) * S(vec3(0.62f, 0.31f, 1)), s);
            s.tex = r.tex("poster" + std::to_string(i % 3));
            f.add(plate, T(vec3(-side * 1.488f, 1.75f, z + 0.4f)) * R(side * 90.f, Y) * S(vec3(0.62f, 0.85f, 1)), s);
        }
    }
    void drawWall(Frame& f, Renderer& r) const {
        Material w; w.kind = SHATTER; w.outline = 0; w.soot = f.tau > 1 ? 0.45f : 0; f.add(wall, mat4(1), w);
        if (f.tau <= 0) {
            Material s; s.outline = 0; s.texMode = 1; s.tex = r.tex("sign_404");
            f.add(plate, T(vec3(0, 2.52f, 0.012f)) * S(vec3(0.62f, 0.31f, 1)), s);         // above the door, like all the others
            s.tex = r.tex("away"); f.add(plate, T(vec3(0, 1.62f, 0.012f)) * R(-3, Z) * S(vec3(0.46f, 0.23f, 1)), s);
        }
    }
    // E405: warm, wooden furniture, the professor of the phone call. E404: blue walls, carpet, white furniture, a colleague who is away
    void drawOffice(Frame& f, Renderer& r, bool e405, bool ruined, float soot = 0) const {
        Material m; m.outline = 0; m.soot = soot; m.shadow = false; f.add(e405 ? room : room404, mat4(1), m);
        Material g; g.outline = 0; g.emissive = vec3(0.35f); g.shadow = false; f.add(windowGlass, mat4(1), g);
        Material o; o.outline = 2.2f; o.soot = soot; if (!e405) o.tint = vec3(1.25f, 1.62f, 2.15f);
        if (e405) {                             // name plate on the desk
            mat4 M = T(vec3(0.40f, 0.845f, -4.24f)) * R(-10, Y) * R(-14, X) * S(vec3(0.31f));
            Material s; s.outline = 0; s.texMode = 1; s.tex = r.tex("sign_405"); f.add(plate, M * S(vec3(1, 0.5f, 1)), s); f.add(plateBox, M);
        }
        if (!ruined) {
            f.add(desk, T(vec3(0, 0, -4.3f)), o); f.add(shelf, T(vec3(-3.65f, 0, -3.5f)), o); f.add(shelf, T(vec3(-3.65f, 0, -5.6f)), o);
            f.add(chair, T(vec3(0, 0, -5.15f)), o); f.add(monitor, T(vec3(0.80f, 0.76f, -4.45f)) * R(140, Y), o);
            f.add(books, T(vec3(-0.66f, 0.76f, -4.2f)), o);
        } else {
            f.add(desk, T(vec3(-2.1f, 0.72f, -4.9f)) * R(28, Y) * R(104, Z) * T(vec3(0, -0.38f, 0)), o);
            f.add(shelf, T(vec3(-3.65f, 0, -5.6f)), o);
            f.add(shelf, T(vec3(-3.0f, 0.03f, -2.9f)) * R(20, Y) * R(-64, Z), o);
            f.add(chair, T(vec3(2.3f, 0.32f, -3.6f)) * R(40, Y) * R(96, X), o);
            f.add(monitor, T(vec3(1.5f, 0.12f, -2.4f)) * R(-30, Y) * R(80, X), o); f.add(books, T(vec3(-1.35f, 0.0f, -2.4f)) * R(30, Y) * R(14, Z), o);
        }
    }
    static float doorZ(int i) { return 2.7f + 4.2f * i; }

private:
    void buildRoof() {
        MeshBuilder b; const vec3 wallC(0.90f, 0.84f, 0.74f), trim(0.66f, 0.48f, 0.38f);
        // parapet and railing
        for (int s = -1; s <= 1; s += 2) {
            b.color(wallC).box(vec3(0, 0.2f, s * 8.85f), vec3(30, 0.5f, 0.3f)); b.box(vec3(s * 14.85f, 0.2f, 0), vec3(0.3f, 0.5f, 17.4f));
            b.color(0.80f, 0.82f, 0.84f).box(vec3(0, 0.98f, s * 8.85f), vec3(30, 0.06f, 0.06f)); b.box(vec3(s * 14.85f, 0.98f, 0), vec3(0.06f, 0.06f, 17.4f));
            for (int i = 0; i <= 20; i++) b.box(vec3(-14.85f + i * 1.485f, 0.7f, s * 8.85f), vec3(0.045f, 0.54f, 0.045f));
        }
        // stair house
        b.color(wallC * 0.96f).box(vec3(-7, 1.5f, -3.5f), vec3(5, 3, 4)); b.color(trim).box(vec3(-7, 3.06f, -3.5f), vec3(5.4f, 0.18f, 4.4f));
        b.color(0.36f, 0.50f, 0.46f).box(vec3(-6, 1.05f, -1.48f), vec3(1.0f, 2.1f, 0.08f)); b.color(0.85f, 0.8f, 0.5f).box(vec3(-5.65f, 1.05f, -1.40f), vec3(0.07f, 0.2f, 0.07f));
        // stainless steel water tanks
        for (int i = 0; i < 2; i++) {
            vec3 c(5.0f + 2.9f * i, 0, -3.6f);
            b.color(0.55f, 0.57f, 0.60f); for (int k = 0; k < 4; k++) b.box(c + vec3(k & 1 ? .75f : -.75f, 0.45f, k & 2 ? .75f : -.75f), vec3(0.12f, 0.9f, 0.12f));
            b.box(c + vec3(0, 0.92f, 0), vec3(1.9f, 0.1f, 1.9f));
            b.at(T(c + vec3(0, 0.97f, 0))).color(0.83f, 0.87f, 0.90f);
            b.lathe({{0, 0}, {1.02f, 0}, {1.02f, 0.35f}, {1.06f, 0.40f}, {1.02f, 0.45f}, {1.02f, 1.05f}, {1.06f, 1.1f}, {1.02f, 1.15f}, {1.02f, 1.75f}, {0.6f, 2.05f}, {0.22f, 2.12f}, {0.22f, 2.25f}, {0, 2.25f}}, 28, false);
            b.at(mat4(1));
        }
        // air conditioners, pipes, antenna
        for (int i = 0; i < 4; i++) {
            vec3 c(-1.8f + i * 1.35f, 0.45f, -6.8f); b.color(0.88f, 0.89f, 0.88f).rbox(c, vec3(1.0f, 0.8f, 0.45f), 0.05f, 2);
            b.at(T(c + vec3(0.12f, 0, 0.24f)) * R(90, X)).color(0.30f, 0.33f, 0.37f).lathe({{0, -0.02f}, {0.29f, -0.02f}, {0.29f, 0.02f}, {0, 0.02f}}, 18, true); b.at(mat4(1));
        }
        b.color(0.7f, 0.3f, 0.26f).capsule(vec3(-8.6f, 3.1f, -4.5f), vec3(-8.6f, 6.6f, -4.5f), 0.05f, 0.035f, 8, 1);
        for (int i = 0; i < 3; i++) b.capsule(vec3(-9.3f + 0.15f * i, 5.2f + 0.45f * i, -4.5f), vec3(-7.9f - 0.15f * i, 5.2f + 0.45f * i, -4.5f), 0.03f, 0.03f, 6, 1);
        roof = b.build();

        MeshBuilder g; for (int i = 0; i < 30; i++) for (int j = 0; j < 18; j++) {
            g.color(vec3(0.63f, 0.66f, 0.64f) * (0.95f + 0.05f * ((i + j) & 1) + 0.03f * rnd(i * 40 + j)));
            g.quad(vec3(-15 + i, 0, -8 + j), X, -Z);
        }
        roofFloor = g.build();

        MeshBuilder w; w.color(wallC).box(vec3(0, -20.03f, 0), vec3(30, 40, 18));
        for (int fl = 0; fl < 11; fl++) {
            float y = -1.9f - 3.6f * fl;
            w.color(trim).box(vec3(0, y + 1.75f, 0), vec3(30.5f, 0.28f, 18.5f));
            for (int c = 0; c < 9; c++) {
                float x = -9.6f + 2.85f * c; int id = fl * 16 + c;
                w.color(0.93f, 0.93f, 0.92f).box(vec3(x, y, 9.02f), vec3(2.1f, 2.0f, 0.16f));
                vec3 gl = glm::mix(vec3(0.34f, 0.52f, 0.62f), vec3(0.62f, 0.80f, 0.86f), rnd(id, 1)); if (rnd(id, 2) > 0.86f) gl = vec3(1.0f, 0.86f, 0.52f);
                w.color(gl).box(vec3(x - 0.49f, y, 9.06f), vec3(0.92f, 1.8f, 0.14f)); w.box(vec3(x + 0.49f, y, 9.06f), vec3(0.92f, 1.8f, 0.14f));
                if (rnd(id, 3) > 0.62f) w.color(0.88f, 0.89f, 0.88f).box(vec3(x + 0.3f, y - 1.32f, 9.35f), vec3(0.95f, 0.6f, 0.55f));
            }
            for (int s = -1; s <= 1; s += 2) for (int c = 0; c < 5; c++) {
                w.color(0.93f, 0.93f, 0.92f).box(vec3(s * 15.02f, y, -6.4f + 3.2f * c), vec3(0.16f, 2.0f, 2.1f));
                w.color(0.42f, 0.60f, 0.70f).box(vec3(s * 15.06f, y, -6.4f + 3.2f * c), vec3(0.14f, 1.8f, 1.9f));
            }
        }
        w.color(0.45f, 0.12f, 0.12f).box(vec3(-13.0f, -6.8f, 9.3f), vec3(2.6f, 9.8f, 0.6f));
        facade = w.build();
        MeshBuilder q; q.quad(vec3(-0.5f, 0, 0), X, Y); signQuad = q.build();
        MeshBuilder p; p.quad(vec3(-0.5f, -0.5f, 0), X, Y); plate = p.build();
    }

    void buildCity() {
        MeshBuilder b; b.color(0.55f, 0.66f, 0.47f).quad(vec3(-400, -40, 400), vec3(800, 0, 0), vec3(0, 0, -800));
        vec3 pal[5] = {{0.86f, 0.80f, 0.72f}, {0.80f, 0.70f, 0.62f}, {0.74f, 0.79f, 0.82f}, {0.90f, 0.88f, 0.84f}, {0.72f, 0.60f, 0.54f}};
        for (int i = 0; i < 260; i++) {
            float x = rnd2(i, 1) * 190, z = -170 + rnd(i, 2) * 260, h = 8 + 22 * rnd(i, 3) * rnd(i, 8) + 4 * rnd(i, 9);
            if (fabs(x) < 25 && z > -20 && z < 72) { if (z > 26) h = std::min(h, 9.f); else continue; }
            vec3 s(9 + 9 * rnd(i, 4), h, 9 + 9 * rnd(i, 5)); vec3 c = pal[(int)(rnd(i, 6) * 5)];
            b.color(c).box(vec3(x, -40 + h / 2, z), s); b.color(c * 0.8f).box(vec3(x, -40 + h, z), vec3(s.x + 0.6f, 0.5f, s.z + 0.6f));
            for (float y = 2.2f; y < h - 1; y += 3.2f) b.color(0.45f, 0.58f, 0.66f).box(vec3(x, -40 + y, z), vec3(s.x + 0.1f, 1.3f, s.z + 0.1f));
            if (rnd(i, 7) > 0.5f) b.color(0.83f, 0.87f, 0.90f).box(vec3(x + s.x * 0.2f, -40 + h + 1.2f, z), vec3(2, 2, 2));
        }
        for (int i = 0; i < 170; i++) {
            float x = rnd2(i, 11) * 80, z = 12 + rnd(i, 12) * 62, s = 1.8f + 1.8f * rnd(i, 13);
            b.color(vec3(0.33f, 0.55f, 0.32f) * (0.85f + 0.3f * rnd(i, 14))).ellipsoid(vec3(x, -40 + s * 1.2f, z), vec3(s, s * 1.15f, s), 8, 6);
        }
        for (int i = 0; i < 9; i++) b.color(vec3(0.42f, 0.58f, 0.52f)).ellipsoid(vec3(-240 + i * 60, -42, -215 - 20 * rnd(i, 20)), vec3(60 + 20 * rnd(i, 21), 26 + 18 * rnd(i, 22), 30), 20, 12);
        city = b.build();
    }

    void doorAt(MeshBuilder& b, const mat4& M, bool leaf = true) {      // door in the xy plane, front = +z
        b.at(M).color(0.45f, 0.29f, 0.20f).box(vec3(0, 1.08f, 0), vec3(1.16f, 2.16f, 0.06f));
        if (!leaf) { b.color(0.98f, 0.86f, 0.62f).box(vec3(0, 1.04f, 0.004f), vec3(1.0f, 2.04f, 0.06f)); return; }     // light of the room behind
        b.color(0.66f, 0.43f, 0.28f).box(vec3(0, 1.04f, 0.02f), vec3(1.0f, 2.04f, 0.06f));
        b.color(0.74f, 0.86f, 0.88f).box(vec3(0, 1.55f, 0.03f), vec3(0.34f, 0.6f, 0.06f));
        b.color(0.90f, 0.82f, 0.52f).ellipsoid(vec3(0.40f, 1.0f, 0.09f), vec3(0.045f), 10, 6);
    }

    void buildCorridor() {
        const float L = 72, H = 3.1f, W = 1.5f; MeshBuilder b;
        for (int k = 0; k < (int)L; k++) {
            for (int i = 0; i < 3; i++) b.color(((i + k) & 1) ? vec3(0.80f, 0.79f, 0.74f) : vec3(0.68f, 0.69f, 0.67f)).quad(vec3(-W + i, 0, k + 1), X, -Z);
            for (int s = -1; s <= 1; s += 2) {
                vec3 e = s > 0 ? Z : -Z; float z0 = s > 0 ? k : k + 1;
                b.color(0.30f, 0.26f, 0.24f).quad(vec3(s * W, 0, z0), e, Y * 0.12f);
                b.color(0.47f, 0.68f, 0.58f).quad(vec3(s * W, 0.12f, z0), e, Y * 1.0f);
                b.color(0.32f, 0.52f, 0.44f).quad(vec3(s * W, 1.12f, z0), e, Y * 0.05f);
                b.color(0.93f, 0.92f, 0.87f).quad(vec3(s * W, 1.17f, z0), e, Y * (H - 1.17f));
            }
            b.color(0.88f, 0.88f, 0.86f).quad(vec3(-W, H, k), X * 2.f * W, Z);
        }
        corridor = b.build();
        MeshBuilder d; for (int i = 0; i < 10; i++) { int s = i % 2 ? -1 : 1; doorAt(d, T(vec3(s * 1.47f, 0, doorZ(i))) * R(s * -90.f, Y), i > 0); }
        for (int i = 0; i < 6; i++) {   // fire hydrant boxes
            float z = 7.0f + 8.4f * i; d.at(mat4(1)).color(0.84f, 0.18f, 0.16f).box(vec3(1.42f, 1.0f, z), vec3(0.16f, 0.9f, 0.6f)); d.color(0.95f, 0.95f, 0.93f).box(vec3(1.36f, 1.1f, z), vec3(0.08f, 0.3f, 0.4f));
        }
        doors = d.build();
        MeshBuilder q;                          // the only door that moves: origin at the hinge, closed = towards -x
        q.color(0.66f, 0.43f, 0.28f).box(vec3(-0.5f, 1.04f, 0.02f), vec3(1.0f, 2.04f, 0.05f)); q.color(0.74f, 0.86f, 0.88f).box(vec3(-0.5f, 1.55f, 0.02f), vec3(0.34f, 0.6f, 0.07f));
        for (int s = -1; s <= 1; s += 2) q.color(0.90f, 0.82f, 0.52f).ellipsoid(vec3(-0.90f, 1.0f, 0.02f + 0.06f * s), vec3(0.045f), 10, 6);
        doorLeaf = q.build();
        MeshBuilder l; l.color(1, 1, 0.95f); for (int i = 0; i < 24; i++) l.box(vec3(0, H - 0.04f, 1.6f + 3 * i), vec3(0.24f, 0.08f, 1.5f));
        lamps = l.build();
    }

    // the wall between corridor and office: a fine triangle grid, shatter.geom gives it a thickness and breaks it
    void buildWall() {
        const float s = 0.16f; const int nx = 50, ny = 20; MeshBuilder b;
        auto P = [&](int i, int j) {
            vec3 p(-4 + i * s, j * 0.155f, 0); bool edge = i == 0 || i == nx || j == 0 || j == ny;
            bool door = (i >= 21 && i <= 29 && j <= 15) || (i == 21 || i == 29);
            if (!edge && !door) p += vec3(rnd2(i * 100 + j, 1), rnd2(i * 100 + j, 2), 0) * s * 0.33f;
            return p;
        };
        for (int i = 0; i < nx; i++) for (int j = 0; j < ny; j++) {
            bool door = i >= 21 && i < 29 && j < 14, frame = i >= 21 && i < 29 && j == 14;
            vec3 c = door ? vec3(0.62f, 0.40f, 0.26f) : frame ? vec3(0.42f, 0.27f, 0.19f) : j < 7 ? vec3(0.47f, 0.68f, 0.58f) : vec3(0.93f, 0.92f, 0.87f);
            Vertex v[4]; vec3 p[4] = {P(i, j), P(i + 1, j), P(i + 1, j + 1), P(i, j + 1)};
            for (int k = 0; k < 4; k++) v[k] = {p[k], Z, vec3(0), c, vec2(0)};
            if ((i + j) & 1) { b.tri(v[0], v[1], v[2]); b.tri(v[0], v[2], v[3]); } else { b.tri(v[0], v[1], v[3]); b.tri(v[1], v[2], v[3]); }
        }
        wall = b.build();
    }

    Mesh buildRoom(vec3 w, vec3 floorC) {        // w: colour of the walls
        const float H = 3.1f, D = -7.5f; MeshBuilder b;
        for (int i = 0; i < 16; i++) for (int j = 0; j < 4; j++) b.color(floorC * (0.88f + 0.18f * rnd(i * 9 + j))).quad(vec3(-4 + i * 0.5f, 0, -0.1f + j * D / 4), X * 0.5f, Z * D * 0.25f);
        b.color(w).quad(vec3(-4, 0, 0), Z * D, Y * H, 8, 4); b.quad(vec3(4, 0, D), Z * -D, Y * H, 8, 4);
        b.quad(vec3(-4, 0, D), X * 8.f, Y * 0.95f); b.quad(vec3(-4, 2.5f, D), X * 8.f, Y * (H - 2.5f)); b.quad(vec3(-4, 0.95f, D), X * 1.6f, Y * 1.55f); b.quad(vec3(2.4f, 0.95f, D), X * 1.6f, Y * 1.55f);
        b.color(0.94f, 0.94f, 0.92f).quad(vec3(-4, H, D), X * 8.f, Z * -D);
        b.color(0.5f, 0.36f, 0.26f); for (int i = 0; i < 4; i++) b.box(vec3(-2.4f + 1.6f * i, 1.72f, D + 0.04f), vec3(0.09f, 1.6f, 0.12f)); b.box(vec3(0, 0.95f, D + 0.06f), vec3(5.0f, 0.09f, 0.2f)); b.box(vec3(0, 2.5f, D + 0.04f), vec3(5.0f, 0.09f, 0.12f));
        return b.build();
    }

    void buildOffice() {
        room = buildRoom(vec3(0.88f, 0.85f, 0.76f), vec3(0.70f, 0.52f, 0.36f)); room404 = buildRoom(vec3(0.60f, 0.75f, 0.88f), vec3(0.44f, 0.48f, 0.58f));
        const float D = -7.5f;
        MeshBuilder g; g.color(0.60f, 0.80f, 0.90f).quad(vec3(-2.4f, 0.95f, D - 0.02f), X * 4.8f, Y * 1.55f);
        for (int i = 0; i < 9; i++) g.color(0.40f, 0.62f, 0.40f).ellipsoid(vec3(-2.3f + i * 0.58f, 1.0f + 0.12f * rnd(i, 3), D - 0.01f), vec3(0.42f, 0.36f + 0.2f * rnd(i, 4), 0.004f), 12, 8);
        windowGlass = g.build();
        const vec3 wood(0.55f, 0.36f, 0.24f);
        MeshBuilder d; d.color(wood).rbox(vec3(0, 0.73f, 0), vec3(2.0f, 0.06f, 0.85f), 0.02f, 2); for (int s = -1; s <= 1; s += 2) d.color(wood * 0.85f).box(vec3(s * 0.82f, 0.35f, 0), vec3(0.3f, 0.70f, 0.75f)); d.box(vec3(0, 0.42f, 0.36f), vec3(1.4f, 0.56f, 0.04f));
        desk = d.build();
        MeshBuilder c; c.color(0.22f, 0.24f, 0.30f).rbox(vec3(0, 0.45f, 0), vec3(0.6f, 0.12f, 0.6f), 0.05f); c.rbox(vec3(0, 0.98f, -0.30f), vec3(0.62f, 0.95f, 0.12f), 0.05f); c.color(0.5f, 0.5f, 0.55f).capsule(vec3(0, 0.08f, 0), vec3(0, 0.4f, 0), 0.05f, 0.05f, 10, 1); c.box(vec3(0, 0.05f, 0), vec3(0.6f, 0.06f, 0.08f)); c.box(vec3(0, 0.05f, 0), vec3(0.08f, 0.06f, 0.6f));
        chair = c.build();
        MeshBuilder s; s.color(wood * 0.9f); for (int k = -1; k <= 1; k += 2) s.box(vec3(0, 1.15f, k * 0.95f), vec3(0.45f, 2.3f, 0.06f)); s.box(vec3(-0.2f, 1.15f, 0), vec3(0.04f, 2.3f, 1.9f)); for (int j = 0; j < 6; j++) s.color(wood * 0.9f).box(vec3(0, 0.04f + 0.44f * j, 0), vec3(0.45f, 0.05f, 1.9f));
        vec3 pal[5] = {{0.80f, 0.27f, 0.23f}, {0.22f, 0.42f, 0.62f}, {0.92f, 0.78f, 0.42f}, {0.32f, 0.55f, 0.42f}, {0.90f, 0.88f, 0.82f}};
        for (int j = 0; j < 5; j++) { float z = -0.88f; for (int i = 0; z < 0.80f; i++) { int id = j * 40 + i; float t = 0.05f + 0.05f * rnd(id, 1), h = 0.24f + 0.12f * rnd(id, 2); if (rnd(id, 4) > 0.12f) s.color(pal[(int)(rnd(id, 3) * 5)]).box(vec3(0.03f, 0.07f + 0.44f * j + h / 2, z + t / 2), vec3(0.28f, h, t * 0.92f)); z += t; } }
        shelf = s.build();
        MeshBuilder m; m.color(0.17f, 0.18f, 0.22f).rbox(vec3(0, 0.33f, 0), vec3(0.66f, 0.42f, 0.05f), 0.02f, 2); m.color(0.45f, 0.72f, 0.86f).box(vec3(0, 0.33f, 0.022f), vec3(0.60f, 0.36f, 0.02f)); m.color(0.17f, 0.18f, 0.22f).box(vec3(0, 0.07f, -0.02f), vec3(0.06f, 0.14f, 0.04f)); m.box(vec3(0, 0.01f, 0), vec3(0.26f, 0.02f, 0.18f));
        monitor = m.build();
        MeshBuilder k; for (int i = 0; i < 6; i++) k.at(R(20 * rnd2(i, 9), Y)).color(pal[(i * 2 + 1) % 5]).box(vec3(0, 0.03f + 0.052f * i, 0), vec3(0.34f, 0.048f, 0.25f)); books = k.build();
        MeshBuilder p; p.color(0.16f, 0.30f, 0.42f).box(vec3(0, 0, -0.012f), vec3(1.0f, 0.5f, 0.02f)); plateBox = p.build();
    }

    void buildProps() {
        MeshBuilder p; p.quad(vec3(-0.15f, 0, 0), X * 0.30f, Y * 0.424f, 18, 26); paper = p.build();
        MeshBuilder q; q.quad(vec3(-0.15f, 0, -0.003f), X * 0.30f, Y * 0.424f, 18, 26); paperBack = q.build();
        MeshBuilder t; t.color(0.969f, 0.804f, 0.675f).capsule(vec3(0), vec3(0, 0.085f, 0), 0.026f, 0.022f, 12, 2); thumb = t.build();
        MeshBuilder h; h.color(0.13f, 0.14f, 0.18f).rbox(vec3(0), vec3(0.075f, 0.15f, 0.018f), 0.009f, 2); h.color(0.50f, 0.78f, 0.95f).box(vec3(0, 0, 0.0085f), vec3(0.064f, 0.13f, 0.004f)); phone = h.build();
        MeshBuilder m; m.color(0.94f, 0.94f, 0.92f).lathe({{0, 0}, {0.045f, 0}, {0.050f, 0.01f}, {0.050f, 0.105f}, {0.043f, 0.105f}, {0.043f, 0.09f}}, 18, true); m.color(0.35f, 0.22f, 0.14f).lathe({{0.0439f, 0.090f}, {0, 0.091f}}, 18, true);
        m.color(0.86f, 0.24f, 0.22f).lathe({{0.0505f, 0.03f}, {0.0505f, 0.05f}}, 18, true); for (int i = 0; i < 6; i++) { float a = -PI / 2 + PI * i / 6, c = -PI / 2 + PI * (i + 1) / 6; m.color(0.94f, 0.94f, 0.92f).capsule(vec3(0.05f + 0.03f * cos(a), 0.053f + 0.03f * sin(a), 0), vec3(0.05f + 0.03f * cos(c), 0.053f + 0.03f * sin(c), 0), 0.008f, 0.008f, 6, 1); }
        mug = m.build();
    }
};
