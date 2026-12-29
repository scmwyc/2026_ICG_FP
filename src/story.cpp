#include "header/story.h"

// ---------------------------------------------------------------------------------------------- helpers
static vec3 shake(float t, float a) { return a * vec3(sin(t * 61) + sin(t * 37 + 1), sin(t * 53 + 2) + sin(t * 41), sin(t * 47 + 4)) * 0.5f; }
static float ease(float a, float b, float t) { return smooth(a, b, t); }

// a cloud of smoke balls born at the same moment
static void burst(Frame& f, int n, float age, vec3 o, vec3 bias, float speed, float size, float life, vec3 c1, vec3 c2, int seed, float floorY = -1e3f, bool flat = false) {
    if (age <= 0) return;
    for (int i = 0; i < n; i++) {
        float L = life * (0.6f + 0.6f * rnd(i, seed)); if (age > L) continue;
        float a = 2 * PI * rnd(i, seed + 1), y = rnd2(i, seed + 2), q = sqrt(1 - y * y);
        vec3 d(q * cos(a), y, q * sin(a)); if (flat) d = vec3(cos(a), 0.10f * rnd(i, seed + 2), sin(a));
        float k = 1 - exp(-3.2f * age);         // air drag
        vec3 p = o + (d * speed * (0.4f + 0.8f * rnd(i, seed + 3)) + bias) * k / 2.f + Y * 0.12f * age;
        float s = size * (0.5f + 0.8f * rnd(i, seed + 4)) * (0.35f + 0.65f * std::min(k * 1.5f, 1.f));
        p.y = std::max(p.y, floorY + s * 0.35f);
        f.puffs.push_back({p, s, vec3(0), rnd(i, seed + 5) * 6.28f, vec4(glm::mix(c1, c2, std::min(age / L * 2.0f, 1.f)), smooth(0.35f, 1.f, age / L))});
    }
}
// smoke left behind by a moving emitter
static void trail(Frame& f, int n, float t, float t0, float t1, const std::function<vec3(float)>& pos, vec3 vel, float size, float life, vec3 c1, vec3 c2, int seed) {
    for (int i = 0; i < n; i++) {
        float b = t0 + (t1 - t0) * (i + rnd(i, seed)) / n, age = t - b; if (age < 0 || age > life) continue;
        vec3 j(rnd2(i, seed + 1), rnd2(i, seed + 2), rnd2(i, seed + 3)); float k = 1 - exp(-3.f * age);
        f.puffs.push_back({pos(b) + (vel + j * size * 2.2f) * k, size * (0.55f + 0.5f * rnd(i, seed + 4)) * (0.4f + 1.0f * k), vec3(0), rnd(i, seed + 5) * 6.28f,
                           vec4(glm::mix(c1, c2, std::min(age / life * 3, 1.f)), smooth(0.3f, 1.f, age / life))});
    }
}
static void sparks(Frame& f, int n, float age, vec3 o, vec3 bias, float speed, float life, vec3 c, int seed, float size = 0.02f) {
    if (age <= 0) return;
    for (int i = 0; i < n; i++) {
        float L = life * (0.4f + 0.8f * rnd(i, seed)); if (age > L) continue;
        vec3 v = glm::normalize(vec3(rnd2(i, seed + 1), rnd2(i, seed + 2), rnd2(i, seed + 3)) + vec3(1e-3f)) * speed * (0.4f + rnd(i, seed + 4)) + bias;
        vec3 w = v - Y * 9.8f * age * 0.6f;
        f.sparks.push_back({o + v * age - Y * 2.9f * age * age, size, w * 0.045f, 0, vec4(c * 2.f, 1 - age / L)});
    }
}
static const vec3 FIRE(1.0f, 0.55f, 0.20f), SMOKE(0.80f, 0.77f, 0.76f), DARK(0.36f, 0.32f, 0.33f), DUST(0.80f, 0.74f, 0.66f);

void Story::init(Renderer& r) {
    R_ = &r; stage.init();
    student.reset(new Character(true));
    prof.reset(new Character(false));
    profB.reset(new Character(false, vec3(0.24f, 0.17f, 0.15f), vec3(0.62f, 0.42f, 0.30f), false));
    profC.reset(new Character(false, vec3(0.48f, 0.36f, 0.24f), vec3(0.40f, 0.36f, 0.56f), false));
}

void Story::setRoof(Frame& f, float rage) {
    f.rage = rage;
    f.lightColor = glm::mix(vec3(0.62f, 0.55f, 0.44f), vec3(0.74f, 0.38f, 0.26f), rage);
    f.ambSky = glm::mix(vec3(0.58f, 0.62f, 0.72f), vec3(0.44f, 0.33f, 0.44f), rage); f.ambGround = glm::mix(vec3(0.46f, 0.43f, 0.45f), vec3(0.32f, 0.20f, 0.27f), rage);
    f.fogColor = glm::mix(vec3(0.90f, 0.88f, 0.80f), vec3(0.52f, 0.20f, 0.18f), rage);
    f.redden = 0.25f * rage; f.shadowCenter = vec3(0, 1, 6); f.shadowR = 5;
    stage.drawRoof(f, *R_);
}
void Story::setIndoor(Frame& f) {
    f.sky = false; f.fogColor = vec3(0.86f, 0.88f, 0.86f); f.fogNear = 25; f.fogFar = 80;
    f.lightDir = glm::normalize(vec3(-0.35f, -0.9f, -0.30f)); f.lightColor = vec3(0.46f, 0.44f, 0.38f);
    f.ambSky = vec3(0.68f, 0.69f, 0.72f); f.ambGround = vec3(0.60f, 0.57f, 0.55f); f.shadowR = 5;
}
void Story::wind(Frame& f, float t, vec3 c, vec3 s, int lines, int leaves, float k) {
    for (int i = 0; i < lines; i++) {
        float per = 1.3f + 0.7f * rnd(i, 31), u = t / per + rnd(i, 32), ph = u - floor(u); int g = (int)floor(u) * 57 + i;
        vec3 p = c + s * vec3(-0.9f + 0.9f * rnd(g, 33), rnd2(g, 34), rnd2(g, 35));
        f.winds.push_back({p, 0.008f * s.x * (0.6f + 0.6f * rnd(g, 37)) * 0.5f, vec3(s.x * (0.9f + 0.5f * rnd(g, 36)), 0, 0), ph, vec4(1, 1, 1, 0.75f * k)});
    }
    for (int i = 0; i < leaves; i++) {
        float sp = 0.45f + 0.35f * rnd(i, 41), u = t * sp + rnd(i, 42), ph = u - floor(u); int g = (int)floor(u) * 91 + i;
        vec3 p = c + s * vec3(-1.3f + 2.6f * ph, rnd2(g, 43) + 0.25f * sin(ph * 9 + i), rnd2(g, 44));
        bool sheet = i % 4 == 0;                // every 4th one is an exam paper
        vec3 col = sheet ? vec3(0.98f, 0.97f, 0.92f) : glm::mix(vec3(0.52f, 0.62f, 0.25f), vec3(0.86f, 0.52f, 0.20f), rnd(i, 45));
        f.leaves.push_back({p, sheet ? 0.12f : 0.05f, vec3(t * 5 + i, t * 3.3f + i * 2, t * 4.1f * rnd(i, 46)), t * 9 + i, vec4(col, sheet ? 1.4f : 1.6f)});
    }
}
void Story::holdPhone(Frame& f, const Character& c, const Pose& p) {
    f.add(stage.phone, c.torso(p) * T(p.handR + vec3(-0.035f, 0.03f, 0.055f)) * R(-62, Y) * R(-16, Z) * S(vec3(1.25f)));
}
void Story::holdPaper(Frame& f, const Character& c, const Pose& p, float wave) {
    Material m; m.outline = 0; m.tex = R_->tex("paper"); m.texMode = 1; m.wave = wave; m.flat = true;
    f.add(stage.paper, c.torso(p) * T(p.handL + vec3(0.03f, 0.0f, 0.07f)) * R(-8, Z) * R(-14, X), m);
}
void Story::auraFlames(Frame& f, const Character& c, const Pose& p, float a) {
    if (a <= 0) return;
    for (auto& q : c.parts(p)) f.flames.push_back({q.first, q.second, 0.36f * a, 0.036f, 0.030f * std::min(a, 1.2f), glm::normalize(vec3(0.12f, 1, 0))});
    f.flames.push_back({&c.hair(), c.headM(p), 0.36f * a, 0.036f, 0.030f * std::min(a, 1.2f), glm::normalize(vec3(0.12f, 1, 0))});
}
void Story::eyeFlames(Frame& f, const Character& c, const mat4& H, float a) {
    if (a > 0) f.flames.push_back({&c.eyeDisc(), H, 0.15f * a, 0.013f, 0.24f, glm::normalize(vec3(0.25f, 1, 0) + vec3(H * vec4(0, 0, 0.35f, 0)))});
}

// ---------------------------------------------------------------------------------------------- timeline
void Story::build(float t, Frame& f) {
    const float FREEZE = 29.0f;
    float s = std::min(t, FREEZE);
    f.time = s;
    struct Shot { float end; void (Story::*fn)(float, Frame&); };
    static const Shot shots[] = {
        { 3.6f, &Story::shotRoofWide}, { 5.8f, &Story::shotPaper}, { 7.3f, &Story::shotFace}, {10.0f, &Story::shotPhone}, {12.9f, &Story::shotProfessor},
        {14.6f, &Story::shotRage}, {17.0f, &Story::shotTransform}, {18.1f, &Story::shotLaunch}, {19.3f, &Story::shotLoop}, {20.7f, &Story::shotCorridorSide},
        {22.0f, &Story::shotCorridorWitness}, {24.2f, &Story::shotImpact}, {25.5f, &Story::shotProud}, {26.2f, &Story::shotPlate}, {27.3f, &Story::shotOops},
        {28.3f, &Story::shotLockOn}, {1e9f, &Story::shotEnding}};
    for (auto& x : shots) if (s < x.end) { (this->*x.fn)(s, f); break; }

    if (t >= FREEZE) {                          // freeze frame + "to be continued"
        f.sepia = ease(FREEZE, FREEZE + 0.12f, t); f.zoomBlur = 0;
        f.flash = 0.7f * (1 - ease(FREEZE, FREEZE + 0.15f, t));
        float x = glm::mix(2.0f, 0.40f, 1 - pow(1 - ease(FREEZE + 0.05f, FREEZE + 0.40f, t), 2.f));
        f.overlays.push_back({R_->tex("tbc"), vec2(x, -0.67f), 0.16f, 1, 0});
    }
    f.fade = std::max(1 - ease(0, 0.4f, t), ease(29.7f, 30.0f, t));
}

// 1. a building, a very small person on the roof, a lot of wind
void Story::shotRoofWide(float t, Frame& f) {
    setRoof(f, 0); f.shadowR = 16;
    float k = ease(0.7f, 3.5f, t);
    f.eye = glm::mix(vec3(-5, 5, 45), vec3(-1.7f, 1.7f, 11.2f), k) + shake(t * 0.25f, 0.03f); f.target = glm::mix(vec3(-0.5f, -9.0f, 0), vec3(0.1f, 1.0f, 6), pow(k, 0.55f)); f.fov = glm::mix(46.f, 38.f, k);
    Pose p; p.pos = vec3(0, 0, 6); p.yaw = -10; p.wind = vec3(0.17f, 0.03f, 0); p.handL = vec3(0.17f, 0.17f, 0.30f); p.handR = vec3(-0.20f, 0.60f, 0.02f); p.lean = 3 + 2 * sin(t * 5);
    p.headPitch = 8; Look l; l.face = "face_worried"; l.outline = 2.2f;
    student->draw(f, *R_, p, l); holdPhone(f, *student, p); holdPaper(f, *student, p, 0.035f);
    wind(f, t, f.eye + (f.target - f.eye) * 0.55f, glm::mix(vec3(17, 9, 6), vec3(3.2f, 1.7f, 1.6f), k), 16, 46, 1);
}

// 2. what he is holding: 59.4
void Story::shotPaper(float t, Frame& f) {
    setRoof(f, 0); float u = t - 3.6f;
    Pose p; p.pos = vec3(0, 0, 6); p.yaw = 0; p.handL = vec3(0.13f, 0.29f, 0.36f); p.handR = vec3(-0.13f, 0.29f, 0.36f);
    Look l; l.face = "face_worried"; l.head = false; student->draw(f, *R_, p, l);
    vec3 c = p.pos + vec3(0, 0.93f, 0.40f);
    Material m; m.outline = 0; m.tex = R_->tex("paper"); m.texMode = 1; m.wave = 0.013f; m.shadow = false; m.emissive = vec3(0.32f);
    f.add(stage.paper, T(c + vec3(0, -0.09f, 0)) * R(180, Y) * R(-16, X), m);
    float k = ease(0.75f, 1.45f, u);
    vec3 eye = p.pos + vec3(0.02f, 1.36f, -0.24f), tg = c + vec3(0, glm::mix(0.115f, 0.035f, k), 0.02f);
    f.eye = glm::mix(eye, glm::mix(eye, tg, 0.42f), k) + shake(t * 0.4f, 0.003f); f.target = tg; f.fov = 42;
    if (u > 1.45f) f.zoomBlur = 0.07f * exp(-(u - 1.45f) * 7);
    wind(f, t, f.eye + vec3(0, -0.1f, 1.6f), vec3(1.6f, 0.8f, 0.6f), 6, 14, 0.9f);
}

// 3. about to explode ... but he needs the professor
void Story::shotFace(float t, Frame& f) {
    setRoof(f, 0); float u = t - 5.8f;
    bool angry = u > 0.45f;
    Pose p; p.pos = vec3(0, 0, 6); p.wind = vec3(0.13f, 0.03f, 0); p.headPitch = glm::mix(16.f, 2.f, ease(0.3f, 0.5f, u)); p.headRoll = angry ? 3 * sin(t * 47) * 0.5f : 0;
    p.handL = vec3(0.16f, 0.16f, 0.30f);
    Look l; l.face = angry ? "face_angry" : "face_blank";
    student->draw(f, *R_, p, l);
    f.eye = p.pos + vec3(-0.25f, 1.20f, glm::mix(1.35f, 1.02f, ease(0.4f, 1.4f, u))) + shake(t, angry ? 0.006f : 0.001f); f.target = p.pos + vec3(0, 1.25f, 0.1f); f.fov = 42;
    if (angry) {                                 // steam from the ears
        for (int s = -1; s <= 1; s += 2) trail(f, 26, t, 6.3f, 7.4f, [&](float) { return p.pos + vec3(s * 0.34f, 1.24f, 0); }, vec3(s * 0.5f, 0.16f, 0), 0.055f, 0.5f, vec3(1.25f), vec3(1.25f), 300 + s);
        f.zoomBlur = 0.10f * exp(-(u - 0.45f) * 9);
    }
    wind(f, t, p.pos + vec3(0, 1.3f, -1.2f), vec3(1.8f, 0.9f, 0.5f), 8, 12, 0.9f);
}

// 4. begging on the phone, bowing to someone who cannot see it
void Story::shotPhone(float t, Frame& f) {
    setRoof(f, 0); float u = t - 7.3f;
    float bow = pow(std::max(sin((u - 0.55f) * 5.2f), 0.f), 0.7f) * ease(0.5f, 0.7f, u) * (1 - ease(2.35f, 2.6f, u));
    Pose p; p.pos = vec3(0, 0, 6); p.yaw = -24; p.lean = 4 + 34 * bow; p.headPitch = 4 + 8 * bow; p.crouch = 0.03f * bow; p.wind = vec3(0.16f, 0.04f, 0.0f);
    p.handR = vec3(-0.21f, 0.60f, 0.02f); p.handL = vec3(0.27f, 0.08f + 0.03f * sin(t * 9), 0.33f);
    p.footL = vec3(0.13f, 0, 0.05f); p.footR = vec3(-0.13f, 0, -0.05f);
    Look l; l.face = (int)(t * 9) % 3 == 0 ? "face_worried" : (int)(t * 9) % 2 ? "face_talk0" : "face_talk1";
    student->draw(f, *R_, p, l); holdPhone(f, *student, p); holdPaper(f, *student, p, 0.05f);
    f.eye = p.pos + vec3(-0.55f + 0.25f * u, 1.0f, 2.55f - 0.12f * u) + shake(t * 0.2f, 0.01f); f.target = p.pos + vec3(0.12f, 0.88f, 0); f.fov = 40;
    // sweat drops
    for (int i = 0; i < 5; i++) { float ph = fmod(t * 1.7f + i * 0.21f, 1.f); vec3 h = vec3(student->headM(p) * vec4(0.26f - 0.1f * i, 0.24f, 0, 1)); f.sparks.push_back({h + vec3(0.25f * (i - 2) * ph, 0.35f * ph - 0.5f * ph * ph, 0), 0.010f, vec3(0.05f * (i - 2), 0.10f - 0.12f * ph, 0) * 0.8f, 0, vec4(0.35f, 0.6f, 0.9f, 1 - ph)}); }
    wind(f, t, p.pos + vec3(0, 1.1f, -0.9f), vec3(2.6f, 1.2f, 0.9f), 12, 26, 1);
}

// 5. the professor: listens, shakes his head, drinks tea, hangs up
void Story::shotProfessor(float t, Frame& f) {
    setIndoor(f); float u = t - 10.0f;
    stage.drawOffice(f, *R_, false); f.shadowCenter = vec3(0, 1, -4.6f);
    f.lightDir = glm::normalize(vec3(-0.45f, -0.8f, -0.45f));
    float no = ease(0.65f, 0.8f, u) * (1 - ease(1.45f, 1.6f, u)), sip = ease(1.55f, 1.75f, u) * (1 - ease(2.1f, 2.3f, u)), hang = ease(2.25f, 2.5f, u);
    Pose p; p.pos = vec3(0, 0.02f, -5.0f); p.crouch = 0.06f; p.footL = vec3(0.12f, 0, 0.3f); p.footR = vec3(-0.12f, 0, 0.3f);
    p.headYaw = no * 26 * sin((u - 0.65f) * 15) + 4; p.headPitch = 3 - 12 * sip + 8 * hang; p.headRoll = -4 * (1 - hang);
    p.handR = glm::mix(vec3(-0.21f, 0.60f, 0.02f), vec3(-0.26f, 0.30f, 0.33f), hang); p.handL = glm::mix(vec3(0.24f, 0.29f, 0.32f), vec3(0.055f, 0.50f, 0.33f), sip);
    Look l; l.face = sip > 0.3f ? "prof_sip" : no > 0.2f ? "prof_sip" : u < 0.35f ? "prof_calm" : hang > 0.4f ? "prof_sip" : (int)(t * 8) % 2 ? "prof_talk" : "prof_calm";
    prof->draw(f, *R_, p, l);
    if (hang < 0.95f) holdPhone(f, *prof, p); else f.add(stage.phone, T(vec3(-0.30f, 0.775f, -4.52f)) * R(90, X));
    vec3 cup = vec3(prof->torso(p) * vec4(p.handL + vec3(-0.05f, 0.0f, 0.03f), 1));
    f.add(stage.mug, T(cup) * R(-50 * sip, X) * T(vec3(0, -0.05f, 0)) * R(-35, Y));
    float k = ease(0, 2.8f, u); f.eye = glm::mix(vec3(-0.10f, 1.34f, -2.55f), vec3(-0.12f, 1.26f, -3.05f), k); f.target = vec3(0.02f, 1.10f, -4.9f); f.fov = 40;
}

// 6. the line is dead. So is his patience
void Story::shotRage(float t, Frame& f) {
    float u = t - 12.9f, rg = ease(0.6f, 1.2f, u);
    setRoof(f, rg);
    Pose p; p.pos = vec3(0, 0, 6); p.wind = glm::mix(vec3(0.13f, 0.03f, 0), vec3(0.03f, 0.16f, 0), rg); p.headPitch = glm::mix(3.f, 9.f, rg); p.handR = vec3(-0.21f, 0.60f, 0.02f);
    p.handR = glm::mix(p.handR, vec3(-0.27f, 0.0f, 0.1f), ease(0.4f, 0.7f, u)); if (rg > 0.3f) p.headRoll = 1.5f * sin(t * 51);
    Look l; l.face = rg > 0.25f ? "face_rage" : "face_blank"; l.eyeGlow = rg;
    student->draw(f, *R_, p, l); if (u < 0.6f) holdPhone(f, *student, p);
    float k = ease(0.7f, 1.6f, u);
    f.eye = p.pos + vec3(0.05f, 1.22f, glm::mix(1.45f, 0.78f, k)) + shake(t, 0.010f * rg); f.target = p.pos + vec3(0, glm::mix(1.24f, 1.27f, k), 0.1f); f.fov = 42;
    eyeFlames(f, *student, student->headM(p), rg * 1.1f);
    if (rg > 0) f.flames.push_back({&student->hair(), student->headM(p), 0.22f * rg, 0.024f, 0.035f, glm::normalize(vec3(0.1f, 1, 0))});
    f.pointPos = p.pos + vec3(0, 1.1f, 0.7f); f.pointColor = vec3(0.7f, 0.26f, 0.06f) * rg * (0.85f + 0.15f * sinf(t * 40)); f.pointRadius = 1.3f;
    f.zoomBlur = u > 0.75f ? 0.16f * exp(-(u - 0.75f) * 7) : 0; f.vignette = 0.35f + 0.35f * rg;
    if (rg < 0.6f) wind(f, t, p.pos + vec3(0, 1.3f, -1.2f), vec3(1.8f, 0.9f, 0.5f), 6, 8, 0.8f * (1 - rg));
}

// 7. smashes the phone, burns, turns into a missile
void Story::shotTransform(float t, Frame& f) {
    setRoof(f, 1); float u = t - 14.6f;
    float smash = ease(0.12f, 0.24f, u), mS = ease(0.85f, 1.75f, u), mM = 1 - ease(1.15f, 2.1f, u);
    mS = glm::clamp((u - 0.80f) / 0.95f, 0.f, 1.f); mM = 1 - glm::clamp((u - 1.20f) / 0.95f, 0.f, 1.f);
    float rise = 0.70f * ease(0.9f, 1.9f, u);
    Pose p; p.pos = vec3(0, rise, 6); p.yaw = 8; p.lean = 10 * smash - 14 * ease(0.5f, 0.8f, u); p.crouch = 0.10f * smash * (1 - ease(0.45f, 0.75f, u));
    p.handR = glm::mix(vec3(-0.28f, 0.72f, -0.05f), vec3(-0.20f, 0.02f, 0.30f), smash); p.handL = vec3(0.30f, 0.05f, 0.12f);
    float open = ease(0.5f, 0.8f, u); p.handR = glm::mix(p.handR, vec3(-0.46f, 0.16f, 0.05f), open); p.handL = glm::mix(p.handL, vec3(0.46f, 0.16f, 0.05f), open);
    p.footL = vec3(0.17f, 0, 0); p.footR = vec3(-0.17f, 0, 0); p.wind = vec3(0.02f, 0.17f, 0); p.headPitch = -6 * open;
    Look l; l.face = "face_rage"; l.eyeGlow = 1; l.morphP = mS; l.body = mS < 1; l.head = false;
    if (l.body) student->draw(f, *R_, p, l);
    mat4 H = student->headM(p); Look h = l; h.head = true;
    vec3 neck = p.pos + vec3(0, 0.99f, 0);
    if (mM < 1) missile.draw(f, *R_, *student, neck, Y, 25, 0, Look{"face_rage", 0, 1, false}, mM, 0, p.wind);
    mat4 H2 = T(neck + vec3(0, 0.25f, 0)) * R(25, Y); float q = ease(0.9f, 1.6f, u);
    mat4 Hm = q >= 1 ? H2 : q <= 0 ? H : T(glm::mix(vec3(H[3]), vec3(H2[3]), q)) * R(glm::mix(p.yaw, 25.f, q), Y);
    student->drawHead(f, *R_, Hm, h, p.wind); eyeFlames(f, *student, Hm, 1.1f);
    // phone: thrown to the ground
    if (u < 0.24f) holdPhone(f, *student, p);
    vec3 hit = vec3(-0.18f, 0.02f, 6.55f);
    sparks(f, 40, u - 0.24f, hit, vec3(0, 2.0f, 0.3f), 2.2f, 0.5f, vec3(1, 0.8f, 0.4f), 60, 0.012f); burst(f, 16, u - 0.24f, hit, vec3(0, 0.3f, 0), 1.6f, 0.13f, 0.5f, DUST, DUST, 61, 0, true);
    for (int i = 0; i < 9; i++) { float a = u - 0.24f; if (a > 0) { vec3 v(1.6f * rnd2(i, 70), 2.f + rnd(i, 71), 1.2f * rnd2(i, 72)); vec3 q2 = hit + v * a - Y * 4.9f * a * a; if (q2.y > 0) f.add(stage.phone, T(q2) * R(a * 900 * rnd2(i, 73), glm::normalize(vec3(1, rnd(i, 74), 0.3f))) * S(vec3(0.42f)) , Material()); } }
    // burning, whirlwind, shock wave
    float aura = ease(0.45f, 0.85f, u) * (1 - ease(1.55f, 2.0f, u));
    auraFlames(f, *student, p, aura * 1.25f);
    f.flames.push_back({&student->hair(), Hm, 0.28f, 0.030f, 0.035f * ease(0.5f, 0.8f, u), glm::normalize(vec3(0.1f, 1, 0))});
    burst(f, 60, u - 0.5f, vec3(0, 0.05f, 6), vec3(0), 7.0f, 0.34f, 0.9f, DUST, DUST * 0.9f, 80, 0, true); burst(f, 80, u - 1.95f, vec3(0, 0.05f, 6), vec3(0), 9.0f, 0.42f, 0.9f, vec3(1, 0.86f, 0.7f), DUST, 90, 0, true);
    for (int i = 0; i < 70; i++) {
        float ph = fmod(t * (0.9f + 0.6f * rnd(i, 95)) + rnd(i, 96), 1.f), a = ph * 7 + i, r = 0.5f + 0.9f * rnd(i, 97) - 0.3f * ph; vec3 q3(r * cos(a), ph * 2.6f, r * sin(a));
        f.sparks.push_back({p.pos * vec3(1, 0, 1) + q3, 0.012f, vec3(-sin(a) * r * 0.22f, 0.10f, cos(a) * r * 0.22f), 0, vec4(2.0f, 0.9f, 0.25f, sin(ph * PI) * ease(0.4f, 0.8f, u))});
    }
    f.pointPos = p.pos + vec3(0, 0.9f, 0.9f); f.pointColor = vec3(1.0f, 0.42f, 0.10f) * (0.4f + 0.9f * aura) * (0.85f + 0.15f * sinf(t * 43)); f.pointRadius = 3.2f;
    float a = glm::radians(glm::mix(-30.f, 24.f, ease(0.3f, 2.3f, u))), d = 2.6f;
    f.eye = p.pos * vec3(1, 0, 1) + vec3(sin(a) * d, glm::mix(0.55f, 0.75f, u / 2.4f), cos(a) * d) + shake(t, 0.012f + 0.02f * aura); f.target = p.pos * vec3(1, 0, 1) + vec3(0, 0.95f + rise * 0.55f, 0); f.fov = 52;
    f.flash = 0.75f * exp(-fabs(u - 1.95f) * 14); f.zoomBlur = 0.10f * exp(-fabs(u - 1.95f) * 6) + (u > 0.5f ? 0.08f * exp(-(u - 0.5f) * 8) : 0); f.vignette = 0.6f;
    f.shadowR = 4;
}

// 8. ignition, seen from the floor
void Story::shotLaunch(float t, Frame& f) {
    setRoof(f, 1); float u = t - 17.0f, a = std::max(u - 0.35f, 0.f);
    vec3 neck = vec3(0, 1.72f + 26 * a * a, 6) + (a > 0 ? vec3(0) : shake(t, 0.016f));
    missile.draw(f, *R_, *student, neck, Y, 25, 0, Look{"face_rage", 0, 1}, 0, ease(0.05f, 0.3f, u) * (1 + a), vec3(0.02f, 0.17f - 0.4f * std::min(a * 3, 1.f), 0));
    eyeFlames(f, *student, T(neck + vec3(0, 0.25f, 0)) * R(25, Y), 1);
    burst(f, 90, u - 0.10f, vec3(0, 0.1f, 6), vec3(0), 7.5f, 0.55f, 1.6f, vec3(1.0f, 0.80f, 0.55f), SMOKE, 110, 0, true); burst(f, 110, u - 0.38f, vec3(0, 0.2f, 6), vec3(0, 0.4f, 0), 10.5f, 0.75f, 1.8f, vec3(1.0f, 0.74f, 0.45f), SMOKE, 120, 0, true);
    trail(f, 60, t, 17.38f, 18.2f, [&](float b) { float q = b - 17.35f; return vec3(0, 0.0f + 26 * q * q, 6); }, vec3(0, -0.6f, 0), 0.32f, 1.2f, vec3(1.0f, 0.78f, 0.5f), SMOKE, 130);
    sparks(f, 80, u - 0.30f, vec3(0, 0.15f, 6), vec3(0, 1, 0), 6.0f, 0.7f, vec3(1, 0.6f, 0.2f), 140);
    f.pointPos = neck - vec3(0, 2.0f, -0.3f); f.pointColor = vec3(1.3f, 0.6f, 0.18f) * ease(0.05f, 0.25f, u); f.pointRadius = 5;
    f.eye = vec3(1.15f, 0.32f, 8.25f) + shake(t, 0.03f * ease(0.1f, 0.4f, u)); f.target = vec3(0, glm::mix(1.15f, neck.y - 0.6f, ease(0.4f, 0.75f, u)), 6); f.fov = 58; f.vignette = 0.5f;
}

// 9. a loop, straight back into his own building
void Story::shotLoop(float t, Frame& f) {
    setRoof(f, 1); float u = (t - 18.1f) / 1.0f;
    auto path = [](float s) { s = glm::clamp(s, 0.f, 1.f); float r = 1 - s; vec3 a(0, 0, 6), b(-3, 17, 8), c(14, 13, 27), d(3.6f, -5.4f, 8.6f); return r * r * r * a + 3 * r * r * s * b + 3 * r * s * s * c + s * s * s * d; };
    auto warp = [](float s) { return pow(glm::clamp(s, 0.f, 1.f), 1.25f); };
    vec3 p = path(warp(u)), d = glm::normalize(path(warp(u) + 0.01f) - path(warp(u) - 0.01f) + vec3(1e-4f));
    if (u < 1) missile.draw(f, *R_, *student, p, d, 180, 90, Look{"face_rage", 0, 1}, 0, 1.6f, -d * 0.2f);
    trail(f, 300, t, 18.1f, 19.1f, [&](float b) { return path(warp(b - 18.1f)) ; }, vec3(0.3f, 0, 0), 0.72f, 1.6f, vec3(1.0f, 0.72f, 0.42f), SMOKE, 150);
    float h = t - 19.1f; burst(f, 90, h, path(1), vec3(0, 1, 5), 16, 1.9f, 0.9f, FIRE * 1.6f, vec3(0.8f, 0.35f, 0.2f), 160); sparks(f, 80, h, path(1), vec3(0, 2, 6), 10, 0.8f, vec3(1, 0.7f, 0.3f), 170, 0.06f);
    f.eye = vec3(-13, 1.5f, 35) + shake(t, h > 0 ? 0.35f : 0.05f); f.target = glm::mix(vec3(0.5f, 4.5f, 8), vec3(1.5f, -2.0f, 8), ease(0.35f, 0.9f, u)); f.fov = 50; f.vignette = 0.5f;
    f.flash = h > 0 ? 0.6f * exp(-h * 16) : 0;
}

static float missileZ(float t) { return 0.35f + 24 * (22.0f - t); }

void Story::flyingMissile(Frame& f, float t, float z, float engine) {
    vec3 n(0.03f * sin(t * 23), 1.42f + 0.03f * sin(t * 31), z);
    missile.draw(f, *R_, *student, n, -Z, 180 + 7 * sin(t * 9), 90, Look{"face_rage", 0, 1}, 0, engine, vec3(0, 0.02f, 0.22f));
    f.flames.push_back({&student->eyeDisc(), T(n) * MeshBuilder::align(-Z) * R(180, Y) * T(vec3(0, 0.25f, 0)) * R(-90, X), 0.22f, 0.018f, 0.38f, glm::normalize(vec3(0, 0.35f, 1))});
    trail(f, 90, t, t - 0.75f, t, [&](float b) { return vec3(0, 1.42f, z + 24 * (t - b) + 1.7f); }, vec3(0, 0.1f, 0), 0.30f, 0.75f, vec3(1.0f, 0.75f, 0.45f), SMOKE, 200 + (int)(t * 60) % 1);
    f.pointPos = n + vec3(0, 0.2f, 1.9f); f.pointColor = vec3(1.0f, 0.48f, 0.15f); f.pointRadius = 4;
}

// 10. corridor, next to his face
void Story::shotCorridorSide(float t, Frame& f) {
    setIndoor(f); float u = t - 19.3f, z = missileZ(t); f.shadowCenter = vec3(0, 1, z);
    stage.drawCorridor(f, *R_); stage.drawWall(f, *R_); flyingMissile(f, t, z, 1.1f);
    f.eye = glm::mix(vec3(-0.80f, 1.58f, z - 1.75f), vec3(-1.12f, 1.36f, z - 0.75f), ease(0, 1.3f, u)) + shake(t, 0.022f); f.target = vec3(0.10f, 1.42f, z + 0.15f); f.fov = 58; f.roll = 5 * sin(t * 3);
    for (int i = 0; i < 90; i++) {
        float a = rnd(i, 210) * 6.28f, r = 0.75f + 0.6f * rnd(i, 211), ph = fmod(t * 4.0f + rnd(i, 212), 1.f);
        f.sparks.push_back({vec3(glm::clamp(r * cosf(a), -1.4f, 1.4f), 1.45f + r * sin(a), z - 4 + 9 * ph), 0.006f, vec3(0, 0, 1.6f), 0, vec4(vec3(0.55f), 0.8f)});
    }
    for (int i = 0; i < 24; i++) { float ph = fmod(t * 1.4f + rnd(i, 220), 1.f); f.leaves.push_back({vec3(rnd2(i, 221) * 1.2f, 0.5f + 2 * rnd(i, 222), z - 2 + 9 * ph), 0.11f, vec3(t * 9 + i, t * 7 + i, i), t * 9 + i, vec4(0.98f, 0.97f, 0.92f, 1.4f)}); }
    f.zoomBlur = 0.05f; f.vignette = 0.5f;
}

// 11. the witness: it comes, it passes, it is gone
void Story::shotCorridorWitness(float t, Frame& f) {
    setIndoor(f); float z = missileZ(t); f.shadowCenter = vec3(0, 1, glm::clamp(z, 0.f, 12.f)); f.shadowR = 6;
    stage.drawCorridor(f, *R_); stage.drawWall(f, *R_); flyingMissile(f, t, z, 1.3f);
    f.eye = vec3(-1.02f, 1.22f, 5.2f); float near = exp(-fabs(z - 5.2f) * 0.10f);
    float k = ease(21.66f, 21.88f, t); float ang = glm::radians(180 * k);        // whip pan
    f.target = f.eye + vec3(0.16f + sin(ang) * 1.2f, 0.03f, cos(ang)); f.eye += shake(t, 0.05f * near);
    f.fov = 60; f.zoomBlur = 0.03f + 0.10f * near * (k > 0 && k < 1 ? 1 : 0.3f); f.vignette = 0.5f;
    for (int i = 0; i < 26; i++) { float a = std::max(t - 21.72f + (rnd(i, 231) * 4) / 24, 0.f); vec3 s(rnd2(i, 232) * 1.3f, 0.3f + 2.0f * rnd(i, 233), 9 * rnd(i, 234) + 0.8f); f.leaves.push_back({s + vec3(rnd2(i, 235), 1.2f * rnd(i, 236), -3 * rnd(i, 237)) * a * 2.f, 0.10f, vec3(a * 12 + i, a * 9 + i, i), a * 20 + i, vec4(0.98f, 0.97f, 0.92f, a > 0 ? 1.4f : 1.4f)}); if (a <= 0) f.leaves.pop_back(); }
}

// 12. inside the office, slow motion
void Story::shotImpact(float t, Frame& f) {
    setIndoor(f); float u = t - 22.0f; f.shadowCenter = vec3(0, 1, -2.5f); f.shadowR = 6;
    float slow = u < 0.95f ? 0.02f + 0.36f * u : 0.362f + 1.2f * (u - 0.95f);
    f.tau = slow; stage.drawCorridor(f, *R_); stage.drawOffice(f, *R_, u > 1.05f, 0); stage.drawWall(f, *R_);
    float z = 0.35f - 2.6f * u;
    if (u < 0.98f) {
        vec3 n(0, 1.42f, z); missile.draw(f, *R_, *student, n, -Z, 180 + 30 * u, 90, Look{"face_rage", 0, 1}, 0, 0.9f, vec3(0, 0.02f, 0.2f));
        f.flames.push_back({&student->eyeDisc(), T(n) * MeshBuilder::align(-Z) * R(180 + 30 * u, Y) * T(vec3(0, 0.25f, 0)) * R(-90, X), 0.24f, 0.018f, 0.38f, glm::normalize(vec3(0, 0.35f, 1))});
        f.pointPos = vec3(0, 1.5f, 0.5f); f.pointColor = vec3(1.2f, 0.6f, 0.2f); f.pointRadius = 4.5f;
    }
    burst(f, 60, slow * 1.6f, vec3(0, 1.3f, -0.1f), vec3(0, 0, -1.5f), 5.0f, 0.34f, 1.1f, DUST, DUST * 0.9f, 240, 0);
    sparks(f, 70, slow, vec3(0, 1.4f, -0.1f), vec3(0, 0.5f, -5), 5, 0.9f, vec3(1, 0.7f, 0.3f), 250);
    float e = u - 0.95f; vec3 o(0, 1.1f, -2.4f);
    burst(f, 150, e, o, vec3(0, 0.6f, -1.5f), 15, 0.95f, 0.75f, FIRE * 2.0f, vec3(0.95f, 0.36f, 0.12f), 260, 0); burst(f, 190, e - 0.10f, o, vec3(0, 0.8f, -2), 17, 1.15f, 2.6f, vec3(0.75f, 0.42f, 0.24f), DARK, 270, 0); burst(f, 120, e - 0.35f, o, vec3(0, 0.5f, -3), 16, 1.2f, 3.0f, DUST, DUST, 280, 0);
    sparks(f, 160, e, o, vec3(0, 2, -3), 12, 0.9f, vec3(1, 0.6f, 0.2f), 290, 0.03f);
    if (e > 0) { f.pointPos = o; f.pointColor = vec3(2.2f, 1.1f, 0.4f) * exp(-e * 3.0f); f.pointRadius = 9; }
    for (int i = 0; i < 60; i++) { float a = std::max(e, 0.f); if (a > 0) f.leaves.push_back({o + glm::normalize(vec3(rnd2(i, 301), rnd(i, 302), rnd2(i, 303) - 0.5f)) * (1 - exp(-2 * a)) * 4.f * rnd(i, 304), 0.12f, vec3(a * 8 + i, a * 6 + i, i), a * 9 + i, vec4(0.98f, 0.96f, 0.90f, 1.4f)}); }
    f.eye = vec3(-0.45f + 0.25f * u, 1.45f, -4.95f) + shake(t, e > 0 ? 0.16f * exp(-e * 2.5f) : 0.012f); f.target = vec3(0, 1.40f, 0); f.fov = 62; f.roll = -4;
    f.impactFrame = (u < 0.07f || (e > 0 && e < 0.07f)) ? 1 : 0; f.flash = e > 0.07f ? 0.9f * exp(-(e - 0.07f) * 7) : 0; f.zoomBlur = e > 0 ? 0.14f * exp(-e * 4) : 0; f.vignette = 0.5f;
}

static const vec3 RUIN_LIGHT = glm::normalize(vec3(-0.40f, -0.75f, 0.50f));       // the light comes from the broken side of the room
static void ruins(Frame& f, float t, float dust) {
    f.tau = 6; f.lightColor = vec3(0.50f, 0.46f, 0.38f);
    trail(f, 26, t, 23.0f, 29.0f, [](float b) { int i = (int)(b * 1000); return vec3(rnd2(i, 1) * 3.2f, 0.1f, -1.0f - 5 * rnd(i, 2)); }, vec3(0.1f, 0.9f, 0), 0.10f, 1.7f, DUST, SMOKE, 320);
    burst(f, (int)(150 * dust), t - 22.95f, vec3(0, 0.8f, -2.4f), vec3(0, 0.6f, 0), 13, 0.75f, 2.4f, DUST, DUST, 330, 0);
    for (int i = 0; i < 24; i++) {      // exam papers rain down
        float a = t - 23.2f, y = 3.0f + 1.6f * rnd(i, 341) - 0.75f * a - 0.0f; if (y < 0.02f) y = 0.02f; bool air = y > 0.021f;
        f.leaves.push_back({vec3(rnd2(i, 342) * 3 + (air ? 0.25f * sin(t * 3 + i) : 0), y, -6.3f * rnd(i, 343) - 0.5f), 0.12f, air ? vec3(1.2f + 0.5f * sin(t * 4 + i), t + i, 0.4f * sin(t * 5 + i)) : vec3(1.57f, i, 0), air ? sinf(t * 6 + i) : 0.f, vec4(0.98f, 0.96f, 0.90f, 1.4f)});
    }
}

// the professors look through the hole
void Story::crowd(Frame& f, float t, float t0, bool calm) {
    struct M { const Character* c; vec3 from, to; const char* face; float d, yaw; };
    M m[3] = {{profB.get(), {0.10f, 0, 4.4f}, {0.06f, 0, 0.62f}, "prof2_shock", 0.0f, 166}, {prof.get(), {1.0f, 0, 4.2f}, {1.12f, 0, 0.62f}, "prof_calm", 0.40f, 194}, {profC.get(), {0.5f, 0, 5.4f}, {0.60f, 0, 1.20f}, "prof3_shock", 0.18f, 180}};
    for (int i = 0; i < 3; i++) {
        float k = ease(t0 + m[i].d, t0 + m[i].d + 0.45f, t); if (k <= 0) continue; Pose p; p.pos = glm::mix(m[i].from, m[i].to, k); p.pos.y += 0.05f * fabs(sin(k * 12.566f)); p.yaw = m[i].yaw; p.lean = 9; p.headRoll = i == 1 ? 6.f : -7.f + 4 * i;
        Look l; l.face = m[i].face; l.outline = 2.2f;
        if (i == 1) {
            float sip = calm ? ease(t0 + 1.15f, t0 + 1.35f, t) : 0; p.handL = glm::mix(vec3(0.20f, 0.27f, 0.32f), vec3(0.055f, 0.48f, 0.33f), sip); if (sip > 0.4f) l.face = "prof_sip"; p.headPitch = -8 * sip;
            f.add(stage.mug, T(vec3(prof->torso(p) * vec4(p.handL + vec3(-0.05f, 0, 0.03f), 1))) * R(m[i].yaw, Y) * R(-40 * sip, X) * T(vec3(0, -0.05f, 0)));
        } else { p.handL = vec3(0.16f, 0.52f, 0.26f); p.handR = vec3(-0.16f, 0.52f, 0.26f); }
        m[i].c->draw(f, *R_, p, l);
    }
}

// 13. mission accomplished
void Story::shotProud(float t, Frame& f) {
    setIndoor(f); f.lightDir = RUIN_LIGHT; f.tau = 6; float u = t - 24.2f; stage.drawCorridor(f, *R_); stage.drawOffice(f, *R_, true, 0.55f); stage.drawWall(f, *R_); ruins(f, t, 1 - 0.5f * u); f.shadowCenter = vec3(0, 1, -3);
    Pose p; p.pos = vec3(0, 0, -3.1f); p.yaw = 180 - 10; p.crouch = 0.22f * (1 - ease(0.15f, 0.5f, u)); p.lean = 26 * (1 - ease(0.15f, 0.5f, u)) - 5; float k = ease(0.45f, 0.65f, u);
    p.handL = glm::mix(vec3(0.24f, -0.10f, 0.2f), vec3(0.215f, 0.01f, 0.06f), k); p.handR = glm::mix(vec3(-0.24f, -0.10f, 0.2f), vec3(-0.215f, 0.01f, 0.06f), k); p.headPitch = -9 * k + 14 * (1 - k); p.footL = vec3(0.15f, 0, 0); p.footR = vec3(-0.15f, 0, 0);
    if (k >= 1) p.pos.y += 0.012f * fabs(sin(u * 16));
    Look l; l.face = "face_smug"; l.soot = 0.75f; student->draw(f, *R_, p, l);
    vec3 top = vec3(student->headM(p) * vec4(0, 0.33f, 0, 1)); trail(f, 24, t, 23.2f, 26, [&](float) { return top; }, vec3(0.05f, 0.45f, 0), 0.045f, 1.0f, DARK, DARK, 350);
    f.eye = vec3(0.42f - 0.15f * u, 0.98f, -5.75f + 0.25f * u); f.target = vec3(0, 0.98f, -3); f.fov = 42;
}

// 14. the door plate falls in front of him: E404
void Story::shotPlate(float t, Frame& f) {
    setIndoor(f); f.lightDir = RUIN_LIGHT; f.tau = 6; float u = t - 25.5f; stage.drawCorridor(f, *R_); stage.drawOffice(f, *R_, true, 0.55f); stage.drawWall(f, *R_); f.tau = 6; f.shadowCenter = vec3(0, 0.3f, -3.6f); f.shadowR = 2.5f;
    Pose p; p.pos = vec3(0, 0, -3.1f); p.yaw = 180; Look l; l.face = "face_smug"; l.soot = 0.75f; p.footL = vec3(0.15f, 0, 0); p.footR = vec3(-0.15f, 0, 0); student->draw(f, *R_, p, l);
    float a = std::max(u - 0.16f, 0.f), wob = 16 * exp(-a * 9) * cos(a * 42), y = u < 0.16f ? 1.25f * (1 - pow(u / 0.16f, 2.f)) : 0;
    mat4 M = T(vec3(0.02f, 0.17f + y + fabs(wob) * 0.004f, -3.72f)) * R(180 + 9 + (u < 0.16f ? 260 * (0.16f - u) : 0), Y) * R(-90 + (u < 0.16f ? 420 * (0.16f - u) : wob), X) * S(vec3(0.62f));
    Material s; s.outline = 0; s.texMode = 1; s.tex = R_->tex("sign_404"); f.add(stage.plate, M * S(vec3(1, 0.5f, 1)), s); f.add(stage.plateBox, M);
    burst(f, 22, u - 0.16f, vec3(0, 0.02f, -3.72f), vec3(0), 1.8f, 0.09f, 0.55f, DUST, DUST, 360, 0, true);
    f.eye = vec3(0.10f, 0.92f, -4.50f) + shake(t, 0.03f * exp(-a * 9) * (a > 0)); f.target = vec3(0.01f, 0.17f, -3.62f); f.fov = 40;
}

// 15. wrong office, and an audience
void Story::shotOops(float t, Frame& f) {
    setIndoor(f); f.lightDir = RUIN_LIGHT; f.tau = 6; float u = t - 26.2f; stage.drawCorridor(f, *R_); stage.drawOffice(f, *R_, true, 0.55f); stage.drawWall(f, *R_); ruins(f, t, 0.1f); f.shadowCenter = vec3(0, 1, -3);
    float turn = ease(0.92f, 1.1f, u); Pose p; p.pos = vec3(0, 0, -3.1f); p.yaw = 180; p.headPitch = glm::mix(20.f, 0.f, ease(0.1f, 0.35f, u)); p.headYaw = -70 * turn; p.twist = -14 * turn; p.footL = vec3(0.15f, 0, 0); p.footR = vec3(-0.15f, 0, 0);
    Look l; l.face = "face_blank"; l.soot = 0.75f; student->draw(f, *R_, p, l);
    vec3 drop = vec3(student->headM(p) * vec4(0.21f, 0.16f - 0.10f * u, 0.22f, 1)); f.sparks.push_back({drop, 0.016f, vec3(0, -0.05f, 0), 0, vec4(0.4f, 0.75f, 1.0f, 1)});
    crowd(f, t, 26.42f, false);
    f.eye = vec3(0.25f, 1.28f, -4.85f + 0.12f * u); f.target = vec3(0.72f, 1.14f, -2.5f); f.fov = 44;
}

// 16. his point of view: whip pan, then lock on
void Story::shotLockOn(float t, Frame& f) {
    setIndoor(f); f.lightDir = RUIN_LIGHT; f.tau = 6; float u = t - 27.3f; stage.drawCorridor(f, *R_); stage.drawOffice(f, *R_, true, 0.55f); stage.drawWall(f, *R_); ruins(f, t, 0); f.shadowCenter = vec3(0, 1, 0.6f);
    crowd(f, t, 26.42f, true);
    float k = ease(0, 0.16f, u), z = ease(0.42f, 0.60f, u); vec3 face(1.14f, 1.27f, 0.62f), dir = glm::normalize(glm::mix(vec3(-1.5f, 1.1f, -1), glm::mix(vec3(0.58f, 1.12f, 0.7f), face, z), k) - vec3(0, 1.28f, -2.6f));
    f.eye = vec3(0, 1.28f, -2.6f) + shake(t * 0.3f, 0.006f); f.target = f.eye + dir; f.fov = glm::mix(46.f, 19.f, z); f.zoomBlur = 0.12f * exp(-fabs(u - 0.52f) * 14) + 0.1f * (1 - k);
    f.redden = z; f.vignette = 0.4f + 0.3f * z;
    float r = ease(0.40f, 0.68f, u); if (r > 0) f.overlays.push_back({R_->tex("reticle"), vec2(0), glm::mix(1.7f, 0.66f, r) * (1 + 0.02f * sinf(t * 40)), r * (u > 0.68f && (int)(t * 16) % 2 ? 0.55f : 1.f), (1 - r) * 2.4f});
}

// 17. here we go again
void Story::shotEnding(float t, Frame& f) {
    setIndoor(f); f.tau = 6; float u = t - 28.3f, rg = ease(0.18f, 0.42f, u); stage.drawCorridor(f, *R_); stage.drawOffice(f, *R_, true, 0.55f); stage.drawWall(f, *R_); f.tau = 6; f.shadowCenter = vec3(0, 1, -3);
    Pose p; p.pos = vec3(0, 0, -3.1f); p.headPitch = 8 * rg; p.wind = vec3(0, 0.15f, 0) * rg; p.headRoll = rg * 1.2f * sin(t * 50); Look l; l.face = rg > 0.3f ? "face_rage" : "face_angry"; l.soot = 0.75f; l.eyeGlow = rg; student->draw(f, *R_, p, l);
    eyeFlames(f, *student, student->headM(p), 1.25f * rg); if (rg > 0) f.flames.push_back({&student->hair(), student->headM(p), 0.22f * rg, 0.024f, 0.035f, glm::normalize(vec3(0.1f, 1, 0))});
    f.ambSky = glm::mix(f.ambSky, vec3(0.42f, 0.24f, 0.26f), rg); f.ambGround = glm::mix(f.ambGround, vec3(0.3f, 0.15f, 0.17f), rg); f.pointPos = p.pos + vec3(0, 1.05f, 0.7f); f.pointColor = vec3(0.8f, 0.3f, 0.07f) * rg; f.pointRadius = 1.4f; f.redden = rg;
    f.eye = p.pos + vec3(-0.06f, 1.22f, glm::mix(1.15f, 0.92f, ease(0.1f, 0.6f, u))) + shake(t, 0.008f * rg); f.target = p.pos + vec3(0, 1.19f, 0.1f); f.fov = 42; f.zoomBlur = 0.12f * exp(-fabs(u - 0.3f) * 12);
}
