#pragma once
#include "game.hpp"

namespace dc::rainfall {
// One channel, sampled in the same square as the baked ground shading.
// texel centres and bilinear interpolation match the GPU's linear sampler.
constexpr int side=mapSize::surface;
constexpr float cell=(2.f*mapSize::half)/side;
const vector<uint8_t> &basins(int district);
void reset(int district);
float depth(Vec p,int district);
struct Storm {float rain,level;};
inline Storm storm(int now) {
    // Rain surges before the loudest thunder. The pools drain more slowly.
    const int phase=std::max(0,now)%(1620*3);
    auto swell=[&](float rise,float peak,float fade,float end) {
        return Haunting::curve((phase-rise)/(peak-rise))*(1-Haunting::curve((phase-fade)/(end-fade)));
    };
    return {.31f+.69f*swell(460,1850,2210,3640),.12f+.88f*swell(760,2180,2630,4820)};
}
inline float gust(int now) {
    return .69f + .22f*std::sin(now*.009f) + .09f*std::sin(now*.026f);
}
inline float threshold(float level) {return .98f-.66f*level;}
inline Floor surface(Vec p,WorldState bits,int time) {
    const Floor type=ground(p,bits);
    if((type!=Road && type!=Earth) || sheltered(p,bits))return type;
    return depth(p,bits.district)>threshold(storm(time).level) ? Waterway : type;
}
} // namespace dc::rainfall
