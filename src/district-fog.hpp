#pragma once
#include "storm.hpp"
#include "puddles.hpp"

// Atmospheric extinction for the long outdoor lanes in the district trial.
// Ray samples are symmetric, so a guard and a raider looking back through
// the same bank see the same contrast. The GPU uses the same 128² texels,
// the same clock and the same optical depth (see scene.frag).
namespace dc::fog {
inline constexpr int draw=87;
inline constexpr int horizon=82;
inline constexpr int shoulder=56;
// The back edge of a 32 m street cell (including projecting branches)
// must still be solid when the cell switches to silhouettes.
inline constexpr int treeFade=draw+64;
inline constexpr int treeEnd=treeFade+36;
static_assert(horizon<draw && shoulder<horizon);
inline const auto &field(){
    static const auto cells=[](){
        std::array<uint8_t,128*128> a{};
        std::mt19937 gen(1986);
        for(auto &k:a)k=uint8_t(gen());
        return a;
    }();
    return cells;
}
inline float sample(float x,float y){
    // GL_LINEAR with texture repeat and normalized unsigned bytes.
    x-=.5f;y-=.5f;
    int i=int(std::floor(x)),j=int(std::floor(y));
    auto v=[](int u,int v){return field()[(v&127)*128+(u&127)]*(1.f/255);};
    auto mix=[](float a,float b,float t){return a+(b-a)*t;};
    return mix(mix(v(i,j),v(i+1,j),x-i),mix(v(i,j+1),v(i+1,j+1),x-i),y-j);
}
inline float smooth(float t){
    t=std::clamp(t,0.f,1.f);
    return t*t*(3.f-2.f*t);
}
// Ground patches and deep air are distinct. A low patch can move at
// boot height without making the whole street opaque. Dense air is
// authoritative even for clients that skip the decorative surface layer.
struct Profile { float ground=1, dense=0; };
inline Profile level(uint32_t route,int boundary,storm::Sky sky){
    // Use the common boundary tick. A joining client can reconstruct
    // both sides of a front without having seen the preceding one.
    const auto key=storm::mix(route^0x912d46efu^uint32_t(boundary));
    const unsigned roll=key%100;
    const bool dry=sky==storm::Sky::Clear || sky==storm::Sky::Aurora;
    const bool damp=sky==storm::Sky::Overcast || sky==storm::Sky::Glass;
    if(roll<(dry?61u:damp?16u:26u))return {0,0};
    if(roll<(dry?83u:damp?34u:54u))return {.42f,0};
    if(roll<(dry?97u:damp?62u:78u))return {1,0};
    if(roll<(damp?84u:94u) || dry)return {1.2f,.42f};
    return {1.42f,1};
}
inline Profile forecast(const storm::Cell &c,int now){
    const auto to=level(c.route,c.end,c.sky);
    if(!c.start)return to;
    const auto from=level(c.route,c.start,c.from);
    // A soft change over tens of seconds. Even the shortest storm
    // leaves time for the bank to finish before the next front.
    float t=storm::ease(4.f,4.f+std::max(43.f,c.change),(now-c.start)*tick);
    return {from.ground+(to.ground-from.ground)*t,from.dense+(to.dense-from.dense)*t};
}
inline Profile forecast(WorldState bits,int now){
    return forecast(storm::cell(bits,now),now);
}
inline float opacityAt(Vec p,float y,float seconds,Profile front){
    const float n=sample(.039f*p.x+.027f*p.z-.063f*seconds,
                         .039f*p.z-.027f*p.x+.018f*seconds);
    float bank=smooth((n-.25f)*2.f);
    float low=1-smooth((y+.37f-2.1f*bank)/3.56f);
    const float haze=.011f+.006f*bank+std::min(1.f,front.ground)*(.007f+.010f*bank);
    return haze+front.ground*low*(.005f+.025f*bank)+front.dense*(.086f+.025f*bank);
}
// Evaluate shelter at the same three points as the shader. On a ray
// through a doorway only its outdoor length receives the extra extinction.
// Using the same samples in both directions also covers rotated and
// non-rectangular buildings without extending a room across its courtyard.
inline Profile atPoint(WorldState bits,Profile front,Vec p,float height){
    if(front.ground>0 && rainfall::indoors(p,height,bits))return {0,0};
    return front;
}
inline float contrast(Vec a,Vec b,float ya,float yb,float seconds,Profile front={},
                      const WorldState *bits=nullptr){
    const float d=std::hypot(dist(a,b),ya-yb);
    if(d>=horizon)return 0;
    if(d<=3)return 1;
    float k=0;
    for(float t:{1.f/6,.5f,5.f/6}){
        const Vec p=a+(b-a)*t;
        const float y=ya+(yb-ya)*t;
        k+=opacityAt(p,y,seconds,bits?atPoint(*bits,front,p,y):front);
    }
    return std::exp(-(d-3)*k/3.f)*(1-smooth((d-shoulder)/(horizon-shoulder)));
}
inline float recognition(Vec a,Vec b,float ya,float yb,float seconds,Profile front={},
                         const WorldState *bits=nullptr){
    // A shape can be barely visible for several metres before a bot can
    // recognise it. Scopes never lift the blackout at the back of a bank.
    return smooth((contrast(a,b,ya,yb,seconds,front,bits)-.047f)*3.6f);
}
inline float sight(WorldState bits,int now,Vec a,Vec b,float ya,float yb){
    if constexpr(!mapSize::full)return 1;
    return recognition(a,b,ya,yb,now*tick,forecast(bits,now),&bits);
}
}
