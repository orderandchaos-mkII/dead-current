#pragma once
#include "storm.hpp"

namespace dc::rainfall {
// One channel, sampled in the same square as the baked ground shading.
// texel centres and bilinear interpolation match the GPU's linear sampler.
constexpr int side=mapSize::surface;
constexpr float cell=(2.f*mapSize::half)/side;
const vector<uint8_t> &basins(int district);
vector<uint8_t> weatherMap(int district);
void reset(int district);
float depth(Vec p,int district);
inline float threshold(float level) {return .98f-.66f*level;}
inline Floor surface(Vec p,WorldState bits,int time) {
    const Floor type=ground(p,bits);
    if((type!=Road && type!=Earth) || sheltered(p,bits))return type;
    auto cell=storm::cell(bits,time);
    return depth(p,bits.district)>threshold(storm::water(cell,time)) ? Waterway : type;
}
} // namespace dc::rainfall
