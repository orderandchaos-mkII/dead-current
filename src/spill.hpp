#pragma once
#include "game.hpp"

namespace dc::spill {
// The visual ground is a little higher on poured indoor floors. A vertical
// probe also finds upper decks, stairs and cover under a bent-over character.
inline float landing(WorldState bits,Vec at,float start) {
    const float y=elevation(at,bits);
    float best=y+(room(at,bits)<0?.009f:.037f);
    Ray drop{at,at,start,y-.2f};
    spatial(bits).trace(at,at,false,[&](const Block &b) {
        float lo,hi;
        if(drop.intersectWorld(b,bits,lo,hi) && lo>0)best=std::max(best,start+(drop.h-start)*lo+.009f);
        return false;
    });
    return best;
}

struct Contact {
    Vec point;
    float y,angle;
    int flight;
};
// Use the same trajectory for the visible jet and its audible impact.
// Keep a fixed launch pose even if the player turns during the fall.
inline Contact cast(const Actor &a,WorldState bits,bool second) {
    const float angle=a.yaw+(second?.092f:-.108f);
    const float floor=a.floor(bits);
    // Mouth clearance at contraction, independent of local rig smoothing.
    const float height=a.jump+(a.pose==2?.20f:a.creeping()?.78f:
        (second?1.07f:1.03f)-.67f*a.crouch());
    const float span=(second?.843f:1.067f)*clamp(std::sqrt(height),.44f,1.f);
    const float probe=floor+std::min(.34f,height);
    Vec at=a.pos+front(angle)*span;
    for(int n=0;n<8 && Ray{a.pos,at,probe,probe}.loss(bits,true)>0;++n)
        at=a.pos+(at-a.pos)*.73f;
    float y=landing(bits,at,floor+height);
    if(y>floor+height-.058f) {at=a.pos;y=floor+.046f;}
    const float drop=std::max(.05f,floor+height-y);
    const float down=second?2.3f:2.7f;
    const int flight=std::max(4,int(std::lround(60.f*(std::sqrt(down*down+19.62f*drop)-down)/9.81f)));
    return {at,y,angle,flight};
}
} // namespace dc::spill
