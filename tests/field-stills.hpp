#pragma once
#include "stills.hpp"
#include "equipped.hpp"

namespace dc {
// Render real states with controlled positioning and time so lighting,
// condition, mission clues and the two pickup states are easy to compare.
inline void fieldStills(App &app,const string &out) {
    auto require=[](bool ok,string where) { if (!ok) throw std::runtime_error("Field capture "+where); };
    auto frame=[&](const string &name) {
        app.message=0;
        screenStill(app,out+name);
    };
    using P=Place;
    auto &g=app.game;
    auto &u=app.user();
    equipWorkshopTest(u);
    app.v.time=21.83f;ultraStill(app.v,false);app.v.ink=1;
    app.show(Pack);
    u.stash.add(Weave,2);
    u.stored.setLoss(Pockets::storeKey(Weave,1),67);
    u.stored.setLoss(Pockets::storeKey(Weave,2),100);
    u.stash.arrange();
    auto take=[&](Item k,Slot to) {
        require(app.moveItem(k,{P::Store,k},to),items[k].name);
    };
    take(Shell,{P::Equip});
    take(Weave,{P::Equip});
    take(Liner,{P::Equip});
    take(Antiserum,{P::Cell,7});
    take(Trauma,{P::Cell,readyCount});
    app.inv.selected=Weave;
    app.inv.chosen={P::Store,Weave,1};
    app.scroll=std::max(0,u.stash.anchor(Weave)/storeWidth-2);
    frame("armour-stash");
    require(app.dispatch({Action::Deploy}),"deploy");
    app.update(.001f);
    g.damage(0,51,clients,Zone::Head,Impact::Militia);
    for (int i=0;i<5;i++) g.damage(0,14,clients,Zone::Chest,Impact::Militia);
    g.damage(0,21,clients,Zone::RightArm,Impact::Militia);
    app.pack().venom=2560;
    app.show(Pack);
    app.inv.selected=Weave;
    app.inv.chosen={P::Wear,Body};
    frame("armour-kit");
    app.show(Triage);
    app.focusZone=Zone::RightArm;
    frame("armour-health");
    app.show(Raid);
    frame("armour-hud");
    for (int d:mapSize::rotation) {
        g=Game(1986);
        app.alive=false;
        require(g.selectDistrict(d),"switch district");
        // Pick an arrival on the same side as the service gate so it isn't
        // already one of this runner's normal exits.
        const int service=serviceExit(g.bits);
        const auto &area=world(g.bits);
        const Vec gate=area.exits[service];
        for (int n=0;;n++) {
            const int slot=g.raidEntry(0);
            require(slot>=0,"no safe entrance");
            if ((area.spawns[slot].z>0)==(gate.z>0)) break;
            require(n<64,"no service-side arrival");
            g.reset();
        }
        const string prefix=string(mapSize::slug(d))+"-";
        app.show(Briefing);
        require(app.page==Briefing,"district briefing");
        frame(prefix+"route");
        require(app.dispatch({Action::Deploy}),"deploy at service side");
        app.update(.001f);
        g.time=1319;
        auto look=[&](Vec from,Vec to,float pitch) {
            auto &v=app.me();
            v.pos=from;
            v.yaw=app.v.yaw=std::atan2(to.x-from.x,from.z-to.z);
            v.pitch=app.v.pitch=pitch;
            require(!blocked(from,g.bits),"blocked position");
        };
        app.show(Raid);
        for (int i=0;i<2;++i) {
            int k=g.conditions.first^i;
            auto &cab=cabinets[d][k];
            look(cab.centre+cab.facing*1.89f,cab.centre,-.21f);
            auto cmd=app.nearby();
            require(cmd.op==Action::Switchboard && cmd.k==k,"prompt");
            if (!i) frame(prefix+"cabinet");
            require(app.dispatch(cmd),"breaker");
            if (i) frame(prefix+"circuit");
        }
        require(!(app.pack().exits&(1<<service)),"service gate already assigned");
        // Wait just inside the outer light. Capture both states of the
        // service portal using the live timer and the same camera position.
        look(gate+Vec{0,gate.z>0?-3.47f:3.47f},gate,-.047f);
        g.input[0]={app.me().yaw,app.me().pitch};
        g.nextRival=limit;
        for(int i=clients;i<actors;++i)g.a[i].hp=0;
        require(app.nearby().op==Action::Call,"pickup");
        frame(prefix+"call");
        require(app.dispatch(app.nearby()),"service exit");
        for(int i=0;i<Portal::duration;++i) {
            g.step();
            app.v.time+=tick;
            if(i==161){
                require(app.pack().portal.ticks==162 && app.me().hp==maxHealth,"unsafe approach");
                frame(prefix+"charging");
            }
        }
        require(app.pack().portal.open() && !app.pack().result,"jump required");
        frame(prefix+"leaving");
    }
}
} // namespace dc
