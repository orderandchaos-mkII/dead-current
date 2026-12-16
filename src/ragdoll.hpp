#pragma once
#include "game.hpp"
#include <memory>

namespace dc {
struct Renderer;
class MotionBank;

// Local presentation only. The authoritative Actor and the loot stay in place.
struct Ragdoll {
    struct Point {
        float x, y, z;
        Point operator+(Point b) const { return {x + b.x, y + b.y, z + b.z}; }
        Point operator-(Point b) const { return {x - b.x, y - b.y, z - b.z}; }
        Point operator*(float n) const { return {x * n, y * n, z * n}; }
    };
    static constexpr int count = 17;
    void start(const Actor &a, Vec push, unsigned seed, WorldState bits = {},
               int frame = 0, int actor = -1, const MotionBank *motion = nullptr, FallImpulse impulse = {});
    void advance(float dt, WorldState bits);
    int touched(const Strike &s, float &nearest) const;
    void jolt(int joint,Point velocity);
    void draw(Renderer &r, Vec camera) const;
    bool asleep() const { return sleeping; }
    const array<Point, count> &pose() const { return points; }
    Point center() const;

  private:
    struct RestMesh;
    mutable std::shared_ptr<const RestMesh> cached;
    array<Point, count> points{}, previous{};
    Vec origin{};
    float remainder = 0;
    int age = 0, still = 0, outfit = -1, sweep = 0;
    bool sleeping = true, pack = false;
    WorldState terrain{};
    void place(WorldState bits);
    void step(WorldState bits);
};
} // namespace dc
