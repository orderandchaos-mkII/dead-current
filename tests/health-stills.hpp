#pragma once
#include "stills.hpp"
namespace dc {
inline void healthStills(App &app,const string &folder) {
    auto &g=app.game;
    auto shot=[&](string name,int w=1280) {
        app.ui.w=float(w);
        app.scene.render(g,app.id,app.v,w,720);
        app.draw();
        Sheet frame(w,720);
        frame.take(0,0,w,720);
        frame.save(folder+name);
    };
    auto enter=[&]{
        app.show(Map);
        app.deploy();
        app.update(.021f);
        app.message=0;
        if(app.page!=Raid) throw std::runtime_error("Cannot start injury tour");
        for(int i=clients;i<actors;i++) g.a[i].hp=0;
        g.time=7820;
    };
    auto check=[&](End e) {
        app.update(.021f);
        if(app.page!=Debrief || g.reports[0].outcome!=e)
            throw std::runtime_error("Missed end of raid");
    };
    app.show(Bench);
    app.mx=0;app.my=0;
    shot("bench");
    app.mx=530;app.my=329;
    shot("bench-cinder");
    app.mx=456;
    shot("bench-small",960);
    app.mx=0;app.my=0;
    app.ui.w=1280;
    enter();
    app.pack().gear.set(7,Trauma);
    g.damage(0,19,clients,Zone::LeftArm,Impact::Standard,Harm::Spark);
    g.damage(0,46,clients,Zone::RightLeg,Impact::Standard,Harm::Shard);
    app.pack().health.fracture(Zone::RightLeg);
    app.update(.04f);
    shot("wounds");
    shot("wounds-small",960);
    app.show(Triage);
    app.focusZone=Zone::RightLeg;
    shot("triage");
    shot("triage-small",960);
    app.show(Pack);
    for(int i=0;i<241;i++) { ++g.time;g.advanceWounds(0); }
    g.damage(0,93,clients,Zone::LeftLeg,Impact::Standard,Harm::Bite);
    check(End::Killed);
    shot("killed");
    shot("killed-small",960);
    app.show(Base);
    shot("post-raid");
    enter();
    g.damage(0,18,clients,Zone::LeftLeg,Impact::Standard,Harm::Fall);
    g.settle(0,true);
    check(End::Extracted);
    shot("extracted");
}
} // namespace dc
