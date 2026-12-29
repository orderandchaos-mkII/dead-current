#pragma once
#include "stills.hpp"
#include "field-guide.hpp"

namespace dc {
// Isolated native UI fixtures. No saved game and no unlocked test commands
// in the client. Exercise both a dry kill and live item counts.
inline void huntStills(App &app,const string &folder) {
    using K=HorrorKind;
    app.v.time=2;
    auto shot=[&](string name,int width=1280) {
        screenStill(app,folder+name,width);
    };
    auto &u=app.user();
    u.horrorKills={7,3,4,1,0,1,0,0,2,1,4,0,1,0};
    for(Item k:{SplitJaw,RaspHock,PorterTendon,MothAntenna,MothAntenna,MothWing,NegativePetal})
        if(!u.stash.add(k))throw std::runtime_error("Specimen case full");
    app.show(FieldGuide);
    for(int i=0;i<bestiary::count;++i) {
        app.report=i;
        const auto &entry=bestiary::reports[i];
        if(!i)shot("horror-guide");
        if(entry.kind==K::Moth)shot("moth-parts");
        shot("hunt-narrow-"+std::to_string(i),960);
    }
#ifdef DC_FULL_DISTRICTS
    app.show(Pack);
    shot("stash-limit");
    u.done=(1<<9)-1;
    u.done|=1<<HomeVisit;
    u.syncStash();
    if(!u.stash.add(Credits,995) || !u.valid())throw std::runtime_error("Stash fixture");
    app.show(StashSpace);
    shot("stash-extensions");
    shot("stash-narrow",960);
#endif
    app.ui.w=1280;
    auto &g=app.game;
    if(!g.command(0,{Action::Deploy}))throw std::runtime_error("Hunt deployment");
    for(int i=0;i<5;++i) {
        auto &a=g.a[clients+i];
        a.hp=12;a.faction=2;a.look=uint8_t((i%4)<<4);
        g.damage(clients+i,300,0);
    }
    auto &moth=g.a[firstVisitor];
    moth.hp=15;moth.faction=2;moth.look=uint8_t(8|(int(Visitor::Moth)<<4));
    g.damage(firstVisitor,5000,0);
    g.time+=60*522;
    g.settle(0,true);
    if(g.reports[0].huntTotal()!=6)throw std::runtime_error("Incomplete hunt report");
    app.show(Debrief);
    shot("hunt-outcome");
    app.showHunts=true;
    shot("hunt-report");
    shot("hunt-report-narrow",960);
}
} // namespace dc
