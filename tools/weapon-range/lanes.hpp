#pragma once
#include "game.hpp"

// The interactive study and the camera use the same firing lanes.
// Both run the normal trigger, simulation, presentation and mixer.
namespace dc::range {
enum Lane { Gate, Masonry, Puddle, Timber, Plate, Venin, Yard, Alley, Count };
struct Station { Vec from,to;float pitch; };
constexpr Station stations[]={
#ifdef DC_HIGHCROSS
    {{57.36f,-112.5f},{51.86f,-112.5f},-.043f},
    {{-166.72f,-297},{-170.36f,-297},-.045f},
    {{-167,-157},{-167,-163},-.265f},
    {{66.6f,117},{61.8f,117},-.089f},
    {{-2,-30},{-2,-40},-.060f},
    {{254,-60},{264,-60},-.060f},
    {{-3,-8},{11,-8},-.037f},
    {{-4,-14},{-18,-14},-.037f}
#else
    {{-62,-128.5f},{-62,-121.36f},-.039f},
    {{58.5f,134.86f},{60.5f,126.86f},-.039f},
    {{-95,-22},{-95,-29},-.251f},
    {{-18.2f,97.6f},{-18.2f,91.6f},-.057f},
    {{33.3f,-135},{33.3f,-125},-.060f},
    {{33.3f,-135},{33.3f,-125},-.060f},
    {{16.955f,40.845f},{16.955f,26.845f},-.039f},
    {{-54.86f,105.9f},{-44.86f,107.5f},-.039f}
#endif
};
static_assert(std::size(stations)==Count);
constexpr Lane lanes[]{Masonry,Gate,Puddle,Yard,Alley,Timber,Plate,Venin};
static_assert(std::size(lanes)==frameCount);
// Try both shoulders of the lane. A waist-high barrier may let a shot
// through at head height while still blocking the camera's view of the gun.
inline void observer(Game &g,Lane lane,float yaw) {
    const bool live=lane==Plate || lane==Venin;
    const float centre=live?3.16f:lane==Puddle?2.75f:2.04f;
    const Vec forward=front(yaw),side{-forward.z,forward.x};
    const auto &shooter=g.a[0];
    const Vec origin=shooter.pos, focus=origin+forward*centre;
    auto &eye=g.a[clients-1];
    eye={};
    float best=1.e6f;
    for(float scale:{1.f,-1.f,1.22f,-1.22f,.85f,-.85f}) {
        const Vec p=focus+side*((live?4.29f:3.41f)*scale);
        if(blocked(p,g.bits,.17f))continue;
        auto loss=[&](Vec to,float h){
            return Ray{p,to,elevation(p,g.bits)+eye.eye(),elevation(to,g.bits)+h}.loss(g.bits);
        };
        const float score=loss(origin,1.36f)+loss(focus,1.23f)+loss(focus+forward*centre,.95f);
        if(score<best) {eye.pos=p;best=score;}
        if(score==0)break;
    }
    if(best>=1.e6f)eye.pos=focus+side*3.4f;
    eye.yaw=std::atan2(focus.x-eye.pos.x,eye.pos.z-focus.z);
    const float h=lane==Puddle?.71f:live?.98f:1.13f;
    eye.pitch=std::atan2(elevation(focus,g.bits)+h-eye.eye(g.bits),dist(eye.pos,focus));
}
inline void target(Game &g,Lane lane,float yaw,int dazed) {
    if(lane==Venin) {
        auto &a=g.a[clients];
        a={};
        a.pos=g.a[0].pos+front(yaw)*5.8f;
        a.hp=83;
        a.faction=2;
        a.look=uint8_t(dc::Venin<<4);
        a.yaw=yaw+pi;
        g.bots[clients].dazed=dazed;
    } else if(lane==Plate) {
        g.a[1].pos=g.a[0].pos+front(yaw)*6.45f;
        g.p[1].gear.worn[Body-Head]=Weave;
        g.p[1].gear.worn[Head-Head]=Visor;
        g.appearance(1);
        g.input[1].yaw=yaw+pi-.1f;
    }
}
} // namespace dc::range
