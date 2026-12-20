#pragma once
#include "handpiece.hpp"
#include "human-pose.hpp"
namespace dc {
struct Receiver {
    V3 centre,axis,face,jack;
    Color tint;
    float span;
    static Receiver cradle(int area,int k,WorldState bits) {
        // Socket positions are in local space on the three housings.
        const bool rotary=k==(!mapSize::full && area==1?1:2),booth=(mapSize::full || area!=1) && k==1;
#ifdef DC_FULL_DISTRICTS
        const auto &point=trial::layout(area).mounts[k];
        const Vec n=point.facing,p=point.pos;
        const V3 home{p.x,point.height+elevation(p,bits),p.z};
        const V3 x{n.z,0,-n.x},front{n.x,0,n.z},up{0,1,0};
        if(rotary)return {home,x,up*-1,home-x*.143f-up*.188f+front*.169f,
                          {.351f,.109f,.153f},.34f};
        if(booth)return {home,up,front*-1,home+x*.16f-up*.342f,
                         {.094f,.077f,.164f},.443f};
        return {home,up,front*-1,home+x*.291f-up*.368f-front*.082f,
                {.739f,.069f,.113f},.406f};
#else
        const auto &phone=exchanges[area][k];
        float yaw=rotary?(area?.11f:pi+.22f):booth?pi/2:area?pi:0;
        float y=rotary?(area?1.035f:.811f):booth?0:1.096f;
        Vec pos=phone.pos;
        if(!rotary && !booth)pos.z+=area?.108f:-.104f;
        V3 base{pos.x,y+elevation(pos,bits),pos.z};
        V3 x{std::cos(yaw),0,-std::sin(yaw)},up{0,1,0},z{std::sin(yaw),0,std::cos(yaw)};
        auto at=[&](float a,float b,float c){return base+x*a+up*b+z*c;};
        if(rotary)return {at(0,.164f,-.081f),x,up*-1,at(-.103f,.054f,.062f),
                          {.536f,.063f,.15f},.234f};
        if(booth)return {at(-.197f,1.439f,-.133f),up,z*-1,at(-.037f,1.097f,-.124f),
                         {.094f,.077f,.164f},.443f};
        return {at(-.148f,.477f,.135f),up,z*-1,at(.057f,.121f,.081f),
                {.649f,.039f,.101f},.386f};
#endif
    }
    void display(Renderer &r,const Game &g,const Connection &line,int viewer,bool detail) const {
        int owner=line.holder(g.time);
        if(owner>=0 && owner==viewer)return;
        V3 p=centre,dir=axis,normal=face;
        float raise=0;
        if(owner>=0 && g.a[owner].hp>0 && !g.held(owner)) {
            const auto &v=g.a[owner];
            raise=Haunting::curve(line.raised(g.time));
            HumanPose pose(v,g.time*tick,detail);
            pose.phone=raise;
            const auto hand=pose.arm(1).glove;
            auto rightVec=right(v.yaw),ahead=front(v.yaw);
            V3 x{rightVec.x,0,rightVec.z},z{ahead.x,0,ahead.z};
            V3 wrist=V3{v.pos.x,elevation(v.pos,g.bits)+v.jump,v.pos.z}+
                x*(hand.x-.023f)+V3{0,hand.y,0}+z*hand.z;
            p=centre+(wrist-centre)*raise;
            dir=Sculpt::unit(axis*(1-raise)+V3{0,.84f*raise,0}-z*(.51f*raise));
            normal=Sculpt::unit(face*(1-raise)-x*raise+z*(.018f*raise));
        }
        Sculpt s{r};
        float length=span+(.261f-span)*raise;
        V3 a=p-dir*(length*.5f),b=p+dir*(length*.5f);
        handsetGrip(s,a,b,normal,tint,detail);
        phoneCord(s,a,jack,(.12f+.28f*raise)*(span>.24f?1.45f:.73f),ink,
                  detail && owner>=0?17:0,g.time*.061f);
    }
};
} // namespace dc
