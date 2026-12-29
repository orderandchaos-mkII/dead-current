#pragma once
#include "game.hpp"
#include "vocal.hpp"

namespace dc::retch {
// One host-selected pair of heaves per performance. The existing Event
// bytes carry the phase, raider voice, alternate and current face cover.
enum Phase : uint8_t { Inhale, First, Hit, Second, Scatter, Recover, Count };
constexpr int clips=14;
constexpr int recoverFrame=heaveFrames-35;
constexpr int breathStart(int phase) {return phase==Inhale?1:phase==Recover?recoverFrame:0;}
constexpr bool wet(int phase) {return phase==Hit || phase==Scatter;}
inline bool valid(const Event &e) {
    return e.kind==Sound::Retch && e.who>=0 && e.who<clients && e.tone<Count &&
           e.take<raiderCount*2 && e.mass<=int(Cover::Pressure) && (!wet(e.tone) || !e.mass) &&
           !e.hit && !e.recording && !e.swallowed && e.volume>0 && e.volume<=1.5f;
}
constexpr float reach(int phase) {
    return phase==First?13.f:phase==Second?9.f:phase==Hit?8.f:phase==Scatter?6.f:5.f;
}
// See tools/atmosphere/retch.py for the cut order. Two vocal registers,
// two paired readings in each. The splashes have no actor or mask colour.
constexpr int clip(const Event &e) {
    const int high=e.take>=2, pair=2*high+(e.take&1);
    switch(e.tone) {
    case Inhale:return high;
    case First:return 2+pair;
    case Second:return 6+pair;
    case Hit:return 10;
    case Scatter:return 11;
    default:return 12+high;
    }
}
inline float rate(const Event &e) {
    constexpr float voice[]={1.f,1.044f,1.013f,.945f,.975f};
    static_assert(std::size(voice)==raiderCount);
    if(wet(e.tone))return (e.take&1)?.953f:1.f;
    return voice[e.take/2]*((e.take&1)?.988f:1.f);
}
} // namespace dc::retch
