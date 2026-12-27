#pragma once
#include "receiver.hpp"

namespace dc {
#ifdef DC_FULL_DISTRICTS
// The lamp is wired to the extraction timer. The safety edge can hold
// an expired lift open, so door position alone cannot mean "in service".
struct LiftSignal {
    Light bulb;
    bool service,lit;
    explicit LiftSignal(const Game &g) {
        const auto &pad=trial::layout(g.bits.district).lifts.front();
        int left=int(g.switchboard.liftUntil)-g.time;
        service=left>0;
        bulb={pad.pos+pad.facing*1.752f,elevation(g.bits.shutter(),g.bits)+3.047f,service?2:3};
        lit=(!service || left>6*60 || left%42<26) && !g.outage(bulb);
    }
};
#endif

// The glass on each receiver follows exactly the same two and three
// bell patterns as the audio. No position is sent to the HUD.
inline void exchangeDetails(Renderer &r,const Game &g,Vec camera,int viewer) {
    const auto &board=g.switchboard;
    const int area=g.bits.district;
    for(int k=0;k<telephoneCount(g.bits);++k) {
        const auto &phone=exchanges[area][k];
        float range=dist(camera,phone.pos);
        if(range<32)
            Receiver::cradle(area,k,g.bits).display(r,g,board.lines[k],viewer,range<8);
        // Only the wall sets have a line lamp. The rotary receivers use the bell.
        if (k==(!mapSize::full && area==1?1:2) || dist(camera,phone.pos)>14)continue;
        const bool active=board.lines[k].connected();
        if (!active && !board.ringing(k,g.time,g.bits))continue;
        const int beat=k==board.callback ? (g.time-board.returnAt)%431 : phone.beat(g.time);
        const int step=k==board.callback ? 46 : phone.second-phone.first;
        const int count=k==board.callback ? 3 : 2;
        const bool lit=active || (beat<count*step && beat%step<26);
#ifdef DC_FULL_DISTRICTS
        const auto &lamp=trial::layout(area).pilots[k];
        const Vec p=lamp.pos;
        r.box(p.x,lamp.height+elevation(p,g.bits)-.045f,p.z,.15f,.068f,.15f,
              lit?(active?mint:pink):rust,lit?1:0);
#else
        const Vec p=phone.pos+phone.facing*.045f;
        r.box(p.x,phone.height+elevation(p,g.bits),p.z,.056f,.037f,.056f,lit?(active?mint:orange):rust,lit?1:0);
#endif
    }
    const Vec pad=Exchange::cage(g.bits);
    if (dist(camera,pad)<38) {
        // The slats feed into the roller at the lintel. The service clock
        // is absolute, including for a client arriving mid-cycle.
#ifdef DC_FULL_DISTRICTS
        const float opening=g.bits.liftOpening();
        const auto shutter=g.bits.shutter();
        const float side=shutter.z>pad.z ? -1.f : 1.f;
        const float baseY=elevation(shutter,g.bits);
#else
        const int left=board.liftUntil-g.time;
        const float u=clamp(std::min(left,Exchange::liftTicks-left)/44.f,0.f,1.f);
        const float opening=u*u*(3-2*u);
        const float side=area==1 ? -1.f:1.f;
        const float baseY=0;
#endif
        auto box=[&](float x,float y,float d,float w,float h,float t,Color color,float mat=0) {
            r.box(pad.x+x*side,baseY+y,pad.z+side*d,w,h,t,color,mat);
        };
        const size_t slats=r.data.size();
        auto raise=[&](float height) {
            for(size_t k=slats;k<r.data.size();++k)r.data[k].slide({0,height,0});
        };
#ifdef DC_FULL_DISTRICTS
        // Keep all slats inside the collision volume through the whole
        // cycle. A steel backing closes the rebates between the slats.
        if(opening<1.f) {
            box(0,0,-1.437f,shutter.w,shutter.h,.034f,ink);
            const float rise=(shutter.y+shutter.h)/12.f;
            for(int i=0;i<12;i++) {
                float h=std::min(rise-.014f,shutter.h-i*rise);
                if(h<=0)break;
                box(0,i*rise,-1.462f,shutter.w,h,.017f,
                    i==0?ink:i%4==2?steel*.78f:steel*.57f);
            }
            raise(shutter.y);
        }
        const LiftSignal signal(g);
        box(0,2.951f,-1.63f,1.08f,.208f,.17f,ink);
        box(0,3.156f,-1.673f,1.15f,.034f,.253f,steel*.6f);
        const auto lens=signal.lit?(signal.service?mint:gold):steel*.36f;
        box(0,signal.bulb.y-baseY-.052f,-dist(signal.bulb,pad),.908f,.104f,.081f,lens,signal.lit?1:0);
        for(float x:{-.31f,.31f})box(x,2.981f,-1.796f,.024f,.144f,.018f,ink);
        if(signal.lit && signal.service)
            box(0,2.906f,-1.559f,2.327f,.045f,.039f,mint*.69f,1);
#else
        if(opening<1.f) {
            for(int i=0;i<12;i++){
                const float base=.074f+.236f*i;
                const float height=2.889f-base-opening*2.836f;
                if(height<=.002f)break;
                box(0,base,-1.437f,2.483f,std::min(.222f,height),.067f,
                    i==0?ink:i%4==2?steel*.78f:steel*.57f);
                if(i==0)box(0,base+.043f,-1.394f,2.23f,.041f,.033f,rust);
            }
            raise(opening*2.836f);
        }
        if (left>0 && (left>6*60 || left%42<26)) {
            box(.858f,3.118f,-1.202f,.533f,.211f,.02f,mint,1);
            box(.858f,3.116f,-1.181f,.045f,.216f,.023f,ink);
            box(0,2.901f,-1.232f,1.884f,.041f,.043f,mint*.69f,1);
        }
#endif
    }
    // Seven holes in a spool, seven wax stubs set into the same pattern.
    const auto &rite=g.rite;
    const Vec shrine=Haunting::choir(world(g.bits).rooms[0]);
    for(int k=0;k<3;k++) {
        bool floor=k==2;
        Vec p=floor?shrine:cabinets[area][k].centre;
        if(dist(p,camera)>14) continue;
        const bool finished=rite.seals&(1<<k);
        const int touched=rite.station==k ? g.time-rite.started : 0;
        const int filled=finished ? 7 : (touched*7)/rite.ticks();
        const float y=elevation(p,g.bits);
        for(int j=0;j<7;++j) {
            const float a=j*(2*pi/7)-pi*.5f;
            const bool on=j<filled;
            if(floor) {
                if(!on)continue;
                const float h=.095f+(j%3)*.016f;
                r.box(p.x+.665f*std::cos(a),y+h,p.z+.665f*std::sin(a),
                      .036f,.059f+.014f*std::sin(g.time*.207f+j),.036f,pink,1);
            } else {
                Vec normal=cabinets[area][k].facing;
                Vec at=p+normal*.284f+Vec{normal.z,-normal.x}*(.051f*std::cos(a));
                r.box(at.x,y+1.413f-.051f*std::sin(a),at.z,.021f,.021f,.021f,
                      on ? pink : Color{.77f,.214f,.19f},on?1:0);
            }
        }
    }
}
} // namespace dc
