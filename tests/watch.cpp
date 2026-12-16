#include "game.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(x) do {if(!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #x);} while(false)
namespace {
constexpr int lead=clients;
void human(Game &g,int index,int post,Vec at) {
    auto &v=g.a[index];
    v={};v.hp=65;v.pos=at;v.faction=1;
    auto &b=g.bots[index];
    b={};b.goal=b.station=b.home=at;b.post=post;b.issued.frame=Lumen;
}
Game staging() {
    Game g;
    CHECK(g.command(0,{Action::Deploy}));
    g.a[0].pos={0,60};g.time=70;
    for (int i=clients;i<actors;i++) {g.a[i]={};g.bots[i]={};}
    g.events.clear();g.effects.clear();
    human(g,lead,0,{0,76});
    return g;
}
void range() {
    int plain=0;
    for (bool scoped:{false,true}) {
        auto g=staging();
        auto &b=g.bots[lead];
        b.home=g.a[lead].pos={68,74};
        g.a[0].pos={68,-26};
        if (scoped) b.issued.parts[0]=Prism;
        CHECK(g.sight(lead,0));
        int scans=0;
        for (;scans<60 && b.target<0;scans++) {g.time+=6;g.perceive(lead);}
        CHECK(scans>1 && scans<60 && b.target==0);
        if (scoped) CHECK(scans<plain);
        else plain=scans;
        b.cd=0;
        CHECK(g.fireGuard(lead,0,14) && b.shots==1);
        Vec old=b.goal;
        g.beacons[0]={{68,28},g.time+530,FogCapsule};
        g.a[0].pos.x+=2;
        CHECK(!g.sight(lead,0));
        b.approach.push_back(old);
        g.perceive(lead);
        CHECK(b.target<0 && dist(b.goal,old)<.01f && b.approach.empty());
        b.cd=0;
        CHECK(!g.fireGuard(lead,0,14));
    }
}
void reinforcements() {
    auto g=staging();
    auto &caller=g.bots[lead];
    human(g,lead+1,0,{1,76});
    human(g,lead+2,1,{5,73});
    human(g,lead+3,1,{4,73});
    g.bots[lead+3].sentry=true;
    Vec observed=g.a[0].pos;
    g.callWatch(lead,observed);
    CHECK(g.bots[lead+1].responding(g.time) && g.bots[lead+1].target<0);
    CHECK(g.bots[lead+2].leader<0 && caller.relayAt>g.time);
    CHECK(g.bots[lead+3].leader<0);
    g.a[0].pos={-70,70};
    g.time=caller.relayAt;
    g.callWatch(lead,caller.report);
    for(int j:{lead+1,lead+2}) {
        auto &m=g.bots[j];
        CHECK(m.leader==lead && m.responding(g.time) && m.target<0);
        CHECK(dist(m.report,observed)<.001f && dist(m.goal,observed)<.001f);
        CHECK(g.watchDuty(j));
        CHECK(!m.responding(m.reportUntil));
    }
    CHECK(g.bots[lead+3].leader<0 && !caller.relayAt);
    auto h=staging();
    human(h,lead+1,2,{5,73});
    h.callWatch(lead,observed);
    h.time=h.bots[lead].relayAt;
    h.callWatch(lead,observed);
    CHECK(h.bots[lead+1].leader<0); // Last surviving patrol stays at its post.
}
void choices() {
    auto g=staging();
    int hold=0,cross=0,close=0;
    for (int i=0;i<85;i++) {
        g.raidSeed=i;
        human(g,lead,1,{0,76});
        auto &b=g.bots[lead];
        b.target=0;b.goal=g.a[0].pos;b.cd=1;
        CHECK(g.watchDuty(lead) && b.planAt>g.time);
        auto order=b.order;
        CHECK(g.watchDuty(lead) && b.order==order && b.choices==1);
        hold+=order==Bot::Order::Hold;
        cross+=order==Bot::Order::Cross;
        close+=order==Bot::Order::Close;
    }
    CHECK(hold && cross && close);
    const int den=lead+1;
    g.a[den].faction=2;g.bots[den].home={0,62};
    int cautious=0,brave=0;
    for (int i=0;i<85;i++) {
        g.raidSeed=i;
        human(g,lead,1,{0,76});
        auto &b=g.bots[lead];
        b.leader=lead+2;b.report=g.a[0].pos;b.reportUntil=850;
        CHECK(g.watchDuty(lead));
        cautious+=b.order==Bot::Order::Skirt;
        brave+=b.order==Bot::Order::Creep;
    }
    CHECK(brave && cautious>brave);
}
void rivals(){
    auto g=staging();
    g.enterScav(0,{0,74});
    auto &v=g.a[firstScav];auto &b=g.bots[firstScav];
    auto &gear=g.scavs[0].gear;
    v.yaw=0;v.hp=52;
    g.a[lead].pos={0,66};g.a[lead].yaw=pi;
    b.target=lead;b.goal=g.a[lead].pos;b.rattled=g.time+10;
    CHECK(gear.count(FogCapsule)==1);
    g.scavenge(firstScav);
    CHECK(!gear.count(FogCapsule) && g.beacons[0].kind==FogCapsule);
    g.beacons={};
    g.scavenge(firstScav);
    CHECK(!g.beacons[0].until);
    // A surviving extract and a freshly killed rival cannot be recycled.
    g.time=g.nextRival;
    for (auto &s:g.scavs) {s={};s.escaped=true;}
    for (int j=firstScav;j<actors;j++)g.a[j].hp=0;
    g.lateScavs();
    CHECK(!g.arrivals);
    g.time=g.nextRival;
    g.scavs[1].escaped=false;g.scavs[1].lostAt=g.time-100;
    g.lateScavs();
    CHECK(!g.arrivals);
    g.scavs[3].escaped=false;g.scavs[3].lostAt=0;
    g.time+=3000;
    g.lateScavs();
    CHECK(g.arrivals==1 && g.nextRival-g.time>=61*60);
    g.time=g.nextRival;
    g.lateScavs();
    CHECK(g.arrivals==2);
    for (int j:{firstScav+1,firstScav+3}) {
        auto &runner=g.a[j];
        CHECK(runner.hp>0 && dist(runner.pos,g.a[0].pos)>37 && !clear(runner.pos,g.a[0].pos,g.bits));
    }
    g.time+=4000;g.lateScavs();
    CHECK(g.arrivals==2);
}
}
int main() try {
    range();reinforcements();choices();rivals();
    std::cout<<"Long sight, obscured memory, backup, nest choices, smoke and late rivals passed\n";
} catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
