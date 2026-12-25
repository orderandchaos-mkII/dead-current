#pragma once
#include "game.hpp"
#include "leap.hpp"

namespace dc {
// Shared anchors for the close camera, the body, sight and contact. The
// server can evaluate a historic pose without an animation clock or a mesh.
struct ChoirPose {
    using C=Choir;
    struct Shape {
        float bend=0, draw=0, reach=0, slash=0, clasp=0, cast=0, slump=0, bow=0;
        Shape mix(const Shape &other,float f) const {
            auto m=[f](float l,float r){return l+(r-l)*f;};
            return {m(bend,other.bend),m(draw,other.draw),m(reach,other.reach),
                    m(slash,other.slash),m(clasp,other.clasp),m(cast,other.cast),
                    m(slump,other.slump),m(bow,other.bow)};
        }
    };
    static float ease(float f) {return Haunting::curve(f);}
    static Shape pose(C::Stage stage,float t) {
        Shape s;
        switch(stage) {
        case C::Waiting: s.bend=1.96f;break;
        case C::Stare: s.bend=1.96f-1.96f*ease((t-26)/12);break;
        case C::Gather:
            s.draw=ease(t/18)*(1-ease((t-24)/10));
            s.reach=ease((t-22)/12);
            s.bend=.35f*s.draw+.99f*s.reach;
            break;
        case C::Rush:s.reach=1;s.bend=.99f;break;
        case C::Winded: case C::Recover: {
            float span=stage==C::Winded?C::fatigue:C::respite;
            s.slump=1-ease((t-span+33)/33);
            s.bend=s.slump*(1.45f+.087f*std::sin(t*.145f));
            break;
        }
        case C::Swipe:
            s.draw=ease(t/9)*(1-ease((t-9)/10));
            s.slash=ease((t-7)/16);
            s.bend=.22f*s.draw+1.02f*s.slash;
            s.reach=ease((t-7)/10);
            break;
        case C::Hold:
            s.clasp=1;
            s.draw=ease((t-C::grip+20)/20);
            s.bend=.84f-.45f*ease(t/21)-.34f*s.draw;
            break;
        case C::Toss:
            s.cast=1-ease((t-8)/26);
            s.bend=s.cast*.91f;
            break;
        case C::Appeased:
            s.bow=ease(t/45);
            s.bend=1.16f*s.bow;
            break;
        case C::Collapse:
            s.slump=ease(t/27);
            s.bend=1.92f*s.slump;
            break;
        default:break;
        }
        return s;
    }
    Shape body{};
    leap::Pose bound{};
    float age=0, phase=0, stride=0, step=0, sway=0, drop=0, recoil=0, focus=0, weight=0;
    float floor=0, heel=0, sing=0, intake=0, sleep=0, meet=0;
    ChoirPose(const C &c,int now,WorldState bits) {
        age=std::max(0,c.age(now));
        const float blend=c.stage==C::Toss?6.f:c.stage==C::Winded?14.f:9.f;
        const Shape here=pose(c.stage,age);
        body=c.prior==C::Quiet ? here : pose(c.prior,c.priorAge).mix(here,ease(age/blend));
        phase=c.gait*(2*pi/65536.f);
        stride=c.pace/255.f;
        step=std::sin(phase)*stride;
        heel=std::cos(phase);
        sway=.034f*std::sin(now*.026f)+.107f*step;
        weight=.10f*stride*std::abs(heel);
        floor=elevation(c.pos,bits)+c.crossing.height();
        bound=leap::pose(leap::choir,c.crossing);
        // Fold the seven masks inwards against the shared keel. Both
        // contact lobes and the drawn heads use this same bend.
        body.bend+=.783f*bound.gather+.34f*bound.fold+.53f*bound.land+.277f*bound.follow;
        weight+=.09f*bound.drive+.104f*bound.rebound;
        sway+=.12f*bound.drive-.09f*bound.stretch;
        if(c.stage==C::Rising)drop=4.84f*(1-ease(age/65));
        if(c.stage==C::Appeased)drop=4.67f*ease((age-35)/61);
        if(c.stage==C::Collapse)drop=.97f*ease(age/28)+2.67f*ease((age-54)/42);
        if(c.hitAt && now>=c.hitAt)recoil=(1-ease((now-c.hitAt)/16.f))*std::sin((now-c.hitAt)*.29f);
        // Duck under low ceilings. Blend in a room's doorway rather than
        // snapping all seven masks when the centre crosses the threshold.
        float stoop=0;
        for(auto &r:world(bits).rooms)if(r.h<5.1f) {
            const float edge=std::max(std::abs(r.x-c.pos.x)-r.w*.5f,std::abs(r.z-c.pos.z)-r.d*.5f);
            stoop=std::max(stoop,ease((2.4f-edge)/2.4f)*(4.97f-r.h));
        }
        // Doors are lower than the rooms they serve. Ease the masks
        // down before the leading face reaches the lintel.
        for(const auto &gate:world(bits).doors) {
            float edge=std::max(std::abs(gate.z-c.pos.z)-1.12f,std::abs(gate.x-c.pos.x)-1.51f);
            stoop=std::max(stoop,2.04f*ease(1.f-edge/1.21f));
        }
        if(!bits.district && inside(c.pos,kioskArea,1))stoop=std::max(stoop,1.33f);
        body.bend=std::max(body.bend,stoop);
        meet=c.stage==C::Waiting?1.f:c.stage==C::Stare ? 1-ease((age-26)/12) : 0.f;
        if(c.stage==C::Waiting) sleep=1;
        else if(c.stage==C::Stare)sleep=1-ease((age-7)/10);
        else if(c.stage==C::Rising)sleep=1-ease((age-72)/36);
        else if(c.stage==C::Appeased)sleep=ease(age/18);
        else if(c.stage==C::Roam)sleep=.64f;
        else if(c.stage==C::Recover || c.stage==C::Winded)sleep=.6f*body.slump;
        focus=body.clasp*(1-body.draw);
        if(c.callAt && c.stage!=C::Rising && now>=c.callAt) {
            float beat=now-c.callAt;
            sing=ease((beat+3)/7.f)*(1-ease((beat-15)/26.f));
            intake=ease((beat-17)/12.f)*(1-ease((beat-29)/12.f));
        }
    }
    float slack(const C &c,int k,int now) const {
        if(c.stage==C::Appeased || c.singing(k))return 0;
        if(c.stage==C::Collapse)return ease((age-3*std::abs(k))/23.f);
        if(k==c.severed && c.lostAt)return ease((now-c.lostAt)/17.f);
        return 1;
    }
    float cheek(int k) const {return .485f*k*(1-.093f*body.bend);}
    float height(int k,float slack=0) const {
        return 4.04f-.182f*std::abs(k)-body.bend*(1-.092f*std::abs(k))
               -.127f*std::abs(k)*(bound.follow-bound.land)-.52f*slack+weight-.4f*meet-.048f*sing+.062f*intake+.051f*recoil;
    }
    float lead(int k,float slack=0) const {
        return .215f-.038f*std::abs(k)+.65f*std::min(body.bend,1.15f)+.245f*focus+
               .129f*sing*(1-meet)-.19f*meet-.119f*intake-.154f*recoil+.10f*slack;
    }
    float trunkY(float y) const {
        float high=ease((y-.37f)/2.86f);
        return y+high*(weight+.051f*intake-.037f*sing-.70f*body.bend)-drop;
    }
    float trunkZ(float y) const {
        return ease((y-.42f)/2.96f)*(.47f*std::min(body.bend,1.35f)-.13f*body.draw-.104f*recoil-.49f*meet);
    }
};
} // namespace dc
