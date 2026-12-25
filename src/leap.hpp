#pragma once
#include "game.hpp"

namespace dc::leap {
// A crossing has no hit window. The rig, server and remote spectators
// derive the same load, flight and landing phases from one frame byte.
struct Profile {
    float limit,clearance,arc;
    int load,rise,across,drop,recover,runTicks;
    bool running=false;
    constexpr int strideLoad() const {return 3+load/3;}
    constexpr int strideCatch() const {return std::max(8,1+recover/3);}
    // Hard thrust, followed by a much shorter catch than the full recovery.
    constexpr int push() const {return (load+1)/3;}
    constexpr int catchTicks() const {return (recover+3)/4;}
    constexpr int touchdown() const {return load+rise+across+drop;}
    constexpr int duration() const {return touchdown()+recover;}
};
inline constexpr Profile hollows[]={
    {1.56f,.15f,.34f, 14,11,18,11,14, 50}, // Rasp springs off the rear pair
    {1.38f,.17f,.28f, 19,13,21,13,19, 55}, // Venin rolls the full side under
    {1.60f,.18f,.40f, 16,16,25,16,16, 58}, // Halo levitates in a level arc
    {1.12f,.19f,.21f, 30,12,18,12,30, 55}  // Canker heaves, then absorbs the fall
};
inline constexpr Profile visitors[]={
    {1.25f,.15f,.22f,18,12,17,11,19, 39}, // Operator
    {1.47f,.17f,.31f,16,12,19,13,17, 43}, // Listener
    {1.61f,.21f,.43f,12,13,20,12,14, 45}, // Hart
    {1.10f,.20f,.19f,31,12,17,11,32, 53}, // Porter
    {1.16f,.18f,.24f,25,13,20,13,26, 54}, // Bell
    {1.62f,.26f,.33f,10,19,32,20,10, 70}, // Moth
    {1.34f,.18f,.27f,17,11,16,11,16, 41}, // Collector
    {1.53f,.23f,.34f,20,13,22,14,19, 55}, // Negative
    {1.21f,.24f,.31f,28,13,19,12,30, 57}  // Kiln Ox
};
static_assert(std::size(hollows)==Canker+1 && std::size(visitors)==visitorCount);
inline constexpr Profile choir{1.31f,.20f,.27f,24,14,21,14,25, 64};
inline constexpr Profile tide{1.24f,.23f,.31f,33,13,20,13,32, 81};
static_assert(tide.duration()==Haunting::crossingTicks);
static_assert(tide.strideLoad()+tide.runTicks+tide.strideCatch()==Haunting::runningTicks);
inline Profile profile(Profile p,bool rail,bool running=false) {
    if(running) {
        p.running=true;
        p.load=p.strideLoad();
        p.recover=p.strideCatch();
        p.rise=p.drop=p.runTicks/4;
        p.across=p.runTicks-p.rise-p.drop;
        p.arc*=.62f;
        p.clearance-=.028f;
    }
    // Push up off the ground and tuck past the posts. A solid wall
    // gets the longer, flatter extension of the creature's normal bound.
    if(rail) {
        p.load+=2;
        p.rise+=1;
        p.across-=3;
        p.clearance+=.04f;
        p.arc+=.115f;
    }
    return p;
}
inline Profile profile(const Actor &a,bool rail) {
    return profile(a.named()?visitors[int(a.visitor())]:hollows[hollow(a)],rail,a.runningLeap());
}
inline Profile profile(const Actor &a) {return profile(a,a.overRail);}
// The ground decides when to jump. Nothing about an obstacle, a target
// or a route enters the flight equation. A stationary jump has no range.
// Moving jumps keep their take-off velocity through the first exit stride.
inline Vec sample(const Bot::Bound &v,const Profile &p,int frame,float &feet) {
    const float u=clamp(float(frame-p.load)/(p.touchdown()-p.load),0.f,1.f);
    feet=v.start+(v.end-v.start)*u+4*v.rise*u*(1-u);
    return v.origin+v.dir*(v.speed*tick*frame);
}
struct Pose {
    float gather=0,drive=0,fold=0,stretch=0,land=0,flight=0,rail=0;
    float follow=0,rebound=0;
    float stride=0; // blend the last running step out and the first one in
};
inline Pose pose(Profile p,float t,bool rail) {
    if(t<=0 || t>=p.duration())return {};
    auto ease=[](float f){f=clamp(f,0.f,1.f);return f*f*(3-2*f);};
    const float up=(t-p.load)/p.rise;
    const float flight=clamp((t-p.load)/(p.touchdown()-p.load),0.f,1.f);
    const float down=(t-p.load-p.rise-p.across)/p.drop;
    const float rest=t-p.touchdown();
    const float release=p.load-p.push();
    const float catchTime=float(p.catchTicks());
    // Present the low silhouette before takeoff. The supporting limb
    // extends while still on the ground. Absorb the hit AFTER toe contact.
    // The crouch finishes slowly. The legs are still extending at release,
    // and are moving fastest at first contact with the floor.
    const float extend=clamp((t-release)/p.push(),0.f,1.f);
    const float press=ease(t/release)*(1-extend*extend);
    // The sternum rises ahead of the pelvis and pitches down through
    // the apex. Keep rotating while the folded limbs clear the obstacle.
    const float drive=ease((t-release)/p.push())*(1-ease(flight/.616f));
    const float tuck=ease(up*(rail?1.51f:1.13f))*(1-ease(down*1.22f));
    auto hit=[&](float lag){
        const float s=rest-lag;
        const float contact=clamp(s/catchTime,0.f,1.f);
        return contact*(2-contact)*(1-ease((s-catchTime)/(p.recover-catchTime-1-lag)));
    };
    const float recoil=ease((rest/p.recover-.36f)*3.4f)*(1-ease((rest/p.recover-.66f)*3));
    const float stride=p.running?1-ease(t/release)+ease(rest/p.recover):0;
    return {press*(p.running?.63f:1.f),drive,tuck,
            ease(rail?(flight-.443f)*2.75f:(flight-.361f)*2.39f)*(1-ease((down-.46f)*1.85f)),
            hit(0)*(p.running?.74f:1.f),flight,rail?tuck:0,
            hit(catchTime*.51f)*(p.running?.73f:1.f),recoil,stride};
}
inline Pose pose(const Actor &a) {
    return a.leap?pose(profile(a),a.leap,a.overRail):Pose{};
}
inline Pose pose(Profile p,CrossingPose c) {
    return pose(profile(p,c.rail(),c.running),float(c.frame()),c.rail());
}
} // namespace dc::leap
