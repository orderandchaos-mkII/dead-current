// Optional, offline audition client. Reuse the browser platform, including
// its SDL input, real-time stereo mixer, renderer and asset loader.
#include "../wasm/bridge.cpp"
#include "lanes.hpp"

WEB(dcRange) int dcRange(int frame,int lane,int load,int fitting,int coil) {
    using namespace dc;
    if(!game || frame<0 || frame>=frameCount || lane<0 || lane>=range::Count || load<0 || load>3)
        return 0;
    auto &app=*game;
    const Item gun=frames[frame];
    auto &g=app.game;
    g=std::move(*std::make_unique<Game>(1986+frame));
    constexpr Item fittings[]={None,Hush,Veil,Surge,Choke};
    if(fitting<0 || fitting>=int(std::size(fittings)) || !g.selectDistrict(mapSize::highcross))return 0;
    auto &gear=g.user[0].gear;
    gear={};
    gear.active=isSidearm(gun)?Holster:Sling;
    auto &kit=gear.arms[gear.active];
    kit={gun};
    kit.parts[2]=fittings[fitting];
    if(gun==Keel)kit.parts[0]=Horizon;
    if(coil!=0) {
        if(!isCoil(coil) || !hasCoil(gun))return 0;
        kit.parts[coilSlot]=Item(coil);
    }
    kit.choose(ammoTypes(gun)[load]);
    kit.charge=kit.capacity();
    for(int i=0;i<pocketCount;++i)gear.set(i,kit.ammo(),false,0,maxStack(kit.ammo()));
    const auto &station=range::stations[lane];
    if(!kit.valid() || !g.command(0,{Action::Deploy}) || blocked(station.from,g.bits))return 0;
    if(lane==range::Plate && !g.command(1,{Action::Deploy}))return 0;
    for(int i=clients;i<actors;++i)g.a[i].hp=0;
    g.nextRival=g.relief.musterAt=g.relief.checkAt=limit;
    g.switchboard={};
    g.invocation={};
    g.time=lane==range::Puddle?2100:555+frame*85;
    auto &a=g.a[0];
    a.pos=station.from;
    a.yaw=std::atan2(station.to.x-a.pos.x,a.pos.z-station.to.z);
    a.pitch=station.pitch;
    range::target(g,range::Lane(lane),a.yaw,limit);
    range::observer(g,range::Lane(lane),a.yaw);
    app.scene.fxRound=-1;
    app.v={};
    app.v.menu=false;
    app.v.yaw=a.yaw;
    app.v.pitch=station.pitch;
    app.v.time=7.05f+frame*1.07f;
    app.lastArm=-1;
    app.alive=app.focused=true;
    app.debt=app.message=0;
    app.audio.mixer.voices={};
    std::fill(std::begin(keys),std::end(keys),false);
    app.show(Raid);
    return 1;
}

// The study substitutes its compact controls for the raid HUD. The sights,
// action, hit confirmation and ammo all come from this same player.
WEB(dcRangeStep) const float *dcRangeStep(float dt,bool night,bool reduced,bool high,bool side) {
    using namespace dc;
    auto &app=*game;
    app.game.night=night;
    app.v.lightning=!reduced;
    app.v.quality=high?View::High:View::Low;
    const int viewer=side?clients-1:app.id;
    app.update(clamp(dt,0.f,.12f),viewer);
    const auto &p=app.pack();
    View camera=app.v;
    if(side) {
        const auto &eye=app.game.a[viewer];
        camera.yaw=eye.yaw;
        camera.pitch=eye.pitch;
        camera.ads=0;
        camera.gait={};
        camera.cleanPlate=true;
        auto &cue=app.scene.handling[app.id];
        if(cue.frame==None) {
            cue.frame=p.kit().frame;
            cue.timbre=p.kit().reportTone();
            cue.muzzle=p.kit().parts[2];
        }
    }
    app.scene.render(app.game,viewer,camera,width,height);
    static array<float,8> state;
    state={float(p.energy()),float(p.kit().fullShots()),float(usesPack(p.kit().frame)?p.kit().capacity():0),p.reload,
           app.v.ads,app.v.hit,app.game.a[1].hp,app.game.a[clients].hp};
    return state.data();
}
