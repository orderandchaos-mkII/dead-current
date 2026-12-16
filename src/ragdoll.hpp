#pragma once
#include "game.hpp"
#include <memory>

namespace dc {
struct Renderer;

// Local presentation only. The authoritative Actor and the loot stay in place.
struct Ragdoll {
    struct Point {
        float x, y, z;
        Point operator+(Point b) const { return {x + b.x, y + b.y, z + b.z}; }
        Point operator-(Point b) const { return {x - b.x, y - b.y, z - b.z}; }
        Point operator*(float n) const { return {x * n, y * n, z * n}; }
    };
    static constexpr int count = 17;
    void start(const Actor &actor, Vec push, unsigned seed, WorldState bits = {});
    void advance(float dt, WorldState bits);
    void draw(Renderer &r, Vec camera) const;
    bool asleep() const { return sleeping; }
    const array<Point, count> &pose() const { return points; }

  private:
    struct RestMesh;
    mutable std::shared_ptr<const RestMesh> cached;
    array<Point, count> points{}, previous{};
    Vec origin{};
    float remainder = 0;
    int age = 0, still = 0, outfit = -1;
    bool sleeping = true, pack = false;
    WorldState terrain{};
    void place(WorldState bits);
    void step(WorldState bits);
};
} // namespace dc
