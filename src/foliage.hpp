#pragma once
#include "game.hpp"

namespace dc::leafSound {
// Sound order in tools/atmosphere/vegetation.py. Keep the gait separate
// from the plant so going prone changes the stroke, not the species.
enum Kind : uint8_t { Grass, Stems, Leaves, Brush, Count };
enum Gait : uint8_t { Walk, Sneak, Run, Crawl, Gaits };
constexpr int takes=4;
inline bool valid(const Event &e) {
    return e.kind==Sound::Foliage && e.who>=0 && e.who<actors && e.tone<Count &&
           e.mass<Gaits && e.take<takes && e.volume>0 && e.volume<=1.25f &&
           !e.timbre && !e.hit && !e.recording && !e.swallowed && e.muzzle==None;
}
inline float reach(const Event &e) {return 2.f+15.f*e.volume;}
constexpr float rate[Gaits]={1.f,.91f,1.13f,.74f};

#ifdef DC_FULL_DISTRICTS
struct Contact {
    Kind kind=Grass;
    float level=0;
};
// Index layout in tools/studio-rs/src/undergrowth/contacts.rs. Search the
// swept footprint, including neighbours across tile edges. Keep only the
// strongest stroke when several plants overlap the same sleeve.
inline Contact sweep(const trial::Planting &tiles,Vec a,Vec b,float deck,float body) {
    Contact best;
    if(!tiles.starts || !tiles.roots)return best;
    const Vec step=b-a;
    const float inv=1.f/std::max(.0000001f,step.x*step.x+step.z*step.z);
    constexpr float gain[Count]={.46f,.80f,.69f,1.f};
    constexpr float maxRadius=1.5f;
    const float pad=maxRadius+body;
    auto cell=[](float x){return clamp(int((x+512.f)*.125f),0,127);};
    const int left=cell(std::min(a.x,b.x)-pad),right=cell(std::max(a.x,b.x)+pad);
    const int nearZ=cell(std::min(a.z,b.z)-pad),farZ=cell(std::max(a.z,b.z)+pad);
    for(int z=nearZ;z<=farZ;++z)for(int x=left;x<=right;++x) {
        const int tile=x+z*128;
        for(auto i=tiles.starts[tile];i<tiles.starts[tile+1];++i) {
            const auto bits=tiles.roots[i];
            const Vec root{8*x-512+(float(bits&255)+.5f)/32,
                           8*z-512+(float((bits>>8)&255)+.5f)/32};
            const Vec to=root-a;
            const float t=clamp((to.x*step.x+to.z*step.z)*inv,0.f,1.f);
            const Vec d=to-step*t;
            const float r=float((bits>>16)&127)/64+body;
            const float d2=d.x*d.x+d.z*d.z;
            if(d2>=r*r)continue;
            const float lift=(int((bits>>23)&31)-6)*.025f;
            const auto kind=Kind((bits>>28)&3);
            if(std::abs(deck-lift)>(kind==Grass?.26f:.48f))continue;
            float strength=gain[kind]*(1.f-.44f*d2/(r*r));
            if(strength>best.level)best={kind,strength};
        }
    }
    return best;
}
#endif
} // namespace dc::leafSound
