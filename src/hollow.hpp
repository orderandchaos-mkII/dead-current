#pragma once
#include "ragdoll.hpp"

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
        float time, height, speed;
        Gait(const Actor &a, float t)
            : time(t), height(1.48f + .04f * std::sin(t * 3 + a.view().x)), speed(clamp(a.speed, 0.f, 1.f)) {}
        float angle(int j) const { return 2 * pi * j / rim + .03f * std::sin(time * 1.88f); }
        Point socket(int j) const;
        array<Point, joints> limb(int j) const;
        Point curl(int j, float u) const;
    };
    void start(const Actor &a, Vec push, unsigned seed, WorldState bits, float seconds);
    void advance(float dt, WorldState bits);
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
    int age = 0, still = 0;
    bool sleeping = true, active = false;
    void step();
};
} // namespace dc
