#pragma once
#include "horror-space.hpp"
#include "render.hpp"

namespace dc {
// The travel volume protects the whole walking pose. A committed swing,
// an antler or a whip can still extend outside it. Ease just the reaching
// end to a stop at the solid surface. Apply before casting shadows, after
// animation, and leave gallery studies and simulated ragdolls alone.
inline void containReach(vector<Vertex> &data,size_t first,Vec at,WorldState bits,
                         nav::Hull hull,float base=0) {
    if(first>=data.size())return;
    float reach2=0,top=0;
    for(size_t i=first;i<data.size();i++){
        const auto &p=data[i].p;
        const float x=p.x-at.x,z=p.z-at.z;
        reach2=std::max(reach2,x*x+z*z);
        top=std::max(top,p.y-base);
    }
    constexpr float soft=.09f,margin=.014f;
    if(reach2<(hull.radius-soft)*(hull.radius-soft) && top<hull.height-soft)return;
    const float reach=std::sqrt(reach2)+soft;
    const float floor=elevation(at,bits);
    struct Face {Vec axis;float distance,low,high;};
    vector<Face> faces;
    float headroom=top+soft;
    auto collect=[&](const Block &wall) {
        const float x=wall.x-at.x,z=wall.z-at.z;
        Vec delta{x-clamp(x,-wall.w*.5f,wall.w*.5f),z-clamp(z,-wall.d*.5f,wall.d*.5f)};
        const float d2=delta.x*delta.x+delta.z*delta.z;
        if(d2>=reach*reach)return;
        const float bottom=elevation(wall,bits)+wall.y-floor;
        if(bottom>top+soft || bottom+wall.h<0)return;
        if(wall.y>0 && bottom>=hull.height-.04f && d2<hull.radius*hull.radius) {
            headroom=std::min(headroom,bottom);
            return;
        }
        if(d2<.0001f)return;
        const float d=std::sqrt(d2);
        const Vec normal=delta*(1.f/d);
        // Joined facade strips often present the exact same surface.
        for(auto &f:faces)if(std::abs(f.distance-d)<.001f &&
            std::abs(f.axis.x-normal.x)+std::abs(f.axis.z-normal.z)<.0001f &&
            bottom<=f.high && bottom+wall.h>=f.low) {
            f.low=std::min(f.low,bottom);
            f.high=std::max(f.high,bottom+wall.h);
            return;
        }
        faces.push_back({normal,d,bottom,bottom+wall.h});
    };
    const Vec range{reach,reach};
    spatial(bits).visitSolids(at-range,at+range,collect);
    const auto &doors=world(bits).barriers();
    for(int j=0;j<int(doors.size());++j)
        gateContact(bits,j,doors[j],[&](const Block &leaf){collect(leaf);return false;});
#ifdef DC_FULL_DISTRICTS
    if(bits.liftTravel<44)collect(bits.shutter());
#endif
    if(faces.empty() && headroom>=top+soft)return;
    auto stop=[](float point,float limit){
        const float over=point-(limit-soft);
        return limit-soft+over*(soft-margin)/(over+soft-margin);
    };
    for(size_t i=first;i<data.size();i++) {
        auto &p=data[i].p;
        if(p.y-base>headroom-soft)p.y=base+stop(p.y-base,headroom);
        const float x=p.x-at.x,z=p.z-at.z;
        if(x*x+z*z<(hull.radius-soft)*(hull.radius-soft))continue;
        float fraction=1;
        for(const auto &face:faces) {
            const float along=x*face.axis.x+z*face.axis.z;
            if(along<=face.distance-soft || p.y-base<face.low-soft || p.y-base>face.high+soft)continue;
            fraction=std::min(fraction,stop(along,face.distance)/along);
        }
        // Use one correction along the reach so contact with a second
        // surface at a corner can never push the tip through the first.
        if(fraction<1){p.x=at.x+x*fraction;p.z=at.z+z*fraction;}
    }
}
} // namespace dc
