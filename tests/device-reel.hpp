#pragma once
#include "render.hpp"
#include "device-pose.hpp"
#include "../tools/weapon-range/lanes.hpp"

// The picture recorder and mixer run the same deterministic input stream.
// Every impulse, reload cue, case and impact comes from the live raid code.
namespace dc::deviceReel {
constexpr int width=1280,height=720,fps=60,pictures=360;
struct Take {
    int district;
    Vec from, to;
    float pitch, sweep;
    int reload, shoulder;
    vector<int> shots;
    Kit::Sockets parts;
    int start=0;
    uint8_t mode=0;
};
enum Study { Handling, Anchored, Walking, Firing };
inline Take direction(Item weapon,Study study=Handling) {
    if(study==Firing) {
        // Switchyard reference shots on gates, masonry, wet ground and
        // armour. Use the same trigger timings as the handling study.
        Take take=direction(weapon);
        take.district=0;
        take.mode=0;
        const auto &lane=range::stations[range::lanes[frameIndex(weapon)]];
        take.from=lane.from;
        take.to=lane.to;
        take.pitch=lane.pitch;
        return take;
    }
    if(study!=Handling) {
        // Both passes share one simulated walk past the television shop.
        // Only arm carriage changes. Camera motion and input stay identical.
        const auto kit=direction(weapon);
        return {0,{-13.5f,301.91f},{12,301.91f},.042f,0,-1,232,{266},kit.parts,0,kit.mode};
    }
    switch(weapon) {
        case Lumen: return {0,{6.18f,301.57f},{18.62f,289.86f},.023f,.157f,99,222,
            {29,51,73,265,293},{Prism,None,None,None,Laser,None,None,None,None,WellMag}};
        case Vesper: return {1,{133.26f,-87.6f},{142.979f,-102.133f},-.013f,-.197f,104,217,
            {26,37,48,59,70,81,255,266,277,288},{None,None,None,Gyro,Torch,Spur},0,1};
        case Kite: return {0,{-62.09f,361.38f},{-56.64f,357.27f},-.063f,.19f,94,215,
            {26,53,232,264,296},{Pinpoint,None,None,None,Laser,None,None,None,None,QuickMag}};
        case Keel: return {0,{19.6252f,-35.7184f},{24.54f,-46.224f},.012f,-.131f,97,232,
            {37,278},{Horizon,None,None,None,None,Walnut,None,Cradle,Lance},0,2};
        case Shrike: return {0,{21.95f,293.6f},{22,283.1f},-.052f,-.185f,105,213,
            {27,35,43,51,59,67,75,83,242,250,258,266,274,282,290},
            {None,None,None,Cascade,Laser,None,Rake,None,None,SpineMag}};
        case Morrow: return {1,{-25.92f,-237.62f},{-13.2f,-227.9f},-.018f,.149f,101,216,
            {32,73,253,299},{None,None,None,None,Laser,Walnut,None,None,None,HeelMag}};
        case Breaker: return {0,{8.5915f,-175.4266f},{20.224f,-164.43f},-.054f,-.14f,121,267,
            {25,81,300},{None,None,None,None,Torch,None,None,Strut},2};
        case Toll: return {1,{145.928f,256.586f},{156.502f,268.468f},-.059f,.178f,91,203,
            {32,62,246,280},{None,None,None,None,None,Walnut}};
        default: throw std::runtime_error("No weapon study");
    }
}
template<class Frame> void play(Item frame,Frame output,Study study=Handling,const Kit::Sockets *fit=nullptr) {
    const auto take=direction(frame,study);
    const bool hollow=study==Firing && frame==Toll;
    const bool partner=(study==Handling || study==Firing) && isShotgun(frame) && !hollow;
    const int index=frameIndex(frame);
    auto game=std::make_unique<Game>(1986+index);
    auto &g=*game;
    if(!g.selectDistrict(take.district))throw std::runtime_error("District unavailable");
    auto &gear=g.user[0].gear;
    gear={};
    gear.active=isSidearm(frame)?Holster:Sling;
    auto &arm=gear.arms[gear.active];
    arm={frame,fit?*fit:take.parts};
    arm.mode=take.mode;
    arm.charge=take.start?take.start:arm.capacity();
    gear.set(0,arm.ammo(),false,0,std::min(arm.capacity(),maxStack(arm.ammo())));
    if(!arm.valid() || !g.command(0,{Action::Deploy}))throw std::runtime_error("Invalid loadout");
    if(partner && !g.command(1,{Action::Deploy}))throw std::runtime_error("No second spawn");
    for(int i=clients;i<actors;i++)g.a[i].hp=0;
    g.nextRival=g.relief.musterAt=g.relief.checkAt=limit;
    g.switchboard={};
    g.invocation={};
    g.time=555+index*85;
    if(study==Firing && frame==Kite)g.time=2074;
    g.night=study==Firing && (frame==Keel || frame==Shrike);
    auto &a=g.a[0];
    auto &p=g.p[0];
    auto &input=g.input[0];
    // Deployment tops up from the reserve. This shot starts after a
    // three-shell patrol burst, leaving two in the tube and five on the rig.
    if(take.start) {
        p.gear.arms[p.gear.active].charge=take.start;
        p.gear.set(0,p.kit().ammo(),false,0,p.kit().capacity());
    }
    a.pos=take.from;
    if(blocked(a.pos,g.bits))throw std::runtime_error("Blocked camera");
    const float heading=std::atan2(take.to.x-a.pos.x,a.pos.z-take.to.z);
    if(partner || hollow) {
        range::target(g,hollow?range::Venin:range::Plate,heading,g.time+56);
        if(partner && blocked(g.a[1].pos,g.bits))throw std::runtime_error("Blocked second player");
    }
    View v;
    if(study==Anchored)v.gait.scale=0;
    v.menu=false;
    v.quality=2;
    v.optic=p.kit().zoom()>0;
    v.zoom=v.optic ? std::max(p.kit().minZoom(),1.75f) : 1.32f;
    v.time=7.05f+index*1.07f;
    const int strikeAt=std::max(306,268+int(p.kit().cooldown()*fps));
    for(int i=0;i<pictures;++i) {
        g.effects.clear();
        g.events.clear();
        const float approach=1-DevicePose::ease(0,27,i);
        const float turn=DevicePose::ease(take.reload-8,take.shoulder-12,i);
        const float lower=DevicePose::ease(312,359,i);
        input.fire=std::find(take.shots.begin(),take.shots.end(),i)!=take.shots.end();
        input.ads=i>=take.shoulder && i<320;
        input.z=study!=Firing && i<9 && !isShotgun(frame) ? 1 : 0;
        input.yaw=v.yaw=heading+take.sweep*(approach-.61f*turn+.42f*lower);
        input.pitch=v.pitch=take.pitch+.053f*approach+.009f*std::sin(i*.031f)+.047f*lower;
        if(study==Walking || study==Anchored) {
            input.z=i>=7 && i<342;
            input.x=i>=208 && i<239 ? -1:0;
            input.sprint=i>=85 && i<207;
            input.ads=i>=take.shoulder && i<283;
            const float turn=DevicePose::ease(184,240,i)-.31f*DevicePose::ease(295,344,i);
            input.yaw=v.yaw=heading-.451f*turn-.038f*std::sin(i*.036f);
            input.pitch=v.pitch=take.pitch+.066f*DevicePose::arc(i,86,127,165,218)-.052f*turn;
            if(i==153 && !g.command(0,{Action::Jump}))throw std::runtime_error("Jump rejected");
            if(i==strikeAt && !g.command(0,{Action::Melee}))throw std::runtime_error("Swing rejected");
        }
        if(i==take.reload && !g.command(0,{Action::Reload}))throw std::runtime_error("Load rejected");
        g.step();
        v.time+=tick;
        v.gait.update(a,p,input,v.yaw,tick,g.held(0));
        v.ads+=(float(input.ads)-v.ads)*(1-std::exp(-tick*19));
        v.flare=std::max(0.f,v.flare-tick*8);
        for(const auto &e:g.events)if(e.who==0 && e.kind==Sound::Pulse)v.flare=1;
        if(input.fire && p.shotAge>0)throw std::runtime_error("Frame fired before cycling");
        output(g,v,i);
    }
}
} // namespace dc::deviceReel
