#pragma once
// The film: a pure function from time (seconds) to a picture. Nothing is simulated step by step,
// so every moment can be rendered directly (seek, pause, off-line recording).
#include "character.h"
#include "stage.h"

class Story {
public:
    static constexpr float LENGTH = 30.0f;
    void init(Renderer& r);
    void build(float t, Frame& f);
private:
    Renderer* R_ = nullptr;
    Stage stage; Missile missile;
    std::unique_ptr<Character> student, prof, profB, profC;

    // shots, in order
    void shotRoofWide(float t, Frame& f);
    void shotPaper(float t, Frame& f);
    void shotFace(float t, Frame& f);
    void shotDial(float t, Frame& f);
    void shotPhone(float t, Frame& f);
    void shotProfessor(float t, Frame& f);
    void shotRage(float t, Frame& f);
    void shotTransform(float t, Frame& f);
    void shotLaunch(float t, Frame& f);
    void shotLoop(float t, Frame& f);
    void shotCorridorSide(float t, Frame& f);
    void shotCorridorWitness(float t, Frame& f);
    void shotImpact(float t, Frame& f);
    void shotProud(float t, Frame& f);
    void shotPlate(float t, Frame& f);
    void shotOops(float t, Frame& f);
    void shotLockOn(float t, Frame& f);
    void shotEnding(float t, Frame& f);

    // helpers
    void setRoof(Frame& f, float rage);
    void setIndoor(Frame& f);
    void wind(Frame& f, float t, vec3 center, vec3 size, int lines, int leaves, float strength);
    void holdPhone(Frame& f, const Character& c, const Pose& p);
    void holdPaper(Frame& f, const Character& c, const Pose& p, float wave);
    void phoneToEar(const Character& c, Pose& p, float ear);
    Pose profPose(float t) const;
    void crowd(Frame& f, float t);
    void auraFlames(Frame& f, const Character& c, const Pose& p, float amount);
    void eyeFlames(Frame& f, const Character& c, const mat4& head, float amount);
    void flyingMissile(Frame& f, float t, float z, float engine);
};
