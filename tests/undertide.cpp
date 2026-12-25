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
    until(g,179);CHECK(p.hp==maxHealth);
    g.step();CHECK(p.hp==maxHealth-24);
    until(g,H::commit);
    CHECK(g.haunt.leapAt && dist(g.haunt.jaws(),p.pos)<.01f);
    until(g,H::commit+H::bite-1);
    CHECK(!g.haunt.holds(0) && p.hp==maxHealth-25);
    g.step();
    CHECK(g.haunt.holds(0) && p.hp==maxHealth-25-H::biteDamage);
    int screams=0;
    for (auto &e:g.events)
        if (e.swallowed) {CHECK(e.who==0 && dialogue::valid(e)); ++screams;}
    CHECK(screams==1);
    CHECK(!g.command(0,{Action::Jump}) && !g.command(0,{Action::Speak,0}));
    g.input[0].x=1;g.input[0].fire=1;
    auto start=p.pos;
    until(g,H::commit+H::bite+H::spit);
    CHECK(dist(start,p.pos)<.05f && p.jump>.51f && g.haunt.holds(0));
    for (auto &e:g.events) CHECK(e.kind!=Sound::Pulse);
    Snapshot snapshot;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snapshot));
    CHECK(snapshot.haunt.holds(0));
    Prediction prediction;
    prediction.reconcile(snapshot,0);
    CHECK(!prediction.valid);
    g.input[0]={};
    while (g.time-g.haunt.breachAt<H::commit+H::landing) {
        const Vec before=p.pos;
        g.step();
        CHECK(dist(p.pos,before)<.16f && p.jump<1.26f && !blocked(p.pos,g.bits));
    }
    CHECK(!g.haunt.holds(0) && !p.jump && g.p[0].stam>=35);
    CHECK(dist(start,p.pos)>3 && dist(start,p.pos)<3.7f);
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snapshot));
    prediction.reconcile(snapshot,0);
    CHECK(!prediction.valid && p.fall.active() && p.fall.age()==Tumble::flight);
    CHECK(!g.command(0,{Action::Jump}));
    auto where=p.pos;
    g.input[0].fire=1;
    for(int i=1;i<Tumble::recovery;++i) {
        g.step();
        CHECK(g.held(0) && dist(where,p.pos)<.001f);
        for(auto &e:g.events)CHECK(e.kind!=Sound::Pulse);
    }
    g.step();
    CHECK(!g.held(0) && !p.fall.active() && !g.input[0].fire);
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snapshot));
    prediction.reconcile(snapshot,0);
    CHECK(prediction.valid);
    const auto hp=p.hp;
    g.input[0].z=1;
    const auto landed=p.pos;
    until(g,H::commit+H::landing+H::reprieve-1);
    CHECK(dist(p.pos,landed)>2 && hp-p.hp<=3 && !g.haunt.leapAt);
}
void sidestep() {
    Game g;
    setup(g,{0,76});
    g.a[0].pos.z-=7;
    until(g,H::commit);
    auto locked=g.haunt.jaws();
    CHECK(g.haunt.leapAt && dist(locked,g.a[0].pos)<.01f);
    CHECK(g.a[0].hp==maxHealth);
    g.a[0].pos.x+=.73f;
    until(g,H::commit+H::touch);
    CHECK(dist(locked,g.haunt.jaws())<.001f && !g.held(0));
    const auto landing=g.haunt.shell(H::commit+H::touch);
    CHECK(dist(landing,g.haunt.breach)>5.f);
    const Vec step=(landing-g.haunt.breach)*(1.f/(H::touch-H::takeoff));
    for(int n=H::takeoff;n<=H::touch;++n)
        CHECK(dist(g.haunt.shell(H::commit+n),g.haunt.breach+step*(n-H::takeoff))<.00002f);
    until(g,H::commit+H::bite);
    CHECK(g.a[0].hp==maxHealth && !g.haunt.holds(0));
    g.a[0].pos=locked;
    until(g,H::commit+H::bite+H::recover-1);
    CHECK(g.a[0].hp==maxHealth && !g.haunt.holds(0));
    CHECK(dist(landing,g.haunt.shell(H::commit+H::bite+H::recover-1))<.001f);
    for (const auto &e:g.events) CHECK(!e.swallowed && e.kind!=Sound::HollowHit);
    Game hidden;
    setup(hidden,{0,76});
    hidden.a[0].pos.z-=7;
    hidden.beacons[0]={{0,72},600,FogCapsule};
    until(hidden,H::commit+H::bite);
    CHECK(!hidden.haunt.leapAt && hidden.a[0].hp==maxHealth);
}
void thrownOnShore() {
    Game g;
    setup(g,{0,76});
    g.a[0].pos.z-=6;
    until(g,H::commit+H::bite+H::draw);
    CHECK(g.haunt.holds(0) && g.a[0].hp==maxHealth-H::biteDamage);
    auto before=g.a[0].pos;
    until(g,H::commit+H::landing);
    CHECK(before.z-g.a[0].pos.z>3 && !g.haunt.holds(0));
    auto &h=g.haunt;
    Snapshot s;
    h.captive=0;CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));
    h.captive=actors;CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));
    h.captive=-1;h.aimX=18000;CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));
}
void longJump() {
    for(int seed:{1,2}) {
        Game g(seed);
        setup(g,{0,76});
        auto &h=g.haunt;
        auto &p=g.a[0];
        p.pos.z-=12.54f;
        until(g,H::commit);
        const int total=g.tideHunt.jumps+1;
        CHECK(total==(seed==1?3:2) && h.leapAt);
        CHECK(dist(h.shell(h.leapAt+H::touch),h.breach)>10.7f);
        int swings=0;
        for(int i=0;i<900 && !h.retreatAt;i++) {
            int age=g.time-h.breachAt;
            if(h.leapAt && h.phase(age)==H::bite-1) {
                ++swings;
                // Take the last legal step clear. The first near miss
                // should not snap back or preclude an independent pounce.
                const Vec f=h.direction();
                p.pos=h.jaws()+Vec{f.z,-f.x}*(H::width-.016f);
                CHECK(h.contactScore(p.pos)<1);
                g.input[0].x=1;
                g.input[0].yaw=std::atan2(-f.x,f.z);
                g.step();
                CHECK(h.contactScore(p.pos)>1 && !h.holds(0));
                g.input[0]={};
                p.pos=h.jaws();
            } else g.step();
            CHECK(!h.holds(0) && p.hp==maxHealth);
            if(i%7==0 || h.retreatAt) {
                Snapshot s;
                CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
                CHECK(s.haunt.leapAt==h.leapAt && s.haunt.retreatAt==h.retreatAt);
            }
        }
        CHECK(h.retreatAt && swings==total);
        const int end=h.retreatAt+H::dive;
        CHECK(h.present(end-1) && !h.present(end));
        CHECK(!h.available(h.breachAt+end+H::cooldown-1));
        CHECK(h.available(h.breachAt+end+H::cooldown));
    }
}
void jumpBudget() {
    // All four two-leap and all eight three-leap sequences. No healing,
    // target resets or replacing the released player between catches.
    for(int count:{2,3}) for(int pattern=0;pattern<(1<<count);++pattern) {
        Game g(count==3?1:2);
        setup(g,{58.7f,40.36f});
        g.nextRival=g.relief.checkAt=limit;
        auto &h=g.haunt;
        auto &p=g.a[0];
        p.pos.z+=6.8f;
        int launches=0,hits=0,landed=-H::reprieve;
        bool caught=false;
        for(int i=0;i<1400 && !h.retreatAt;++i) {
            const int phase=h.phase(g.time-h.breachAt);
            const bool evade=launches && !(pattern&(1<<(launches-1)));
            if(phase==H::bite-1 && evade) {
                const auto f=h.direction();
                p.pos=h.jaws()+Vec{f.z,-f.x}*.92f;
            }
            g.step();
            CHECK(p.hp>0);
            if(h.leapAt && h.phase(g.time-h.breachAt)==0) {
                CHECK(g.time>=landed+H::reprieve);
                ++launches;
                CHECK(g.tideHunt.jumps==count-launches);
            }
            if(h.holds(0) && !caught) {
                CHECK(launches>0 && (pattern&(1<<(launches-1))));
                ++hits;
            }
            if(!h.holds(0) && caught) {
                landed=g.time;
                CHECK(!p.jump && g.p[0].stam>=35);
            }
            caught=h.holds(0);
        }
        if(launches!=count || hits!=int(std::bitset<3>(pattern).count()))
            std::cerr<<"Pattern "<<pattern<<" of "<<count<<", got "<<launches<<" launches and "<<hits<<" catches\n";
        CHECK(launches==count && hits==int(std::bitset<3>(pattern).count()));
        CHECK(p.hp>0 && h.retreatAt && !h.swallowAt);
        if(pattern==7) CHECK(!g.p[0].health.hp[zoneIndex(Zone::RightArm)] && g.p[0].health.arms());
    }
}
void fatalCatch() {
    // A second live player keeps the host running and sees the throat
    // finish moving even after the victim has reached their debrief.
    for(int when:{0,18,H::spit-1,H::spit+1}) {
        Game g(1);
        auto &u=g.user[0];
        u.wardrobe.look.apply(wear::Dock,wear::Coat);
        u.gear.worn[0]=Visor;
        CHECK(u.stash.add(Survey) && u.stash.add(Motor));
        using P=Place;
        CHECK(g.command(0,{Action::Move,Motor,-1,{P::Store},{P::StoredBag,0,Pockets::storeKey(Survey)}}));
        CHECK(g.command(0,{Action::Move,Survey,-1,{P::Store,Survey,0},{P::Cell,readyCount},1}));
        setup(g,{58.7f,40.36f});
        CHECK(g.command(1,{Action::Deploy}));
        CHECK(!g.carried[0].empty());
        g.nextRival=g.relief.checkAt=limit;
        g.a[0].pos.z+=6.8f;
        auto &h=g.haunt;
        auto &p=g.a[0];
        auto stash=u.stash;
        const auto initial=g.loot.size();
        const auto look=p.look;
        const auto style=p.outfit;
        const auto fit=p.fit;
        CHECK(!style.empty() && fit.shield());
        until(g,H::commit+H::bite+when-1);
        g.events.clear();g.effects.clear();
        auto &health=g.p[0].health;
        if(!when) {
            health.drain(health.total()-8);
            p.hp=health.vitality();
        }
        else {
            CHECK(h.holds(0));
            health.drain(health.total()-2);
            p.hp=health.vitality();
            g.p[0].health.bleed[3]=Bleed::Heavy;
            g.p[0].health.clock[3]=1;
        }
        g.step();
        CHECK(p.hp==0 && !h.holds(0) && g.p[0].result<0);
        if(when>=H::spit) {
            CHECK(g.loot.size()>initial && !h.swallowAt && g.reports[0].outcome==End::Killed);
            continue;
        }
        CHECK(g.loot.size()==initial && g.carried[0].empty() && g.p[0].gear.contents().slots()==0);
        for(int i=0;i<Count;++i)CHECK(u.stash[i]==stash[i]);
        CHECK(u.valid() && u.gear.contents().slots()==0);
        CHECK(g.reports[0].outcome==End::Consumed && g.reports[0].total()>0);
        if(when)CHECK(g.reports[0].bleeds()>0);
        int last=0;
        for(auto &e:g.events)if(e.swallowed==2){CHECK(dialogue::valid(e));++last;}
        CHECK(last==1 && h.mealLook==look && h.swallowing(g.time)==0);
        for(int t=0;t<H::swallow;++t) {
            CHECK(!h.holds(0) && h.swallowing(g.time)==t && g.loot.size()==initial);
            for(auto &s:g.effects)CHECK(s.kind!=Fx::Fall);
            if(t%20==0||t==H::swallow-1) {
                Snapshot s;
                CHECK(decodeSnapshot(encodeSnapshot(g,0),s) && s.report.outcome==End::Consumed);
                CHECK(decodeSnapshot(encodeSnapshot(g,1),s) && s.haunt.mealLook==look);
                CHECK(s.haunt.swallowing(s.tick)==t);
                CHECK(s.haunt.mealOutfit.codes==style.codes && s.haunt.mealFit.bits==fit.bits);
            }
            if(!t) {
                Snapshot s;
                h.captive=1;CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));h.captive=-1;
                h.mealFaction=2;CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));h.mealFaction=0;
                h.mealFit.bits=32;CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));h.mealFit=fit;
                h.mealOutfit.codes[wear::Hat]=wear::Dock;
                CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));h.mealOutfit=style;
            }
            g.effects.clear();
            g.step();
        }
        CHECK(!h.swallowAt && !h.mealLook && !h.mealFit.bits && h.mealOutfit.empty());
        CHECK(g.loot.size()==initial);
    }
}
void shakeTrail() {
    Game g(1);
    setup(g,{0,76});
    auto &h=g.haunt;
    g.a[0].pos.z-=7;
    until(g,H::commit+H::takeoff);
    g.a[0].pos.x=1.7f;
    until(g,H::commit+H::bite+2);
    CHECK(!h.holds(0) && h.leapAt==H::commit);
    const auto location=g.a[0].pos;
    g.beacons[0]={location,g.time+500,FogCapsule};
    until(g,H::commit+H::bite+16);
    CHECK(!g.tideHunt.visible);
    const auto goal=g.tideHunt.last;
    const int lastSeen=g.tideHunt.seen;
    g.a[0].pos.x+=1.f;
    until(g,lastSeen+H::memory-1-h.breachAt);
    CHECK(!h.retreatAt && dist(goal,g.tideHunt.last)<.005f);
    g.step();
    CHECK(h.retreatAt && !h.leapAt && !g.openBreach(0));
    CHECK(!g.held(0) && g.a[0].hp==maxHealth);
}
void interrupt() {
    for (bool abandon:{false,true}) {
        Game g;
        setup(g);
        until(g,H::commit+H::bite+15);
        CHECK(g.haunt.holds(0));
        if (abandon) CHECK(g.command(0,{Action::Abandon}));
        else g.damage(0,2*zoneMax[1],1);
        CHECK(!g.haunt.holds(0) && g.a[0].hp==0);
    }
}
}
int main() try {
    seize();sidestep();thrownOnShore();interrupt();longJump();shakeTrail();jumpBudget();fatalCatch();
    std::cout<<"Undertide breach, committed jump, bite, hold, scream, prediction, dodge and release passed\n";
} catch(const std::exception &e) { std::cerr<<e.what()<<"\n";return 1; }
