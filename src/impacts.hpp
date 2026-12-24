#pragma once
#include "game.hpp"
#include "pulse-fx.hpp"
#include "impacts_audio.hpp"

namespace dc {
struct Renderer;
struct StrikePaint {
    PulseStyle pulse{};
    impacts::Kind kind=impacts::Kind::Stone;
    float force=1;
    int owner=-1;
    bool pellet=false;
};

// Visual history only. A seed reproduces the same brush strokes on every
// frame without advancing the simulation's random stream.
struct Impacts {
    void reset();
    void shatter(const Strike &hit) {
        Vec d=hit.to-hit.from;
        glass.next()={hit.to,d*(1/std::max(.001f,d.len())),hit.h,0,hit.seed};
    }
    void windows(Renderer &r,const Game &g,V3 eye,Vec look,int quality) const;
    // Traces arrive in world coordinates. Blood height is actor-local.
    void trace(V3 from, V3 to, V3 normal, bool struckSurface, bool hitActor, unsigned seed,
               float lift=0, WorldState bits={}, StrikePaint paint={});
    void anchor(int owner,V3 muzzle);
    void vent(const MuzzleFlash &h) {exhaust.next()=h;}
    void phosphor(Renderer &r,V3 eye,V3 right,V3 up,int quality,bool flashes) const;
    void vapour(Renderer &r,V3 eye,V3 right,V3 up,int quality) const;
    void blood(V3 at, Vec push, bool lethal, WorldState bits, unsigned seed, int pigment=0);
    void follow(const Game &g);
    void advance(float dt);
    void halos(Renderer &r,Vec camera,float yaw,WorldState bits,int quality) const;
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
        float lift=0;
        int door=-1;
        float travel=0;
        StrikePaint paint{};
        bool visible=true;
    };
    struct Print {
        Vec at{},normal{};
        float reach=0,left=0,right=0,up=0,down=0,travel=0;
        int door=-1;
    };
    struct Splash {
        Vec origin, push;
        float height, age = -1;
        unsigned seed;
        Vec low, high;
        array<Print,3> faces{};
        int pigment;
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
    struct Drip {
        Vec pos, direction;
        float age=-1, size=0;
        unsigned seed=0;
        int pigment=0;
    };
    struct Path {
        Vec last{};
        int tick=-1, next=0;
        float distance=0;
        unsigned key=0;
    };
    array<Path,actors> wounds{};
    struct Fracture {
        Vec at{},direction{};
        float height=0,age=-1;
        unsigned seed=0;
    };
    Ring<Fracture,12> glass;
    Ring<Drip,256> drops;
    Ring<Trail, 64> trails;
    Ring<MuzzleFlash, 12> exhaust;
    Ring<Splash, 32> strikes;
    Ring<Splash, 16> pools;
};
} // namespace dc
