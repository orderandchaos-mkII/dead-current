#pragma once
#include "game.hpp"
#include <stdexcept>

namespace dc::returnTest {
// Place a target on the painted approach, then run the actual controller.
// Walking route tests reach this point using their existing pathfinder.
inline Vec approach(Vec centre,WorldState bits,bool lift=false) {
    const float radius=lift?.84f:2.16f;
    for(float side:{centre.z>0?-1.f:1.f,centre.z>0?1.f:-1.f}){
        Vec goal=centre+Vec{0,side*radius};
        for(const auto &gate:world(bits).exits)
            if(gate.sideways() && dist(gate,centre)<.1f)goal=centre+Vec{side*radius,0};
        if(!blocked(goal,bits,.53f))return goal;
    }
    throw std::runtime_error("No safe approach to the return field");
}
inline void cross(Game &g,int id=0) {
    auto &v=g.a[id];
    const auto &charge=g.p[id].portal;
    if(!charge.open() || v.hp<=0 || g.p[id].result)throw std::runtime_error("Portal has not opened");
    const Vec centre=g.aperture(charge.station);
    if(v.pose && !g.command(id,{Action::Pose,0}))throw std::runtime_error("Could not stand at portal");
    bool jumped=false;
    for(int i=0;i<175 && v.hp>0;++i){
        const Vec d=centre-v.pos;
        g.input[id]={std::atan2(d.x,-d.z),0,0,1};
        if(!jumped && d.len()<.78f){
            jumped=g.command(id,{Action::Jump});
            if(!jumped)throw std::runtime_error("Jump refused");
        }
        g.step();
    }
    if(!jumped || g.p[id].result!=1)
        throw std::runtime_error("Portal crossing failed, hp "+std::to_string(v.hp)+
            ", station "+std::to_string(charge.station)+", offset "+std::to_string(v.pos.x-centre.x)+
            " / "+std::to_string(v.pos.z-centre.z)+", loss "+std::to_string(g.reports[id].total()));
}
} // namespace dc::returnTest
