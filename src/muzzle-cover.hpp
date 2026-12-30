#pragma once
#include "game.hpp"
#include "vec3.hpp"

namespace dc {
// Occluders for one short-range light. Reuse the collision grid and live
// gate leaves rather than rendering six shadow views per discharge. Bounds
// are relative to the light so the depth tests stay stable at map edges.
struct MuzzleCover {
    static constexpr int limit=16;
    static constexpr float radius=8.f;
    std::array<float,limit*6> bounds{};
    int count=0;

    // A real wall can catch a flash even when the posed barrel extends
    // through it. A fine mesh with no matching light blocker cannot.
    bool contains(V3 relative) const {
        for(int i=0;i<count;++i) {
            const auto *p=bounds.data()+6*i;
            if(relative.x>=p[0] && relative.y>=p[1] && relative.z>=p[2] &&
               relative.x<=p[3] && relative.y<=p[4] && relative.z<=p[5])return true;
        }
        return false;
    }

    MuzzleCover(WorldState bits,V3 at) {
        std::array<float,limit> priority{};
        bool movingPart=true;
        auto visit=[&](const Block &block) {
            if(block.openMesh() || block.h<.035f || block.w<=0 || block.d<=0)return false;
            const float x=block.x-at.x,z=block.z-at.z,w=block.w*.5f,d=block.d*.5f;
            const float dx=std::max(0.f,std::abs(x)-w),dz=std::max(0.f,std::abs(z)-d);
            if(dx*dx+dz*dz>=radius*radius)return false;
            const float y=elevation(block,bits)+block.y-at.y,top=y+block.h;
            const float low=!movingPart && block.y==0 && block.masonry()?std::min(y,-radius):y;
            const float dy=std::max({low,-top,0.f});
            const float r2=dx*dx+dy*dy+dz*dz;
            if(r2>=radius*radius || r2<.000001f)return false;
            // Prefer nearby walls and slabs to small fittings. Clamp the
            // dimensions so a distant warehouse never displaces a jamb.
            const float a=std::min(block.w,4.f),b=std::min(block.d,4.f),c=std::min(block.h,4.f);
            // A narrow moving leaf still closes the sight line. Reserve its
            // place even among the many slabs above a multi-storey entrance.
            const float score=movingPart?256.f-r2:(a*b+b*c+c*a)/(.25f+r2+dy*dy);
            int i=count;
            if(i==limit) {
                i=int(std::min_element(priority.begin(),priority.end())-priority.begin());
                if(score<=priority[i])return false;
            } else ++count;
            priority[i]=score;
            auto *p=bounds.data()+6*i;
            p[0]=x-w;p[1]=low;p[2]=z-d;
            p[3]=x+w;p[4]=top;p[5]=z+d;
            return false; // gateContact must also visit the second moving leaf
        };
        const auto &doors=world(bits).barriers();
        for(int i=0;i<int(doors.size());++i)gateContact(bits,i,doors[i],visit);
#ifdef DC_FULL_DISTRICTS
        if(bits.liftTravel<44)visit(bits.shutter());
#endif
        movingPart=false;
        spatial(bits).visitSolids({at.x-radius,at.z-radius},{at.x+radius,at.z+radius},visit,false);
    }
};
} // namespace dc
