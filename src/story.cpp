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
// the phone lies in the right hand, the screen points to the head
void Story::holdPhone(Frame& f, const Character& c, const Pose& p) {
    f.add(stage.phone, c.torso(p) * T(p.handR + vec3(0.045f, 0.045f, 0.0f)) * R(-22, X) * R(90, Y) * S(vec3(1.45f)));
}
// right hand next to the ear, OUTSIDE of the head. ear: half width of the head including the hair
void Story::phoneToEar(const Character& c, Pose& p, float ear) {
    p.handR = vec3(glm::inverse(c.torso(p)) * c.headM(p) * vec4(-ear - 0.065f, -0.10f, 0.055f, 1));
}
// The left hand pinches the paper in the middle of its side edge. The printed side points to the reader; the camera sees the back,
// where the score shines through
void Story::holdPaper(Frame& f, const Character& c, const Pose& p, float wave) {
    Material m; m.outline = 0; m.texMode = 1; m.wave = wave; m.flat = true; m.heldAtSide = true;
    mat4 M = c.torso(p) * T(p.handL + vec3(0.0f, 0.0f, 0.035f)) * R(180 - 24, Y) * R(-14, X) * T(vec3(0.140f, -0.215f, 0));
    m.tex = R_->tex("paper"); f.add(stage.paper, M, m);
    m.tex = R_->tex("paper_back"); f.add(stage.paperBack, M, m);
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
// start of every shot in seconds; inside a shot all times are relative to its start
static const float T_PAPER = 3.6f, T_FACE = 5.8f, T_DIAL = 7.5f, T_PHONE = 8.6f, T_PROF = 10.8f, T_RAGE = 13.0f, T_MORPH = 15.0f, T_LAUNCH = 17.2f, T_LOOP = 18.2f,
                   T_SIDE = 19.3f, T_WITNESS = 20.1f, T_IMPACT = 21.3f, T_PROUD = 23.1f, T_PLATE = 24.1f, T_OOPS = 25.0f, T_LOCK = 26.4f, T_END = 28.4f;

void Story::build(float t, Frame& f) {
    const float FREEZE = 29.1f;
    float s = std::min(t, FREEZE);
    f.time = s;
    struct Shot { float end; void (Story::*fn)(float, Frame&); };
    static const Shot shots[] = {
        {T_PAPER, &Story::shotRoofWide}, {T_FACE, &Story::shotPaper}, {T_DIAL, &Story::shotFace}, {T_PHONE, &Story::shotDial}, {T_PROF, &Story::shotPhone},
        {T_RAGE, &Story::shotProfessor}, {T_MORPH, &Story::shotRage}, {T_LAUNCH, &Story::shotTransform}, {T_LOOP, &Story::shotLaunch}, {T_SIDE, &Story::shotLoop},
        {T_WITNESS, &Story::shotCorridorSide}, {T_IMPACT, &Story::shotCorridorWitness}, {T_PROUD, &Story::shotImpact}, {T_PLATE, &Story::shotProud},
        {T_OOPS, &Story::shotPlate}, {T_LOCK, &Story::shotOops}, {T_END, &Story::shotLockOn}, {1e9f, &Story::shotEnding}};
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
    Pose p; p.pos = vec3(0, 0, 6); p.yaw = -10; p.wind = vec3(0.17f, 0.03f, 0); p.handL = vec3(0.15f, 0.20f, 0.33f); p.handR = vec3(-0.13f, 0.20f, 0.38f); p.lean = 3 + 2 * sin(t * 5);
    p.headPitch = 14; Look l; l.face = "face_worried"; l.outline = 2.2f;
    student->draw(f, *R_, p, l); holdPaper(f, *student, p, 0.03f);
    wind(f, t, f.eye + (f.target - f.eye) * 0.55f, glm::mix(vec3(17, 9, 6), vec3(3.2f, 1.7f, 1.6f), k), 16, 46, 1);
}

// 2. what he is holding: 59.4
void Story::shotPaper(float t, Frame& f) {
    setRoof(f, 0); float u = t - T_PAPER;
    Pose p; p.pos = vec3(0, 0, 6); p.yaw = 0; p.handL = vec3(0.60f, -0.30f, -0.30f); p.handR = vec3(-0.60f, -0.30f, -0.30f);
    Look l; l.face = "face_worried"; l.head = false; l.torso = false; student->draw(f, *R_, p, l);      // the camera is his head
    vec3 c = p.pos + vec3(0, 0.93f, 0.40f);
    Material m; m.outline = 0; m.tex = R_->tex("paper"); m.texMode = 1; m.wave = 0.013f; m.shadow = false; m.emissive = vec3(0.32f);
    mat4 E = T(c + vec3(0, -0.09f, 0)) * R(180, Y) * R(-16, X); f.add(stage.paper, E, m);
    Material lit; lit.emissive = vec3(0.38f);
    for (float s : {-1.f, 1.f}) {                                                                                         // both hands pinch the side edges
        vec3 edge = vec3(E * vec4(s * 0.165f, 0.13f, -0.045f, 1)), dir = glm::normalize(vec3(s * 0.62f, 0.72f, 0.20f));
        f.add(student->arm(), T(edge - dir * 0.235f) * MeshBuilder::align(dir));
        f.add(stage.thumb, E * T(vec3(s * 0.170f, 0.125f, 0.018f)) * R(s * 62, Z) * S(vec3(0.85f, 0.70f, 0.85f)), lit);
    }
    float k = ease(0.75f, 1.45f, u);
    vec3 eye = p.pos + vec3(0.02f, 1.36f, -0.24f), tg = c + vec3(0, glm::mix(0.115f, 0.035f, k), 0.02f);
    f.eye = glm::mix(eye, glm::mix(eye, tg, 0.42f), k) + shake(t * 0.4f, 0.003f); f.target = tg; f.fov = 42;
    if (u > 1.45f) f.zoomBlur = 0.07f * exp(-(u - 1.45f) * 7);
    wind(f, t, f.eye + vec3(0, -0.1f, 1.6f), vec3(1.6f, 0.8f, 0.6f), 6, 14, 0.9f);
}

// 3. despair ... then he closes his eyes and takes a deep breath
void Story::shotFace(float t, Frame& f) {
    float u = t - T_FACE;
    float gloom = 1 - ease(0.72f, 0.95f, u), in = ease(0.80f, 1.12f, u) * (1 - ease(1.18f, 1.45f, u)), out = ease(1.18f, 1.30f, u);
    setRoof(f, 0);
    f.ambSky = glm::mix(f.ambSky, vec3(0.36f, 0.42f, 0.62f), 0.8f * gloom); f.lightColor *= 1 - 0.45f * gloom;      // the world turns blue
    Pose p; p.pos = vec3(0, 0, 6); p.wind = vec3(0.13f, 0.03f, 0); p.handL = vec3(0.13f, 0.10f, 0.32f);
    p.headPitch = glm::mix(3.f, 13.f, ease(0.05f, 0.7f, u)) * gloom - 11 * in + 5 * out; p.headRoll = gloom * (3 + 0.8f * sin(t * 38));
    p.crouch = 0.02f * gloom - 0.035f * in;
    Look l; l.face = u < 0.78f ? "face_despair" : u < 1.18f ? "face_inhale" : "face_exhale";
    student->draw(f, *R_, p, l);
    vec3 mouth = vec3(student->headM(p) * vec4(0, -0.115f, 0.29f, 1));                 // the breath
    trail(f, 22, t, T_FACE + 1.20f, T_FACE + 1.62f, [&](float) { return mouth; }, vec3(0.16f, -0.05f, 0.42f), 0.040f, 0.5f, vec3(1.25f), vec3(1.25f), 300);
    f.eye = p.pos + vec3(-0.25f, 1.20f, glm::mix(1.38f, 1.12f, ease(0.0f, 1.6f, u))) + shake(t, 0.002f); f.target = p.pos + vec3(0, 1.24f, 0.1f); f.fov = 42;
    f.vignette = 0.35f + 0.45f * gloom;
    wind(f, t, p.pos + vec3(0, 1.3f, -1.2f), vec3(1.8f, 0.9f, 0.5f), 8, 12, 0.9f);
}

// 4. one last hope: he takes out the phone and calls the professor in E405
void Story::shotDial(float t, Frame& f) {
    setRoof(f, 0); float u = t - T_DIAL;
    float up = ease(0.0f, 0.26f, u), tap = ease(0.46f, 0.56f, u) * (1 - ease(0.60f, 0.72f, u)); bool calling = u > 0.58f;
    vec3 base(0, 0, 6), c = base + vec3(-0.01f, 0.98f - 0.42f * (1 - up), 0.36f);
    Pose p; p.pos = base; p.handL = vec3(0.60f, -0.30f, -0.30f); p.handR = c - base + vec3(-0.085f, -Character::HIP - 0.10f, 0.02f);
    Look l; l.face = "face_worried"; l.head = false; l.torso = false; student->draw(f, *R_, p, l);
    mat4 M = T(c) * R(180, Y) * R(-24, X) * R(-3, Z) * S(vec3(1.5f)); f.add(stage.phone, M);
    Material s; s.outline = 0; s.texMode = 1; s.shadow = false; s.emissive = vec3(0.45f); s.tex = R_->tex(calling ? "phone_dial" : "phone_contact");
    f.add(stage.plate, M * T(vec3(0, 0, 0.0112f)) * S(vec3(0.064f, 0.130f, 1)), s);
    Material lit; lit.emissive = vec3(0.38f);
    vec3 from(0.052f, -0.075f, 0.020f), to = glm::mix(vec3(0.030f, -0.022f, 0.030f), vec3(0.004f, -0.041f, 0.020f), tap);     // thumb
    f.add(stage.thumb, M * T(from) * MeshBuilder::align(glm::normalize(to - from)) * S(vec3(0.60f, glm::length(to - from) / 0.107f, 0.60f)), lit);
    Material m; m.outline = 0; m.emissive = vec3(0.25f); m.texMode = 1; m.wave = 0.012f; m.shadow = false; m.tex = R_->tex("paper");               // the exam paper is still in the other hand
    mat4 E = T(base + vec3(0.195f, 0.765f, 0.265f)) * R(180, Y) * R(12, Z) * R(-20, X) * S(vec3(0.86f)); f.add(stage.paper, E, m);
    vec3 edge = vec3(E * vec4(-0.165f, 0.19f, -0.045f, 1)), dir = glm::normalize(vec3(-0.80f, 0.50f, 0.12f));           // the left arm comes in from the side
    f.add(student->arm(), T(edge - dir * 0.235f) * MeshBuilder::align(dir));
    f.add(stage.thumb, E * T(vec3(-0.165f, 0.195f, 0.018f)) * R(-80, Z) * S(vec3(0.85f, 0.75f, 0.85f)), lit);               // fingers behind the side edge, thumb in front
    f.eye = base + vec3(0.02f, 1.36f, -0.20f) + shake(t * 0.4f, 0.003f); f.target = base + vec3(0.0f, 0.975f, 0.36f); f.fov = glm::mix(37.f, 33.f, ease(0.55f, 0.75f, u));
    if (calling) f.zoomBlur = 0.05f * exp(-(u - 0.58f) * 9);
    wind(f, t, f.eye + vec3(0, -0.1f, 1.8f), vec3(1.6f, 0.8f, 0.6f), 6, 12, 0.9f);
}

// the two spoken lines (asset/voice/*.wav): start after the beginning of the shot, and [open, close] of the mouth for every syllable
static const float SAY_STUDENT = 0.46f, SAY_PROFESSOR = 0.14f;
static bool speaks(float u, std::initializer_list<vec2> syllables) { for (auto& s : syllables) if (u >= s.x && u < s.y) return true; return false; }

// 5. it rings ... he begs, bowing to someone who cannot see it
void Story::shotPhone(float t, Frame& f) {
    setRoof(f, 0); float u = t - T_PHONE;
    float bow = pow(std::max(sin((u - 1.07f) * 9.4f), 0.f), 0.7f) * ease(1.02f, 1.12f, u) * (1 - ease(2.06f, 2.19f, u));
    bool talk = u > 0.48f;
    Pose p; p.pos = vec3(0, 0, 6); p.yaw = 38; p.lean = 3 + 32 * bow; p.headPitch = 3 + 8 * bow; p.headRoll = -5; p.crouch = 0.03f * bow; p.wind = vec3(0.16f, 0.04f, 0.0f);
    p.handL = vec3(0.24f, 0.14f + (talk ? 0.02f * sin(t * 9) : 0), 0.34f); phoneToEar(*student, p, 0.335f);
    p.footL = vec3(0.13f, 0, 0.05f); p.footR = vec3(-0.13f, 0, -0.05f);
    Look l; float v = u - SAY_STUDENT;
    l.face = speaks(v, {{0.f, 0.20f}, {0.82f, 0.96f}, {1.22f, 1.39f}}) ? "face_talk1" : speaks(v, {{0.27f, 0.52f}, {1.04f, 1.19f}, {1.42f, 1.66f}}) ? "face_talk0" : "face_worried";
    student->draw(f, *R_, p, l); holdPhone(f, *student, p); holdPaper(f, *student, p, 0.035f);
    f.eye = p.pos + vec3(-0.50f + 0.15f * u, 1.08f, 2.25f - 0.10f * u) + shake(t * 0.2f, 0.01f); f.target = p.pos + vec3(0.06f, 0.92f, 0); f.fov = 40;
    if (!talk) for (int i = 0; i < 6; i++) {            // the phone rings
        float ph = fmod(u * 4.2f, 1.f), a = -0.75f + 0.3f * i; vec3 d = vec3(-cos(a), sin(a) + 0.25f, 0.1f), o = vec3(student->torso(p) * vec4(p.handR, 1));
        f.drops.push_back({o + d * (0.15f + 0.10f * ph), 0.011f, -d * 0.10f, 0, vec4(1.0f, 0.62f, 0.12f, 1 - ph * ph)});
    }
    // sweat drops
    for (int i = 0; i < 5; i++) {
        float ph = fmod(t * 1.7f + i * 0.21f, 1.f); vec3 h = vec3(student->headM(p) * vec4(0.26f - 0.1f * i, 0.24f, 0, 1));
        f.sparks.push_back({h + vec3(0.25f * (i - 2) * ph, 0.35f * ph - 0.5f * ph * ph, 0), 0.010f, vec3(0.05f * (i - 2), 0.10f - 0.12f * ph, 0) * 0.8f, 0, vec4(0.35f, 0.6f, 0.9f, 1 - ph)});
    }
    wind(f, t, p.pos + vec3(0, 1.1f, -0.9f), vec3(2.6f, 1.2f, 0.9f), 12, 26, 1);
}

// 6. the professor in E405: listens, shakes his head, drinks tea, hangs up
void Story::shotProfessor(float t, Frame& f) {
    setIndoor(f); float u = (t - T_PROF) * 1.3f;
    stage.drawOffice(f, *R_, true, false); f.shadowCenter = vec3(0, 1, -4.6f);
    f.lightDir = glm::normalize(vec3(-0.45f, -0.8f, -0.45f));
    float no = ease(0.65f, 0.8f, u) * (1 - ease(1.45f, 1.6f, u)), sip = ease(1.55f, 1.75f, u) * (1 - ease(2.1f, 2.3f, u)), hang = ease(2.25f, 2.5f, u);
    Pose p; p.pos = vec3(0, 0.02f, -5.0f); p.crouch = 0.06f; p.footL = vec3(0.12f, 0, 0.3f); p.footR = vec3(-0.12f, 0, 0.3f);
    p.headYaw = no * 26 * sin((u - 0.65f) * 15) + 4; p.headPitch = 3 - 12 * sip + 8 * hang; p.headRoll = -4 * (1 - hang);
    phoneToEar(*prof, p, 0.345f); p.handR = glm::mix(p.handR, vec3(-0.26f, 0.30f, 0.33f), hang); p.handL = glm::mix(vec3(0.24f, 0.29f, 0.32f), vec3(0.055f, 0.50f, 0.33f), sip);
    Look l; l.face = sip > 0.3f ? "prof_sip" : speaks(t - T_PROF - SAY_PROFESSOR, {{0.02f, 0.25f}, {0.31f, 0.50f}, {0.60f, 0.72f}, {0.77f, 0.94f}}) ? "prof_talk" : no > 0.2f || hang > 0.4f ? "prof_sip" : "prof_calm";
    prof->draw(f, *R_, p, l);
    if (hang < 0.95f) holdPhone(f, *prof, p); else f.add(stage.phone, T(vec3(-0.30f, 0.775f, -4.52f)) * R(90, X) * S(vec3(1.45f)));
    vec3 cup = vec3(prof->torso(p) * vec4(p.handL + vec3(-0.05f, 0.0f, 0.03f), 1));
    f.add(stage.mug, T(cup) * R(-50 * sip, X) * T(vec3(0, -0.05f, 0)) * R(-35, Y));
    float k = ease(0, 2.8f, u); f.eye = glm::mix(vec3(-0.10f, 1.34f, -2.55f), vec3(-0.12f, 1.26f, -3.05f), k); f.target = vec3(0.02f, 1.10f, -4.9f); f.fov = 40;
}

// 7. the line is dead. First the light goes out inside of him ... then he catches fire
void Story::shotRage(float t, Frame& f) {
    float u = t - T_RAGE;
    const float FIRE_AT = 1.22f;
    float rg = ease(FIRE_AT, FIRE_AT + 0.22f, u), dk = ease(0.42f, 0.88f, u) * (1 - rg), low = ease(0.25f, 0.55f, u), bow = ease(0.45f, 0.80f, u) * (1 - ease(1.02f, 1.24f, u));
    setRoof(f, ease(FIRE_AT - 0.1f, FIRE_AT + 0.2f, u)); f.dark = dk;
    f.ambSky = glm::mix(f.ambSky, vec3(0.30f, 0.22f, 0.40f), dk); f.ambGround = glm::mix(f.ambGround, vec3(0.16f, 0.10f, 0.22f), dk); f.lightColor *= 1 - 0.85f * dk;
    Pose p; p.pos = vec3(0, 0, 6); p.wind = glm::mix(vec3(0.13f, 0.03f, 0) * (1 - 0.8f * dk), vec3(0.03f, 0.16f, 0), rg);
    p.headPitch = 3 + 17 * bow + 5 * rg; if (rg > 0.3f) p.headRoll = 1.5f * sin(t * 51);
    phoneToEar(*student, p, 0.335f); p.handR = glm::mix(p.handR, vec3(-0.30f, -0.02f, 0.12f), low); p.handL = vec3(0.26f, 0.0f, 0.24f);
    Look l; bool slits = u > 0.86f; l.face = rg > 0.25f ? "face_rage" : slits ? "face_dark" : "face_blank";
    l.tint = glm::mix(vec3(1), vec3(0.20f, 0.14f, 0.24f), dk); l.faceTint = slits ? vec3(1) : l.tint; l.eyeGlow = rg > 0.25f ? 1 : 1.5f * ease(0.88f, 1.08f, u);
    student->draw(f, *R_, p, l); holdPhone(f, *student, p); holdPaper(f, *student, p, 0.02f);
    // black smoke and black sparks rise from his shoulders
    float seep = ease(0.45f, 0.7f, u);
    if (seep > 0) for (int s = 0; s < 3; s++)
        trail(f, 26, t, T_RAGE + 0.45f, T_RAGE + 1.35f, [&](float b) { return p.pos + vec3((s - 1) * 0.30f + 0.05f * sin(b * 31), 0.86f + 0.10f * (s == 1), s == 1 ? -0.35f : -0.08f); }, vec3((s - 1) * 0.10f, 0.85f, -0.05f), 0.085f, 0.7f, vec3(0.10f, 0.05f, 0.14f), vec3(0.05f, 0.03f, 0.08f), 500 + 10 * s);
    for (int i = 0; i < 40; i++) {
        float ph = fmod(t * (0.8f + 0.5f * rnd(i, 521)) + rnd(i, 522), 1.f), x = 0.75f * rnd2(i, 523);
        f.drops.push_back({p.pos + vec3(x, 0.55f + 1.4f * ph, 0.10f - 0.45f * rnd(i, 524)), 0.007f, vec3(0, 0.11f, 0), 0, vec4(0.05f, 0.02f, 0.08f, dk * sin(ph * PI))});
    }
    float k = ease(0.35f, 1.15f, u), k2 = ease(FIRE_AT, FIRE_AT + 0.65f, u);
    f.eye = p.pos + vec3(0.05f, 1.22f, 1.50f - 0.32f * k - 0.22f * k2) + shake(t, 0.002f * dk + 0.010f * rg); f.target = p.pos + vec3(0, 1.23f + 0.03f * k2, 0.1f); f.fov = 42;
    eyeFlames(f, *student, student->headM(p), rg * 1.1f);
    if (rg > 0) f.flames.push_back({&student->hair(), student->headM(p), 0.22f * rg, 0.024f, 0.035f, glm::normalize(vec3(0.1f, 1, 0))});
    auraFlames(f, *student, p, 0.6f * ease(FIRE_AT + 0.1f, FIRE_AT + 0.6f, u));
    f.pointPos = p.pos + vec3(0, 1.1f, 0.7f); f.pointColor = vec3(0.7f, 0.26f, 0.06f) * rg * (0.85f + 0.15f * sinf(t * 40)); f.pointRadius = 1.3f;
    f.flash = u > FIRE_AT ? 0.45f * exp(-(u - FIRE_AT) * 12) : 0; f.zoomBlur = u > FIRE_AT ? 0.16f * exp(-(u - FIRE_AT) * 7) : 0; f.vignette = 0.35f + 0.35f * std::max(rg, dk);
    if (dk + rg < 0.6f) wind(f, t, p.pos + vec3(0, 1.3f, -1.2f), vec3(1.8f, 0.9f, 0.5f), 6, 8, 0.8f * (1 - dk - rg));
}

// 8. smashes the phone, burns, turns into a missile; the exam paper follows and sticks to the hull
void Story::shotTransform(float t, Frame& f) {
    setRoof(f, 1); float u = t - T_MORPH; const float HIT = 0.36f;
    float smash = ease(HIT - 0.12f, HIT, u), mS = ease(0.85f, 1.75f, u), mM = 1 - ease(1.15f, 2.1f, u);
    mS = glm::clamp((u - 0.80f) / 0.95f, 0.f, 1.f); mM = 1 - glm::clamp((u - 1.20f) / 0.95f, 0.f, 1.f);
    float rise = 0.70f * ease(0.9f, 1.9f, u);
    Pose p; p.pos = vec3(0, rise, 6); p.yaw = 8; p.lean = 10 * smash - 14 * ease(0.5f, 0.8f, u); p.crouch = 0.10f * smash * (1 - ease(0.45f, 0.75f, u));
    p.handR = glm::mix(glm::mix(vec3(-0.30f, -0.02f, 0.12f), vec3(-0.32f, 0.70f, -0.05f), ease(0.0f, 0.18f, u)), vec3(-0.22f, 0.02f, 0.30f), smash); p.handL = vec3(0.26f, 0.02f, 0.20f);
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
    if (u < HIT) holdPhone(f, *student, p);
    vec3 hit = vec3(-0.18f, 0.02f, 6.55f);
    sparks(f, 40, u - HIT, hit, vec3(0, 2.0f, 0.3f), 2.2f, 0.5f, vec3(1, 0.8f, 0.4f), 60, 0.012f); burst(f, 16, u - HIT, hit, vec3(0, 0.3f, 0), 1.6f, 0.13f, 0.5f, DUST, DUST, 61, 0, true);
    for (int i = 0; i < 9; i++) { float a = u - HIT; if (a > 0) { vec3 v(1.6f * rnd2(i, 70), 2.f + rnd(i, 71), 1.2f * rnd2(i, 72)); vec3 q2 = hit + v * a - Y * 4.9f * a * a; if (q2.y > 0) f.add(stage.phone, T(q2) * R(a * 900 * rnd2(i, 73), glm::normalize(vec3(1, rnd(i, 74), 0.3f))) * S(vec3(0.42f)) , Material()); } }
    // the exam paper: from the hand, once around the body, onto the hull (missile.draw shows the taped sheet as soon as the hull is complete)
    float fly = ease(0.75f, 1.90f, u);
    if (fly <= 0) holdPaper(f, *student, p, 0.02f);
    else if (mM > 0 || mM == 1) {
        float ang = glm::radians(25 + 360 * (1 - fly) + 65 * (1 - fly)), rad = 0.264f + 0.50f * sin(fly * PI);
        vec3 c = glm::mix(p.pos + vec3(0, 0.75f, 0), neck + Y * Missile::PAPER_Y, fly);
        mat4 P = T(c + vec3(sin(ang) * rad, 0, cos(ang) * rad)) * R(glm::degrees(ang), Y) * R(720 * (1 - fly), X) * S(vec3(1.17f)) * T(vec3(0, -0.212f, 0));
        Material pm; pm.outline = 0; pm.texMode = 1; pm.flat = true; pm.wave = 0.03f * (1 - fly);
        pm.tex = R_->tex("paper"); f.add(stage.paper, P, pm); pm.tex = R_->tex("paper_back"); f.add(stage.paperBack, P, pm);
    }
    // burning, whirlwind, shock wave
    float aura = (0.5f + 0.5f * ease(0.45f, 0.85f, u)) * (1 - ease(1.55f, 2.0f, u));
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

// 9. ignition, seen from the floor
void Story::shotLaunch(float t, Frame& f) {
    setRoof(f, 1); float u = t - T_LAUNCH, a = std::max(u - 0.35f, 0.f);
    vec3 neck = vec3(0, 1.72f + 26 * a * a, 6) + (a > 0 ? vec3(0) : shake(t, 0.016f));
    missile.draw(f, *R_, *student, neck, Y, 25, 0, Look{"face_rage", 0, 1}, 0, ease(0.05f, 0.3f, u) * (1 + a), vec3(0.02f, 0.17f - 0.4f * std::min(a * 3, 1.f), 0));
    eyeFlames(f, *student, T(neck + vec3(0, 0.25f, 0)) * R(25, Y), 1);
    burst(f, 90, u - 0.10f, vec3(0, 0.1f, 6), vec3(0), 7.5f, 0.55f, 1.6f, vec3(1.0f, 0.80f, 0.55f), SMOKE, 110, 0, true); burst(f, 110, u - 0.38f, vec3(0, 0.2f, 6), vec3(0, 0.4f, 0), 10.5f, 0.75f, 1.8f, vec3(1.0f, 0.74f, 0.45f), SMOKE, 120, 0, true);
    trail(f, 60, t, T_LAUNCH + 0.38f, T_LAUNCH + 1.2f, [&](float b) { float q = b - T_LAUNCH - 0.35f; return vec3(0, 0.0f + 26 * q * q, 6); }, vec3(0, -0.6f, 0), 0.32f, 1.2f, vec3(1.0f, 0.78f, 0.5f), SMOKE, 130);
    sparks(f, 80, u - 0.30f, vec3(0, 0.15f, 6), vec3(0, 1, 0), 6.0f, 0.7f, vec3(1, 0.6f, 0.2f), 140);
    f.pointPos = neck - vec3(0, 2.0f, -0.3f); f.pointColor = vec3(1.3f, 0.6f, 0.18f) * ease(0.05f, 0.25f, u); f.pointRadius = 5;
    f.eye = vec3(1.15f, 0.32f, 8.25f) + shake(t, 0.03f * ease(0.1f, 0.4f, u)); f.target = vec3(0, glm::mix(1.15f, neck.y - 0.6f, ease(0.4f, 0.75f, u)), 6); f.fov = 58; f.vignette = 0.5f;
    for (auto& q : f.puffs) q.size *= smooth(1.1f, 2.3f, glm::distance(q.pos, f.eye));       // no smoke ball right in front of the lens
}

// 10. a loop, straight back into his own building
void Story::shotLoop(float t, Frame& f) {
    setRoof(f, 1); float u = t - T_LOOP;
    auto path = [](float s) { s = glm::clamp(s, 0.f, 1.f); float r = 1 - s; vec3 a(0, 0, 6), b(-3, 17, 8), c(14, 13, 27), d(3.6f, -5.4f, 8.6f); return r * r * r * a + 3 * r * r * s * b + 3 * r * s * s * c + s * s * s * d; };
    auto warp = [](float s) { return pow(glm::clamp(s, 0.f, 1.f), 1.25f); };
    vec3 p = path(warp(u)), d = glm::normalize(path(warp(u) + 0.01f) - path(warp(u) - 0.01f) + vec3(1e-4f));
    if (u < 1) missile.draw(f, *R_, *student, p, d, 180, 90, Look{"face_rage", 0, 1}, 0, 1.6f, -d * 0.2f);
    trail(f, 300, t, T_LOOP, T_LOOP + 1, [&](float b) { return path(warp(b - T_LOOP)); }, vec3(0.3f, 0, 0), 0.72f, 1.6f, vec3(1.0f, 0.72f, 0.42f), SMOKE, 150);
    float h = t - T_LOOP - 1; burst(f, 90, h, path(1), vec3(0, 1, 5), 16, 1.9f, 0.9f, FIRE * 1.6f, vec3(0.8f, 0.35f, 0.2f), 160); sparks(f, 80, h, path(1), vec3(0, 2, 6), 10, 0.8f, vec3(1, 0.7f, 0.3f), 170, 0.06f);
    f.eye = vec3(-13, 1.5f, 35) + shake(t, h > 0 ? 0.35f : 0.05f); f.target = glm::mix(vec3(0.5f, 4.5f, 8), vec3(1.5f, -2.0f, 8), ease(0.35f, 0.9f, u)); f.fov = 50; f.vignette = 0.5f;
    f.flash = h > 0 ? 0.6f * exp(-h * 16) : 0;
}

static float missileZ(float t) { return 0.35f + 24 * (T_IMPACT - t); }

void Story::flyingMissile(Frame& f, float t, float z, float engine) {
    vec3 n(0.03f * sin(t * 23), 1.42f + 0.03f * sin(t * 31), z);
    missile.draw(f, *R_, *student, n, -Z, 180 + 7 * sin(t * 9), 90, Look{"face_rage", 0, 1}, 0, engine, vec3(0, 0.02f, 0.22f), 72);
    f.flames.push_back({&student->eyeDisc(), T(n) * MeshBuilder::align(-Z) * R(180, Y) * T(vec3(0, 0.25f, 0)) * R(-90, X), 0.22f, 0.018f, 0.38f, glm::normalize(vec3(0, 0.35f, 1))});
    trail(f, 90, t, t - 0.75f, t, [&](float b) { return vec3(0, 1.42f, z + 24 * (t - b) + 1.7f); }, vec3(0, 0.1f, 0), 0.30f, 0.75f, vec3(1.0f, 0.75f, 0.45f), SMOKE, 200 + (int)(t * 60) % 1);
    f.pointPos = n + vec3(0, 0.2f, 1.9f); f.pointColor = vec3(1.0f, 0.48f, 0.15f); f.pointRadius = 4;
}

// 11. corridor, next to his face
void Story::shotCorridorSide(float t, Frame& f) {
    setIndoor(f); float u = t - T_SIDE, z = missileZ(t); f.shadowCenter = vec3(0, 1, z);
    stage.drawCorridor(f, *R_); stage.drawWall(f, *R_); flyingMissile(f, t, z, 1.1f);
    f.eye = glm::mix(vec3(-0.80f, 1.58f, z - 1.75f), vec3(-1.12f, 1.36f, z - 0.75f), ease(0, 0.8f, u)) + shake(t, 0.022f); f.target = vec3(0.10f, 1.42f, z + 0.15f); f.fov = 58; f.roll = 5 * sin(t * 3);
    for (int i = 0; i < 90; i++) {
        float a = rnd(i, 210) * 6.28f, r = 0.75f + 0.6f * rnd(i, 211), ph = fmod(t * 4.0f + rnd(i, 212), 1.f);
        f.sparks.push_back({vec3(glm::clamp(r * cosf(a), -1.4f, 1.4f), 1.45f + r * sin(a), z - 4 + 9 * ph), 0.006f, vec3(0, 0, 1.6f), 0, vec4(vec3(0.55f), 0.8f)});
    }
    for (int i = 0; i < 24; i++) { float ph = fmod(t * 1.4f + rnd(i, 220), 1.f); f.leaves.push_back({vec3(rnd2(i, 221) * 1.2f, 0.5f + 2 * rnd(i, 222), z - 2 + 9 * ph), 0.11f, vec3(t * 9 + i, t * 7 + i, i), t * 9 + i, vec4(0.98f, 0.97f, 0.92f, 1.4f)}); }
    f.zoomBlur = 0.05f; f.vignette = 0.5f;
}

// 12. the witness: it comes, it passes, it is gone
void Story::shotCorridorWitness(float t, Frame& f) {
    setIndoor(f); float z = missileZ(t); f.shadowCenter = vec3(0, 1, glm::clamp(z, 0.f, 12.f)); f.shadowR = 6;
    stage.drawCorridor(f, *R_); stage.drawWall(f, *R_); flyingMissile(f, t, z, 1.3f);
    f.eye = vec3(-1.02f, 1.22f, 5.2f); float near = exp(-fabs(z - 5.2f) * 0.10f);
    float k = ease(T_IMPACT - 0.34f, T_IMPACT - 0.12f, t); float ang = glm::radians(180 * k);        // whip pan
    f.target = f.eye + vec3(0.24f + sin(ang) * 1.12f, 0.03f, cos(ang)); f.eye += shake(t, 0.05f * near);
    f.fov = 60; f.zoomBlur = 0.006f + 0.12f * near * (k > 0 && k < 1 ? 1 : 0.3f); f.vignette = 0.5f;
    for (int i = 0; i < 26; i++) { float a = std::max(t - T_IMPACT + 0.28f + (rnd(i, 231) * 4) / 24, 0.f); vec3 s(rnd2(i, 232) * 1.3f, 0.3f + 2.0f * rnd(i, 233), 9 * rnd(i, 234) + 0.8f); f.leaves.push_back({s + vec3(rnd2(i, 235), 1.2f * rnd(i, 236), -3 * rnd(i, 237)) * a * 2.f, 0.10f, vec3(a * 12 + i, a * 9 + i, i), a * 20 + i, vec4(0.98f, 0.97f, 0.92f, a > 0 ? 1.4f : 1.4f)}); if (a <= 0) f.leaves.pop_back(); }
}

// 13. inside E404, slow motion
void Story::shotImpact(float t, Frame& f) {
    setIndoor(f); float u = t - T_IMPACT; f.shadowCenter = vec3(0, 1, -2.5f); f.shadowR = 6;
    float slow = u < 0.95f ? 0.02f + 0.36f * u : 0.362f + 1.2f * (u - 0.95f);
    f.tau = slow; stage.drawCorridor(f, *R_); stage.drawOffice(f, *R_, false, u > 1.05f, 0); stage.drawWall(f, *R_);
    float z = 0.35f - 2.6f * u;
    if (u < 0.98f) {
        vec3 n(0, 1.42f, z); missile.draw(f, *R_, *student, n, -Z, 180 + 30 * u, 90, Look{"face_rage", 0, 1}, 0, 0.9f, vec3(0, 0.02f, 0.2f), 72);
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
static void ruins(Frame& f, float t, float dust, bool keepDoorFree = false) {
    f.tau = 6; f.lightColor = vec3(0.50f, 0.46f, 0.38f);
    trail(f, 26, t, T_IMPACT + 1, T_IMPACT + 7.7f, [](float b) { int i = (int)(b * 1000); return vec3(rnd2(i, 1) * 3.2f, 0.1f, -1.0f - 5 * rnd(i, 2)); }, vec3(0.1f, 0.9f, 0), 0.10f, 1.7f, DUST, SMOKE, 320);
    burst(f, (int)(150 * dust), t - T_IMPACT - 0.95f, vec3(0, 0.8f, -2.4f), vec3(0, 0.6f, 0), 13, 0.75f, 2.4f, DUST, DUST, 330, 0);
    for (int i = 0; i < 24; i++) {      // exam papers rain down
        if (keepDoorFree && fabs(rnd2(i, 342) * 3 - 0.65f) < 0.75f) continue;       // nothing in front of the professor
        float a = t - T_IMPACT - 1.2f, y = 3.0f + 1.6f * rnd(i, 341) - 0.75f * a - 0.0f; if (y < 0.02f) y = 0.02f; bool air = y > 0.021f;
        f.leaves.push_back({vec3(rnd2(i, 342) * 3 + (air ? 0.25f * sin(t * 3 + i) : 0), y, -6.3f * rnd(i, 343) - 0.5f), 0.12f, air ? vec3(1.2f + 0.5f * sin(t * 4 + i), t + i, 0.4f * sin(t * 5 + i)) : vec3(1.57f, i, 0), air ? sinf(t * 6 + i) : 0.f, vec4(0.98f, 0.96f, 0.90f, 1.4f)});
    }
}

// the professor of the phone call comes out of the neighbour room E405, two colleagues come running along the corridor
static float doorOpen(float t) { return ease(T_OOPS + 0.30f, T_OOPS + 0.55f, t); }
Pose Story::profPose(float t) const {
    float a = ease(T_OOPS + 0.50f, T_OOPS + 0.85f, t), b = ease(T_OOPS + 0.80f, T_OOPS + 1.20f, t), look = ease(T_OOPS + 0.70f, T_OOPS + 1.05f, t);
    Pose p; p.pos = glm::mix(glm::mix(vec3(2.05f, 0, 2.70f), vec3(1.12f, 0, 2.45f), a), vec3(0.88f, 0, 1.55f), b);
    p.pos.y += 0.05f * fabs(sin((a + b) * 9.42f)); p.yaw = glm::mix(270.f, 191.f, look); p.lean = 7; p.handL = vec3(0.20f, 0.27f, 0.32f);
    return p;
}
void Story::crowd(Frame& f, float t) {
    // drinks calmly -> opens his eyes, the mug stays where it is -> his pupils shrink, the mug trembles -> spits out the tea
    const float SEE = 0.98f, GULP = 1.24f, SPIT = 1.56f;
    float u = t - T_LOCK, sip = ease(0.28f, 0.44f, u) * (1 - ease(SPIT - 0.05f, SPIT + 0.06f, u)), scare = ease(SPIT - 0.03f, SPIT + 0.10f, u), fear = ease(GULP - 0.05f, SPIT, u);
    Pose p = profPose(t);
    p.handL = glm::mix(p.handL, vec3(0.055f, 0.48f, 0.33f), sip); p.handL = glm::mix(p.handL, vec3(0.30f, 0.30f, 0.26f), scare); p.handR = glm::mix(p.handR, vec3(-0.34f, 0.42f, 0.18f), scare);
    p.handL += fear * (1 - scare) * vec3(0.006f * sin(t * 83), 0.008f * sin(t * 97), 0);        // trembling
    p.headPitch = -7 * sip * (1 - 0.8f * ease(SEE, SEE + 0.15f, u)) - 3 * scare; p.lean -= 12 * scare; p.headRoll = (0.7f * fear + 0.8f * scare) * sin(t * 70);
    Look l; l.outline = 2.2f; l.face = scare > 0.3f ? "prof_shock" : u > GULP ? "prof_gulp" : u > SEE + 0.07f ? "prof_notice" : u > SEE ? "prof_calm" : sip > 0.4f ? "prof_sip" : "prof_calm";
    prof->draw(f, *R_, p, l);
    vec3 cup = vec3(prof->torso(p) * vec4(p.handL + vec3(-0.05f, 0, 0.03f), 1));
    f.add(stage.mug, T(cup) * R(p.yaw, Y) * R(-40 * sip + 55 * scare, X) * T(vec3(0, -0.05f, 0)));
    // cold sweat, then the tea leaves through the mouth
    mat4 H = prof->headM(p);
    if (u > GULP) for (int i = 0; i < 3; i++) {
        float ph = fmod((u - GULP) * 1.5f + 0.33f * i, 1.f), side = i % 2 ? -1.f : 1.f;
        f.drops.push_back({vec3(H * vec4(side * (0.17f + 0.02f * i), 0.17f - 0.24f * ph, 0.225f, 1)), 0.011f, vec3(0, -0.045f, 0), 0, vec4(0.60f, 0.85f, 1.0f, 1 - ph * ph)});
    }
    vec3 mouth = vec3(H * vec4(0, -0.13f, 0.30f, 1)), fwd = glm::normalize(vec3(H * vec4(0, 0.10f, 1, 0))), rt = glm::normalize(vec3(H[0]));
    for (int i = 0; i < 260; i++) {
        float a = u - SPIT - 0.02f - 0.25f * rnd(i, 400); if (a < 0 || a > 0.5f) continue;
        float g = 2 * PI * rnd(i, 402), r = sqrt(rnd(i, 403));
        vec3 v = fwd * (1.2f + 1.2f * rnd(i, 401)) + (rt * cosf(g) * 1.25f + Y * (sinf(g) * 0.75f)) * r + Y * 0.15f, w = v - Y * 6.0f * a;
        f.drops.push_back({mouth + v * a - Y * 3.0f * a * a, 0.0035f + 0.0065f * rnd(i, 404), w * 0.045f, 0, vec4(glm::mix(vec3(0.80f, 0.50f, 0.18f), vec3(0.98f, 0.78f, 0.42f), rnd(i, 405)), 0.9f * (1 - smooth(0.3f, 0.5f, a)))});
    }
    struct M { const Character* c; vec3 from, to; const char *look, *face; float d, yaw; };
    M m[2] = {{profB.get(), {-0.10f, 0, 8.0f}, {0.24f, 0, 1.9f}, "prof2_look", "prof2_shock", 0.80f, 180}, {profC.get(), {-0.60f, 0, 8.6f}, {-0.42f, 0, 1.45f}, "prof3_look", "prof3_shock", 0.90f, 172}};
    for (int i = 0; i < 2; i++) {
        float k = ease(T_OOPS + m[i].d, T_OOPS + m[i].d + 0.6f, t); if (k <= 0) continue;
        Pose q; q.pos = glm::mix(m[i].from, m[i].to, k); q.pos.y += 0.05f * fabs(sin(k * 12.566f)); q.yaw = m[i].yaw; q.lean = 9; q.headRoll = -7.f + 11 * i;
        float oh = ease(0.42f + 0.14f * i, 0.62f + 0.14f * i, u);        // first they only look, then they understand
        q.handL = glm::mix(q.handL, vec3(0.16f, 0.52f, 0.26f), oh); q.handR = glm::mix(q.handR, vec3(-0.16f, 0.52f, 0.26f), oh);
        Look k2; k2.face = oh > 0.5f ? m[i].face : m[i].look; k2.outline = 2.2f; m[i].c->draw(f, *R_, q, k2);
    }
}

// 14. mission accomplished
void Story::shotProud(float t, Frame& f) {
    setIndoor(f); f.lightDir = RUIN_LIGHT; f.tau = 6; float u = t - T_PROUD; stage.drawCorridor(f, *R_); stage.drawOffice(f, *R_, false, true, 0.55f); stage.drawWall(f, *R_); ruins(f, t, 0.55f - 0.3f * u); f.shadowCenter = vec3(0, 1, -3);
    Pose p; p.pos = vec3(0, 0, -3.1f); p.yaw = 180 - 10; p.crouch = 0.22f * (1 - ease(0.15f, 0.5f, u)); p.lean = 26 * (1 - ease(0.15f, 0.5f, u)) - 5; float k = ease(0.45f, 0.65f, u);
    p.handL = glm::mix(vec3(0.24f, -0.10f, 0.2f), vec3(0.215f, 0.01f, 0.06f), k); p.handR = glm::mix(vec3(-0.24f, -0.10f, 0.2f), vec3(-0.215f, 0.01f, 0.06f), k); p.headPitch = -9 * k + 14 * (1 - k); p.footL = vec3(0.15f, 0, 0); p.footR = vec3(-0.15f, 0, 0);
    if (k >= 1) p.pos.y += 0.012f * fabs(sin(u * 16));
    Look l; l.face = "face_smug"; l.soot = 0.75f; student->draw(f, *R_, p, l);
    vec3 top = vec3(student->headM(p) * vec4(0, 0.33f, 0, 1)); trail(f, 24, t, T_PROUD - 1, T_PROUD + 1.8f, [&](float) { return top; }, vec3(0.05f, 0.45f, 0), 0.045f, 1.0f, DARK, DARK, 350);
    f.eye = vec3(0.42f - 0.15f * u, 0.98f, -5.75f + 0.25f * u); f.target = vec3(0, 0.98f, -3); f.fov = 42;
}

// 15. the door plate falls in front of him: E404 ... he wanted E405
void Story::shotPlate(float t, Frame& f) {
    setIndoor(f); f.lightDir = RUIN_LIGHT; f.tau = 6; float u = t - T_PLATE; stage.drawCorridor(f, *R_); stage.drawOffice(f, *R_, false, true, 0.55f); stage.drawWall(f, *R_); f.tau = 6; f.shadowCenter = vec3(0, 0.3f, -3.6f); f.shadowR = 2.5f;
    Pose p; p.pos = vec3(0, 0, -3.1f); p.yaw = 180; Look l; l.face = "face_smug"; l.soot = 0.75f; p.footL = vec3(0.15f, 0, 0); p.footR = vec3(-0.15f, 0, 0); student->draw(f, *R_, p, l);
    float a = std::max(u - 0.16f, 0.f), wob = 16 * exp(-a * 9) * cos(a * 42), y = u < 0.16f ? 1.25f * (1 - pow(u / 0.16f, 2.f)) : 0;
    mat4 M = T(vec3(0.02f, 0.17f + y + fabs(wob) * 0.004f, -3.72f)) * R(180 + 9 + (u < 0.16f ? 260 * (0.16f - u) : 0), Y) * R(-90 + (u < 0.16f ? 420 * (0.16f - u) : wob), X) * S(vec3(0.62f));
    Material s; s.outline = 0; s.texMode = 1; s.tex = R_->tex("sign_404"); f.add(stage.plate, M * S(vec3(1, 0.5f, 1)), s); f.add(stage.plateBox, M);
    float g = ease(0.10f, 0.50f, u);            // the note of the colleague sails down next to it
    s.tex = R_->tex("away"); f.add(stage.plate, T(vec3(-0.45f + 0.10f * sin(g * 7) * (1 - g), 0.215f + 0.75f * (1 - g), -3.66f)) * R(180 - 10 + 60 * (1 - g), Y) * R(-82 + 25 * sin(g * 9) * (1 - g), X) * S(vec3(0.36f, 0.18f, 1)), s);
    burst(f, 22, u - 0.16f, vec3(0, 0.02f, -3.72f), vec3(0), 1.8f, 0.09f, 0.55f, DUST, DUST, 360, 0, true);
    f.eye = vec3(0.10f, 0.92f, -4.50f) + shake(t, 0.03f * exp(-a * 9) * (a > 0)); f.target = vec3(0.01f, 0.17f, -3.62f); f.fov = 40;
}

// 16. wrong office ... and next door somebody comes out to see what happened
void Story::shotOops(float t, Frame& f) {
    setIndoor(f); f.lightDir = RUIN_LIGHT; f.tau = 6; float u = t - T_OOPS; stage.drawCorridor(f, *R_, doorOpen(t)); stage.drawOffice(f, *R_, false, true, 0.55f); stage.drawWall(f, *R_); ruins(f, t, 0.1f, true); f.shadowCenter = vec3(0, 1, -3);
    float turn = ease(1.05f, 1.22f, u); Pose p; p.pos = vec3(0, 0, -3.1f); p.yaw = 180; p.headPitch = glm::mix(20.f, 0.f, ease(0.1f, 0.35f, u)); p.headYaw = -70 * turn; p.twist = -14 * turn; p.footL = vec3(0.15f, 0, 0); p.footR = vec3(-0.15f, 0, 0);
    Look l; l.face = "face_blank"; l.soot = 0.75f; student->draw(f, *R_, p, l);
    vec3 drop = vec3(student->headM(p) * vec4(0.21f, 0.16f - 0.10f * u, 0.22f, 1)); f.sparks.push_back({drop, 0.016f, vec3(0, -0.05f, 0), 0, vec4(0.4f, 0.75f, 1.0f, 1)});
    crowd(f, t);
    f.eye = vec3(0.25f, 1.28f, -4.85f + 0.12f * u); f.target = vec3(0.72f, 1.14f, -2.5f); f.fov = 44;
}

// 17. his point of view: whip pan, the professor drinks tea ... lock on ... no more tea
void Story::shotLockOn(float t, Frame& f) {
    setIndoor(f); f.lightDir = RUIN_LIGHT; f.tau = 6; float u = t - T_LOCK;
    stage.drawCorridor(f, *R_, 1); stage.drawOffice(f, *R_, false, true, 0.55f); stage.drawWall(f, *R_); ruins(f, t, 0, true); f.shadowCenter = vec3(0, 1, 0.8f);
    crowd(f, t);
    float k = ease(0, 0.16f, u), z = ease(0.62f, 0.80f, u), back = ease(1.54f, 1.66f, u);
    vec3 eye(0, 1.28f, -2.6f), face = vec3(prof->headM(profPose(t)) * vec4(0, 0, 0, 1));
    vec3 dir = glm::normalize(glm::mix(vec3(-1.5f, 1.1f, -1), glm::mix(vec3(0.72f, 1.50f, 1.7f), face, z), k) - eye);
    f.eye = eye + shake(t * 0.3f, 0.006f); f.target = f.eye + dir; f.fov = glm::mix(glm::mix(42.f, 16.f, z), 20.f, back); f.zoomBlur = 0.12f * exp(-fabs(u - 0.71f) * 14) + 0.1f * (1 - k);
    f.redden = z; f.vignette = 0.4f + 0.3f * z;
    // the glow of the burning student falls on his face: this is what he notices
    f.pointPos = face + vec3(-0.35f, 0.05f, -0.75f); f.pointColor = vec3(1.0f, 0.30f, 0.08f) * ease(0.85f, 1.5f, u) * (0.85f + 0.15f * sinf(t * 40)); f.pointRadius = 1.5f;
    float r = ease(0.60f, 0.90f, u);
    if (r > 0) f.overlays.push_back({R_->tex("reticle"), vec2(0), glm::mix(1.7f, 0.66f, r) * (1 + 0.02f * sinf(t * 40)), r * (u > 0.90f && (int)(t * 16) % 2 ? 0.55f : 1.f), (1 - r) * 2.4f});
}

// 18. here we go again
void Story::shotEnding(float t, Frame& f) {
    setIndoor(f); f.tau = 6; float u = t - T_END, rg = ease(0.18f, 0.42f, u); stage.drawCorridor(f, *R_); stage.drawOffice(f, *R_, false, true, 0.55f); stage.drawWall(f, *R_); f.tau = 6; f.shadowCenter = vec3(0, 1, -3);
    Pose p; p.pos = vec3(0, 0, -3.1f); p.headPitch = 8 * rg; p.wind = vec3(0, 0.15f, 0) * rg; p.headRoll = rg * 1.2f * sin(t * 50); Look l; l.face = rg > 0.3f ? "face_rage" : "face_angry"; l.soot = 0.75f; l.eyeGlow = rg; student->draw(f, *R_, p, l);
    eyeFlames(f, *student, student->headM(p), 1.25f * rg); if (rg > 0) f.flames.push_back({&student->hair(), student->headM(p), 0.22f * rg, 0.024f, 0.035f, glm::normalize(vec3(0.1f, 1, 0))});
    f.ambSky = glm::mix(f.ambSky, vec3(0.42f, 0.24f, 0.26f), rg); f.ambGround = glm::mix(f.ambGround, vec3(0.3f, 0.15f, 0.17f), rg); f.pointPos = p.pos + vec3(0, 1.05f, 0.7f); f.pointColor = vec3(0.8f, 0.3f, 0.07f) * rg; f.pointRadius = 1.4f; f.redden = rg;
    f.eye = p.pos + vec3(-0.06f, 1.22f, glm::mix(1.15f, 0.92f, ease(0.1f, 0.6f, u))) + shake(t, 0.008f * rg); f.target = p.pos + vec3(0, 1.19f, 0.1f); f.fov = 42; f.zoomBlur = 0.12f * exp(-fabs(u - 0.3f) * 12);
}
