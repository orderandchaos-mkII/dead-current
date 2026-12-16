#include "net.hpp"
#include "dialogue.hpp"
#include <iostream>
#include <stdexcept>
using namespace dc;
using H=Haunting;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string(__func__)+" "+std::to_string(__LINE__)+" " #test); } while(false)
namespace {
void setup(Game &g,Vec at={42,55}) {
    CHECK(g.command(0,{Action::Deploy}));
    for (int i=clients;i<actors;++i) {g.a[i]={};g.bots[i]={};}
    g.events.clear();
    g.a[0].pos=at;
    g.haunt.breach=at;
    g.haunt.breachAt=g.time;
    CHECK(!blocked(at,g.bits));
}
void until(Game &g,int age) {
    while (g.time-g.haunt.breachAt<age) {
        CHECK(g.live());
        g.step();
    }
}
void seize() {
    Game g(808);
    setup(g);
    auto &p=g.a[0];
    until(g,179);CHECK(p.hp==100);
    g.step();CHECK(p.hp==76);
    until(g,H::firstLash);
    CHECK(g.haunt.lashAt==H::firstLash && !g.haunt.leap);
    until(g,H::firstLash+H::warning-1);CHECK(p.hp==76);
    g.step();CHECK(p.hp==55);
    until(g,H::bite-1);
    CHECK(!g.haunt.holds(0) && g.haunt.leap && p.hp==54); // one light bleed tick
    g.step();
    CHECK(g.haunt.holds(0) && p.hp==27);
    int screams=0;
    for (auto &e:g.events)
        if (e.swallowed) {CHECK(e.who==0 && dialogue::valid(e)); ++screams;}
    CHECK(screams==1);
    CHECK(!g.command(0,{Action::Jump}) && !g.command(0,{Action::Speak,0}));
    g.input[0].x=1;g.input[0].fire=1;
    auto start=p.pos;
    until(g,H::bite+H::spit);
    CHECK(dist(start,p.pos)<.05f && p.jump>.51f && g.haunt.holds(0));
    for (auto &e:g.events) CHECK(e.kind!=Sound::Pulse);
    Snapshot snapshot;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snapshot));
    CHECK(snapshot.haunt.holds(0));
    Prediction prediction;
    prediction.reconcile(snapshot,0);
    CHECK(!prediction.valid);
    g.input[0]={};
    while (g.time-g.haunt.breachAt<H::landing) {
        const Vec before=p.pos;
        g.step();
        CHECK(dist(p.pos,before)<.16f && p.jump<1.26f && !blocked(p.pos,g.bits));
    }
    CHECK(!g.haunt.holds(0) && !p.jump && g.p[0].stam>=35);
    CHECK(dist(start,p.pos)>3 && dist(start,p.pos)<3.7f);
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snapshot));
    prediction.reconcile(snapshot,0);
    CHECK(prediction.valid);
    const auto hp=p.hp;
    g.input[0].z=1;
    const auto landed=p.pos;
    until(g,H::end+1);
    CHECK(dist(p.pos,landed)>2 && hp-p.hp<=3 && !g.haunt.lashAt);
}
void sidestep() {
    Game g;
    setup(g,{0,76});
    g.a[0].pos.z-=7;
    until(g,H::firstLash);
    auto locked=g.haunt.mark();
    CHECK(g.haunt.lashAt);
    g.a[0].pos.x+=2.5f;
    until(g,H::firstLash+H::warning);
    CHECK(g.a[0].hp==100 && dist(g.haunt.mark(),locked)<.02f);
    until(g,H::secondLash);
    CHECK(g.haunt.leap);
    g.a[0].pos.x-=2.5f;
    until(g,H::bite);
    CHECK(g.a[0].hp==100 && !g.haunt.holds(0));
    CHECK(dist(g.haunt.shell(H::bite),g.haunt.breach)>5.f);
    Game hidden;
    setup(hidden,{0,76});
    hidden.a[0].pos.z-=7;
    hidden.beacons[0]={{0,72},600,FogCapsule};
    until(hidden,H::bite);
    CHECK(!hidden.haunt.lashAt && hidden.a[0].hp==100);
}
void thrownOnShore() {
    Game g;
    setup(g,{0,76});
    g.a[0].pos.z-=6;
    until(g,H::bite+H::draw);
    CHECK(g.haunt.holds(0) && g.a[0].hp==52);
    auto before=g.a[0].pos;
    until(g,H::landing);
    CHECK(before.z-g.a[0].pos.z>3 && !g.haunt.holds(0));
    auto &h=g.haunt;
    Snapshot s;
    h.captive=0;CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));
    h.captive=actors;CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));
    h.captive=-1;h.lashX=18000;CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));
}
void interrupt() {
    for (bool abandon:{false,true}) {
        Game g;
        setup(g);
        until(g,H::bite+15);
        CHECK(g.haunt.holds(0));
        if (abandon) CHECK(g.command(0,{Action::Abandon}));
        else g.damage(0,102,1);
        CHECK(!g.haunt.holds(0) && g.a[0].hp==0);
    }
}
}
int main() try {
    seize();sidestep();thrownOnShore();interrupt();
    std::cout<<"Undertide breach, swipe, leap, hold, scream, prediction, dodge, impact and release passed\n";
} catch(const std::exception &e) { std::cerr<<e.what()<<"\n";return 1; }
