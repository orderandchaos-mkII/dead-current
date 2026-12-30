#pragma once
#include "device-pose.hpp"
#include "heave.hpp"

namespace dc::maskPose {
// The joint is on the centre of the seal. All nine filters fit this seat.
// Millimetres are only used at the boundary with the weapon model.
constexpr V3 wrist{-.171f,-.065f,-.078f};
inline WeaponJoint field(const HeavePose &h,V3 head,V3 neck,float pitch,bool prone) {
    const float tilt=-.78f*pitch;
    const auto seat=WeaponJoint::pose(head,0,tilt);
    V3 start=seat.at({0,-.102f-.016f*h.release,.137f+.126f*h.release});
    const V3 hold=neck+V3{-.296f-.035f*h.squeeze,
                          prone?.012f:-.079f-.091f*h.bend+.025f*h.breath,
                          (prone?.374f:.413f)+.026f*h.squeeze};
    const float t=h.aside;
    const V3 centre=start+(hold-start)*t+V3{-.045f,.016f,.086f}*(4*t*(1-t));
    return WeaponJoint::pose(centre,.23f*t,tilt*(1-t)+(.27f+.08f*h.squeeze)*t,-1.10f*t);
}
// Slide the grip along the near side of cover before solving the elbow.
// Expanding the obstacle keeps the outer cartridge clear even if the palm
// itself could reach the target. Only a released mask needs this query.
inline void clearance(WeaponJoint &joint,const Actor &a,float yaw,WorldState bits,float release) {
    const Vec side=right(yaw),along=front(yaw);
    const Vec desired=a.pos+side*joint.origin.x+along*joint.origin.z;
    const float level=a.floor(bits)+a.jump+joint.origin.y;
    Ray reach{a.pos,desired,level,level};
    constexpr float radius=.173f, height=.091f;
    auto slide=[&](Block b) {
        b.w+=2*radius; b.d+=2*radius;
        b.y-=height; b.h+=2*height;
        float lo,hi;
        if(!reach.intersectWorld(b,bits,lo,hi) || lo<=0)return;
        const auto dp=reach.b-a.pos;
        const auto hit=a.pos+dp*lo;
        const auto x=std::abs(hit.x-b.x)-.5f*b.w;
        const auto z=std::abs(hit.z-b.z)-.5f*b.d;
        if(x>=z)reach.b.x=hit.x;
        else reach.b.z=hit.z;
    };
    const Vec pad{radius,radius};
    const Vec low{std::min(desired.x,a.pos.x),std::min(desired.z,a.pos.z)};
    const Vec high{std::max(desired.x,a.pos.x),std::max(desired.z,a.pos.z)};
    spatial(bits).visitSolids(low-pad,high+pad,slide);
#ifdef DC_FULL_DISTRICTS
    if(bits.liftTravel<44)slide(bits.shutter());
#endif
    const auto &doors=world(bits).barriers();
    for(int i=0;i<int(doors.size());++i) {
        if(dist(a.pos,doors[i])>doors[i].width+1.4f)continue;
        gateContact(bits,i,doors[i],[&](const Block &leaf){slide(leaf);return false;});
    }
    const auto delta=(reach.b-desired)*release;
    joint.origin.x+=delta.x*side.x+delta.z*side.z;
    joint.origin.z+=delta.x*along.x+delta.z*along.z;
}
inline WeaponJoint view(const HeavePose &h) {
    // From behind the mask the near seal starts below the lens. Pull it
    // forward first, then let the cartridge swing out of the sight line.
    const float t=h.aside;
    const V3 start{-.025f,-.213f+.081f*h.release,.119f+.19f*h.release};
    const V3 held{-.319f-.022f*h.squeeze,-.142f-.036f*h.squeeze+.022f*h.breath,
                  .497f+.021f*h.squeeze};
    const V3 centre=start+(held-start)*t+V3{-.029f,.033f,.038f}*(4*t*(1-t));
    return WeaponJoint::pose(centre,.14f*t,.23f*h.release-.08f*h.squeeze,-1.19f*t);
}

void firstPerson(Renderer &,const wear::Outfit &,bool helmet,const WeaponJoint &,float release);
void emptyHand(Renderer &,const WeaponJoint &,float grasp);
} // namespace dc::maskPose
