#pragma once
#include "game.hpp"

namespace dc::storm {
struct StormStrike {
    int frame=-1,thunder=-1;
    uint32_t seed=0;
    Vec origin{};
    float strength=0;
};

// Use only replicated state. A late join, replay or lost sound event must
// leave the sky and all of the shadows in the same phase for every viewer.
inline uint32_t mix(uint32_t x) {
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;
    return x^(x>>16);
}
inline StormStrike latest(int round,int district,int now) {
    uint32_t s=mix(0x5a182aadu ^ uint32_t(round)*0xe17819d7u ^ uint32_t(district));
    int frame=15*60+int(s%1201);
    if(now<frame)return {};
    for(;;) {
        const uint32_t next=mix(s+0x9e3779b9u);
        const int gap=35*60+int(next%1801);
        if(now-frame<gap)break;
        s=next;
        frame+=gap;
    }
    // Keep the strike beyond the playable shore. Travel time is referenced
    // to the district centre so there is one shared thunder event.
    float radius=std::hypot(mapSize::edge,mapSize::across)+45.f+float((s>>16)%244);
    Vec origin=front((s&65535u)*(2*pi/65536))*radius;
    return {frame,frame+int(std::round(radius*60/343)),s,origin,.72f+.28f*(s>>24)/255.f};
}
inline float flash(const StormStrike &strike,int now) {
    if(strike.frame<0 || now<strike.frame || now-strike.frame>=60)return 0;
    float t=float(now-strike.frame);
    // A single rounded pulse keeps the storm free of rapid flashes.
    float u=t<6?t/6:(60-t)/54;
    return strike.strength*u*u*(3-2*u);
}
}
