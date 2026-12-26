#pragma once
#include "game.hpp"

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
inline float opacityAt(Vec p,float y,float seconds){
    const float n=sample(.039f*p.x+.027f*p.z-.063f*seconds,
                         .039f*p.z-.027f*p.x+.018f*seconds);
    float bank=smooth((n-.25f)*2.f);
    float low=1-smooth((y+.37f-2.1f*bank)/3.56f);
    return .018f+.016f*bank+low*(.005f+.025f*bank);
}
inline float contrast(Vec a,Vec b,float ya,float yb,float seconds){
    const float d=std::hypot(dist(a,b),ya-yb);
    if(d>=horizon)return 0;
    if(d<=3)return 1;
    float k=0;
    for(float t:{1.f/6,.5f,5.f/6})
        k+=opacityAt(a+(b-a)*t,ya+(yb-ya)*t,seconds);
    return std::exp(-(d-3)*k/3.f)*(1-smooth((d-shoulder)/(horizon-shoulder)));
}
inline float recognition(Vec a,Vec b,float ya,float yb,float seconds){
    // A shape can be barely visible for several metres before a bot can
    // recognise it. Scopes never lift the blackout at the back of a bank.
    return smooth((contrast(a,b,ya,yb,seconds)-.047f)*3.6f);
}
}
