#pragma once
#include "game.hpp"

namespace dc {
struct Renderer;
struct V3;

// Visual history only. A seed reproduces the same brush strokes on every
// frame without advancing the simulation's random stream.
struct Impacts {
    void reset();
    // Traces arrive in world coordinates. Blood height is actor-local.
    void trace(V3 from, V3 to, V3 normal, bool struckSurface, bool hitActor, unsigned seed);
    void blood(V3 at, Vec push, bool lethal, WorldState bits, unsigned seed);
    void advance(float dt);
    void draw(Renderer &r, Vec camera, WorldState bits, int quality) const;
    static constexpr int triangleLimit(int quality) {
        return quality <= 0 ? 480 : quality == 1 ? 1050 : 1950;
    }

  private:
    struct Trail {
        array<float, 3> from, to, normal;
        float age = -1;
        unsigned seed;
        bool surface, actor;
    };
    struct Splash {
        Vec origin, push;
        float height, age = -1;
        unsigned seed;
        // Floor bounds are relative to the centre. A vertical print carries
        // its own face bounds and disappears when its door opens.
        Vec low, high, wall, normal;
        float radius, drip;
        int door;
    };
    template <class T, int count> struct Ring {
        array<T, count> marks{};
        unsigned cursor = 0;
        T &next() { return marks[cursor++ % count]; }
        void age(float dt, float life) {
            for (auto &m : marks)
                if (m.age >= 0 && (m.age += dt) >= life)
                    m.age = -1;
        }
        template <class F> void newest(int budget, F emit) const {
            for (int i = 0; i < count && budget > 0; ++i) {
                const auto &m = marks[(cursor % count + count - 1 - i) % count];
                if (m.age >= 0 && emit(m))
                    --budget;
            }
        }
    };
    Ring<Trail, 64> trails;
    Ring<Splash, 32> strikes;
    Ring<Splash, 16> pools;
};
} // namespace dc
