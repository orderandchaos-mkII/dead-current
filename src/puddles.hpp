#pragma once
#include "storm.hpp"

namespace dc::rainfall {
// One channel, sampled in the same square as the baked ground shading.
// texel centres and bilinear interpolation match the GPU's linear sampler.
constexpr int side=mapSize::surface;
constexpr float cell=(2.f*mapSize::half)/side;
const vector<uint8_t> &basins(int district);
vector<uint8_t> weatherMap(int district);
// The second channel packs both rain cover and the height up to which
// the air is sheltered. A canopy blocks falling rain but stays foggy.
constexpr int canopyCode=64,roofZero=96;
int roomRoof(Vec texel,WorldState bits);
inline bool indoors(Vec p,float height,WorldState bits){
    auto mid=[](float x){return (std::floor(x/cell)+.5f)*cell;};
    const int roof=roomRoof({mid(p.x),mid(p.z)},bits);
    return roof>canopyCode && height<=float(roof-roofZero)*.25f;
}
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
