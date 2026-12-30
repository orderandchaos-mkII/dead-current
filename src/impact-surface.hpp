#pragma once
#include "puddles.hpp"

namespace dc {
// The mixer and the painter must agree, including on temporary rain pools.
// Search the contact cell, not every wall in the district for every pellet.
inline Floor impactSurface(Vec at,float y,float ny,WorldState bits,int time) {
    constexpr float slop=.023f;
    if(ny>.95f && y<=elevation(at,bits)+.09f)
        return rainfall::surface(at,bits,time);
    auto touches=[&](const Block &b) {
        if(!inside(at,b,slop))return false;
        const float height=y-elevation(b,bits)-b.y;
        return height>=-slop && height<=b.h+slop;
    };
    const auto &doors=world(bits).barriers();
    for(int i=0;i<int(doors.size());i++)
        if(inside(at,doors[i].shape(),slop) && gateContact(bits,i,doors[i],touches))return Metal;
#ifdef DC_FULL_DISTRICTS
    if(bits.liftTravel<44 && touches(bits.shutter()))return Metal;
#endif
    const auto &cell=spatial(bits).get(at);
    for(size_t i=cell.structures;i<cell.solid.size();++i)
        if(touches(*cell.solid[i]))return Timber;
    for(size_t i=0;i<cell.structures;++i)
        if(cell.solid[i]->penetrable() && touches(*cell.solid[i]))return Metal;
    return Road;
}

// All fragments of one shell share the authoritative release tick. This
// preserves a single slug's full trail even when it has lost most of its energy.
inline bool scatterTrace(const vector<Strike> &effects,const Strike &shot) {
    int count=0;
    for(const auto &s:effects)
        if(s.kind<=Fx::Contact && s.owner==shot.owner && s.frame==shot.frame &&
           s.round==shot.round && ++count>1)return true;
    return false;
}

inline const Event *plateContact(const Game &g,const Strike &s) {
    const Event *nearest=nullptr;
    float distance=.85f;
    for(const auto &e:g.events) {
        if(e.kind!=Sound::PlateHit && e.kind!=Sound::PlateBreak)continue;
        const float d=dist(e.pos,s.to);
        const bool split=nearest && e.who==nearest->who &&
                         nearest->kind==Sound::PlateHit && e.kind==Sound::PlateBreak;
        if(d<distance || (split && d==distance)) {distance=d;nearest=&e;}
    }
    return nearest;
}
} // namespace dc
