#pragma once
#include "vec3.hpp"
#include <array>
#include <cstdint>

namespace dc {
namespace rig {
enum Node {
    HipL,HipR,ShoulderL,ShoulderR,Front,SpinePad,Skull,
    KneeL,KneeR,AnkleL,AnkleR,ToeL,ToeR,ElbowL,ElbowR,HandL,HandR,CountNodes
};
using Pose=std::array<V3,CountNodes>;
}

// Visible body state in an Actor, including a lag compensation sample.
// Relative to the protected actor footprint and its local ground level.
// 1/64 m per component, less than 8 mm rounding error on each axis.
struct Tumble {
    static constexpr int flight=36, ground=14, brace=25, rise=27;
    static constexpr int recovery=ground+brace+rise, duration=flight+recovery;
    struct Joint { int8_t x,y,z; };
    uint8_t frame=0,wall=0;
    std::array<Joint,rig::CountNodes> joints{};
    bool active()const{return frame!=0;}
    int age()const{return frame-1;}
    V3 point(int n)const {
        auto p=joints[n];
        return {p.x/64.f,1.5f+p.y/64.f,p.z/64.f};
    }
    // Render only. Never extrapolate past an impact or blend into a
    // different launch after packet loss.
    void interpolate(const Tumble &from,float t) {
        if(!active() || !from.active() || from.frame>=frame || frame-from.frame>6 || from.wall!=wall)return;
        auto mix=[&](int a,int b){return int8_t(std::round(a+(b-a)*std::clamp(t,0.f,1.f)));};
        for(int i=0;i<rig::CountNodes;i++) {
            auto a=from.joints[i],b=joints[i];
            joints[i]={mix(a.x,b.x),mix(a.y,b.y),mix(a.z,b.z)};
        }
        frame=uint8_t(mix(from.frame,frame));
    }
    bool valid()const;
};
static_assert(sizeof(Tumble)==53);

// Full precision is needed only by the host while a body is in motion.
// One set per thrower, a captive may never occupy both.
struct ThrowBody {
    rig::Pose joints{},previous{};
    V3 root{},direction{};
    int actor=-1,started=0;
    float turn=0,lean=0;
    bool landed=false;
};
} // namespace dc
