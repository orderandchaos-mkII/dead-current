#pragma once
#include "report.hpp"

namespace dc {
// Display and simulation share one 60 Hz timeline. Only the host can
// accept a swing, choose its profile or mark the first physical contact.
enum class Grip : uint8_t { Fists, Short, Long };
struct MeleeRule {
    float reach, spread, power, stamina; // radius from the actor's view to the first surface
    int strike, finish, pause, air;
    Harm cause;
};
inline constexpr MeleeRule swings[] = {
    { .94f,.13f,13, 9,  9,29,2, 5,Harm::Fist},
    {1.07f,.16f,19,13, 12,38,3, 6,Harm::Grip},
    {1.23f,.19f,26,18, 16,49,4, 8,Harm::Stock}
};
enum class ContactSound : uint8_t { Fist, Grip, Stock, Horror, Hard, Metal, Wood, Dirt, Water, Count };
struct Swing {
    Grip grip=Grip::Long;
    uint8_t frame=0, contact=0;
    const MeleeRule &rule() const { return swings[unsigned(grip)]; }
    bool valid() const {
        if(grip>Grip::Long) return false;
        const auto &r=rule();
        return frame<r.finish && (!contact || (contact>=r.strike && contact<=r.strike+2 && contact<=frame));
    }
    // A brief hold only on the performer's upper body. The camera, victim,
    // movement, hit tests and other players advance without interruption.
    struct Pose { float prepare=0, drive=0, follow=0, recoil=0; };
    Pose pose() const {
        if(!frame)return {};
        const auto &r=rule();
        auto ease=[](float t) { t=std::clamp(t,0.f,1.f);return t*t*(3-2*t); };
        const float t=frame, at=contact ? contact : r.strike;
        const float b=ease((t-at*.35f)/(.65f*at));
        const float post=std::max(0.f,t-at-(contact ? r.pause : 0));
        const float u=post/(r.finish-at-(contact ? r.pause : 0));
        const float spring=contact ? std::sin(std::min(1.f,u*3.2f)*3.14159265f) : 0.f;
        return {ease(t/(at*.42f))*(1-b),
                b*(1-ease(u*1.15f))-.16f*spring,
                (contact?.18f:1.f)*ease(u*3.9f)*(1-ease((u-.34f)/.66f)),spring};
    }
};
} // namespace dc
