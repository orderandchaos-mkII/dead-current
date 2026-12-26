#pragma once
#include "storm.hpp"
#include <stdexcept>

// Use real forecasts in surveys and in tests that need a particular
// surface. No fixed weather, timing overrides or camera modes in gameplay.
namespace dc::weatherTest {
inline void opening(WorldState &bits,storm::Sky sky) {
    for(uint32_t i=0;i<1024;++i) {
        bits.weatherSeed=i;
        if(storm::cell(bits,0).sky==sky)return;
    }
    throw std::runtime_error("Missing opening weather");
}

inline storm::Cell squall(WorldState &bits) {
    // Clear, a fast squall, then clear again. The Switchyard take has
    // two forks over the Weighbridge, with the second one much closer.
    constexpr uint32_t seeds[]={14641778,281,250,51,30};
    static_assert(districtCount<=std::size(seeds));
    bits.weatherSeed=seeds[bits.district];
    const auto c=storm::cell(bits,0).next();
    if(c.from!=storm::Sky::Clear || c.sky!=storm::Sky::Rubine || c.next().sky!=storm::Sky::Clear)
        throw std::runtime_error("Weather survey needs a clearing squall");
    return c;
}

inline storm::StormStrike first(WorldState bits,int start) {
    for(int t=start;t<start+180*60;t+=60) {
        auto hit=storm::latest(bits,t);
        if(hit.frame>=start)return hit;
    }
    throw std::runtime_error("Missing weather survey strike");
}

inline storm::StormStrike crawler(WorldState &bits) {
    bits.weatherSeed=16; // Breakwater, already storming
    auto hit=first(bits,0);
    if(hit.shape!=storm::Bolt::Crawler)throw std::runtime_error("Missing anvil crawler");
    return hit;
}
} // namespace dc::weatherTest
