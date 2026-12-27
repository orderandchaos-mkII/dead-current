#pragma once
#include "gear.hpp"
#include "vec3.hpp"

namespace dc {
// Optical properties only. The flight, drop, first surface and damage all
// come from the simulation. A different amount of light never steers a shot.
struct PulseStyle {
    Item frame=Lumen;
    uint8_t timbre=0;
    struct Print {
        V3 dye;
        float length, width, persistence;
        int vents;
    };
    Print print() const {
        constexpr Print table[]{
            {{.068f,1.f,.55f}, .57f,.169f,.143f,4}, // Lumen
            {{.039f,1.f,.81f}, .69f,.167f,.144f,2}, // Vesper
            {{.17f,.54f,1.f},  .26f,.094f,.094f,3}, // Kite
            {{.401f,.48f,1.f},1.47f,.181f,.221f,2}, // Keel
            {{1.f,.056f,.45f}, .43f,.139f,.107f,3}, // Shrike
            {{1.f,.149f,.05f}, .49f,.181f,.118f,5}, // Morrow
            {{1.f,.42f,.061f}, .71f,.243f,.119f,6}, // Breaker
            {{1.f,.217f,.19f}, .44f,.265f,.093f,4}  // Toll
        };
        static_assert(std::size(table)==frameCount);
        auto p=table[isFrame(frame)?frameIndex(frame):0];
        if((timbre&3)==1)p.dye=p.dye*.64f+V3{.034f,.058f,.354f};
        if((timbre&3)==2)p.dye=p.dye*.66f+V3{.35f,.043f,.087f};
        if(timbre&32)p.dye=p.dye*.78f+V3{.19f,.22f,.21f};
        if(timbre&64)p.dye=p.dye*.57f+V3{.39f,.17f,.08f};
        if(timbre&8){p.length*=.74f;p.width*=1.19f;}
        if(timbre&16){p.length*=1.23f;p.width*=.83f;}
        return p;
    }
    float energy() const {
        return (timbre&4?.19f:1.f)*((timbre&3)==1?.62f:(timbre&3)==2?1.23f:1.f)*
               (timbre&32?1.14f:timbre&64?.73f:1.f);
    }
};
struct Renderer;
struct MuzzleFlash {
    V3 at{},axis{},side{};
    PulseStyle style{};
    static constexpr float trailLife=.48f;
    float age=-1, scale=1, aim=0, light=0;
    unsigned seed=0;
    // A flash can be drawn on several frames. Only the first visible
    // draw of a live report may seed any additional exhaust.
    bool local=false, fresh=false;
    uint16_t owner=0;
};
struct Gunfire {
    // Only the strongest nearby source needs a fragment light.
    std::array<MuzzleFlash,6> flashes{};
    int count=0, source=-1;
    void glow(Renderer &r,V3 eye,V3 right,V3 up,int quality) const;
};
} // namespace dc
