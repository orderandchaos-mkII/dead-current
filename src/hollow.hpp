#pragma once
#include "ragdoll.hpp"
#include "leap.hpp"

namespace dc {
// The same local pose drives the living animal and the first instant of its
// fall. Axes are lateral, up, and forward in the plane of the open mouth.
struct HollowRagdoll {
    using Point = Ragdoll::Point;
    static constexpr int rim = 12, legs = 6, joints = 5, lashes = 4, knots = 3;
    static constexpr int leg(int j) { return rim + j * joints; }
    static constexpr int lash(int j) { return rim + legs * joints + j * knots; }
    static int lod(float distance) { return distance < 10.f ? 2 : distance < 19.f ? 1 : 0; }
    static constexpr int count = rim + legs * joints + lashes * knots;
    using Pose = array<Point, count>;
    struct Frame {
        Point center, side, up, facing;
        Point place(Point p) const { return center + side * p.x + up * p.y + facing * p.z; }
    };
    struct Gait {
        // The plane of the torso can heave, roll and pitch without moving
        // the toes. Rim points stay in this plane when reconstructed.
        Frame frame;
        Vec origin;
        float time, height, speed, stride, phase, yaw, seed;
        float scan, pitch, focus, listen, challenge, charge, snap, spring, land, forage;
        float strain, sway, breath, lift, pulse, sag, lunge, airborne;
        Hollow kind;
        leap::Pose bound{};
        Gait(const Actor &a,float t);
        float angle(int j) const { return 2*pi*j/rim; }
        Point local(Point scene) const;
        Vec pupil(int j) const;
        float lid(int j) const;
        static constexpr int links=20;
        using Curl=array<Point,links+1>;
        Curl feeler(int j) const;
        array<Point,joints> plant(int j,const WorldState *bits) const;
        Point socket(int j) const;
        float toothLength(int j,float side) const;
        float bladderPulse(float hand) const;
        Point sac(float hand,float pulse) const;
        float vaneAngle(float u) const;
        Point vane(float hand,float u) const;
        Point chin() const;
        array<Point, joints> limb(int j) const;
        Point curl(int j, float u) const;
    };
    void start(const Actor &a, Vec push, unsigned seed, WorldState bits, float seconds, FallImpulse impulse={});
    void advance(float dt, WorldState bits);
    int touched(const Strike &s, float &nearest) const;
    void jolt(int joint,Point velocity);
    void draw(Renderer &r, Vec camera) const;
    bool asleep() const { return sleeping; }
    const Pose &pose() const { return points; }
    int variant() const { return (animal.look >> 4) & 3; }
    Frame frame() const;
    Point bend(int j, float u, const Frame &basis, Point local) const;

  private:
    struct RestMesh;
    mutable std::shared_ptr<const RestMesh> cached;
    Pose points{}, previous{}, rest{};
    array<float, count> length{};
    array<Point, lashes> roots{};
    Actor animal{};
    WorldState terrain{};
    float remainder = 0, phase = 0;
    int age = 0, still = 0, sweep = 0;
    bool sleeping = true, active = false;
    void step();
};
// Circular, two-front blink shared by living eye clusters.
float blinkDelay(int distance);
float eyeOpen(float seconds,int index,int count,float seed);
} // namespace dc
