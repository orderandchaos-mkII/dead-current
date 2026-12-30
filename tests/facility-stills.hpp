#pragma once
#include "facilities.hpp"
#include "locks.hpp"

namespace dc {
// Material, order and key states for UI review. Render through the game
// with a disposable local profile. Never touch the operator's save.
inline void facilityStills(App &app,const string &folder) {
    auto &g=app.game;
    auto &u=app.user();
    auto shot=[&](string name,int width=1280) {
        app.mx=app.my=0;
        app.message=0;
        screenStill(app,folder+name,width);
    };
    app.v.time=2;
    app.show(Base);shot("safehouse");shot("narrow-home",1080);
    app.show(Facilities);shot("facilities");
    app.chooseStation(facility::Generator);shot("generator",1080);
    app.choosePlan(facility::upgrades+1);shot("fuel");
    if(!g.command(0,{Action::StartBatch,facility::upgrades}))throw std::runtime_error("No starter cloth");
    app.plant.tab=App::PlantView::Jobs;
    shot("orders");
    u.facilities.batches[facility::hand].due=facility::now();
    shot("collection",1080);
    u=Profile{};
    u.done=jobMask;
    u.syncStash();u.facilities.tiers.fill(3);
    u.facilities.power=32;
    u.facilities.recovered.fill(5);
    for(int k=MatLoom;k<=MatVice;++k)u.stash.add(k);
    if(!g.command(0,{Action::StoreParts}))throw std::runtime_error("No dry room");
    app.plant.tab=App::PlantView::Storage;
    shot("parts",1080);
    int recipe=facility::upgrades;
    for(int i=facility::upgrades;i<facility::orders;++i)
        if(facility::plans[i].station==facility::Weapons && !facility::plans[i].restore)
            recipe=i;
    app.choosePlan(recipe);
    shot("gunsmith");shot("narrow-gunsmith",1080);
    for(int i=facility::upgrades;i<facility::orders;++i)if(facility::plans[i].out==NightGlass) {
        app.choosePlan(i);
        shot("night-glass",1080);
    }
    for(int district:mapSize::rotation){
        app.alive=false;app.show(Base);
        g=Game(1986);
        if(!g.selectDistrict(district))throw std::runtime_error("Missing district");
        u.done=(1<<Mara4)-1;
        u.syncStash();
        if(!g.command(0,{Action::Accept,Vale4,jobs[Vale4].vendor}))throw std::runtime_error("Missing contract");
        const auto tag=folder+mapSize::slug(district);
        app.visit(Vale4);
        shot("key-job",1080);
        app.show(Briefing);app.message=0;
        shot(string(mapSize::slug(district))+"-lead");
        app.deploy();app.update(.021f);
        if(app.page!=Raid)throw std::runtime_error("Cannot deploy");
        for(int i=1;i<actors;++i)g.a[i]={};
        g.time=593;g.night=false;
        app.show(RaidMap);app.message=0;
        screenStill(app,tag+"-contract");
        app.show(Raid);
        app.v.time=g.time*tick;
        for(const auto &r:locks::plans)if(r.district==district){
            const int index=WorldState::gates+2*locks::circuit(r);
            auto &a=app.me();
            app.pack().gear.set(readyCount,None);
            for(int j=0;j<2;++j){
                const auto &door=world(g.bits).barriers()[index+j];
                a.pos=door+door.normal*2.15f;a.deck=a.jump=0;
                app.v.yaw=a.yaw=std::atan2(-door.normal.x,door.normal.z);
                app.v.pitch=a.pitch=-.089f;
                app.scene.updateEffects(g,tick,0);
                shot(string(r.address)+(j?"-b":"-a"));
            }
            app.pack().gear.set(readyCount,r.key);
            shot(string(r.address)+"-key");
            const auto use=app.nearby();
            if(use.op!=Action::UnlockRoom || !g.command(0,use))throw std::runtime_error(string(r.address)+" cannot unlock");
            for(int step=0;step<WorldState::travel;++step)g.slideDoors();
            shot(string(r.address)+"-open");
        }
    }
}
}
