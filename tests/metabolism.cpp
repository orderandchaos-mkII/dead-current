// Exercise real host actions, fixed-step play, snapshots and static saves.
#include "net.hpp"
#include "retch.hpp"
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>

namespace {
using namespace dc;
using A=Action;
using B=Benefit;
#define CHECK(x) do {if(!(x))throw std::runtime_error(string(__func__)+":"+std::to_string(__LINE__)+" " #x);}while(0)

std::unique_ptr<Game> enter(bool dyedMask=false) {
    auto g=std::make_unique<Game>(77);
    if(dyedMask)g->user[0].wardrobe.look.set(wear::Mask,wear::Dock,wear::Oxide);
    CHECK(g->command(0,{A::Deploy}));
    g->walking=true;
    return g;
}
void saveCheck(const Profile &u) {
    std::stringstream stream;
    CHECK(u.valid() && writeProfile(stream,u));
    Profile next;
    CHECK(readProfile(stream,next) && next.tolerance==u.tolerance);
}
void want(Game &g,bool kept) {
    // Advance to the requested outcome in the real stream. No production cheats.
    for(int i=0;i<10000;++i) {
        auto copy=g.rng;
        if((std::uniform_int_distribution<int>(0,99)(copy)>=g.user[0].tolerance.risk())==kept)return;
        g.rng();
    }
    CHECK(false);
}
void doses() {
    Tolerance t;
    for(int i=0;i<125;++i) {
        int risk=0;
        for(int n=0;n<100;++n) {
            auto test=t;
            risk+=!test.swallow(n);
        }
        CHECK(risk==std::max(3,25-i/3));
        CHECK(!t.swallow(2) && t.valid() && !t.trace);
    }
    CHECK(t.risk()==3 && t.doses==66 && t.swallow(3));
    auto game=enter();
    auto &g=*game;
    auto &b=g.p[0];
    auto &u=g.user[0];
    int doses=0;
    for(int k=0;k<Count;++k)if(specimen(k)) {
        ++doses;
        for(bool kept:{false,true}) {
            const Item part=Item(k);
            b.gear.clearGear();
            b.gear.worn[Backpack-Head]=Hauler;
            bool turn=false;
            int slot=b.gear.space(part,turn);
            CHECK(slot>=0);
            b.gear.set(slot,part,turn,0,maxStack(k));
            CHECK(b.gear.valid());
            g.beginDiet(0);
            auto before=u.tolerance;
            CHECK(!g.command(0,{A::Use,k,int(Zone::Head)}));
            CHECK(before==u.tolerance && b.gear.count(part)==maxStack(k));
            want(g,kept);
            g.events.clear();
            CHECK(g.command(0,{A::Use,k}) && b.gear.count(part)==maxStack(k)-1);
            CHECK(g.events.size()==1);
            CHECK(kept ? g.events[0].kind==Sound::Clink :
                  retch::valid(g.events[0]) && g.events[0].tone==retch::Inhale);
            const auto dose=doseFor(k);
            CHECK(b.diet.left(dose.benefit)==(kept?60*dose.seconds:0));
            CHECK((g.a[0].heave>0)!=kept && b.diet.valid());
            CHECK(b.diet.pause==heaveFrames);
            CHECK(b.diet.blockedFor(dose.benefit)==(kept?60*dose.seconds:heaveFrames));
            CHECK(u.tolerance.doses==before.doses+1);
            CHECK(u.tolerance.trace==std::min(3,before.trace+int(kept)));
        }
    }
    CHECK(doses==29);
    saveCheck(u);
    u.tolerance.doses=67;
    CHECK(!u.valid());
    u.tolerance={66,4};
    CHECK(!u.valid());
}
void rejection() {
    auto game=enter(true);
    auto &g=*game;
    auto &b=g.p[0];
    auto &v=g.a[0];
    auto &u=g.user[0];
    auto &l=b.gear;
    CHECK(v.outfit.choice(wear::Mask)==wear::Dock && v.outfit.dye(wear::Mask)==wear::Oxide);
    const auto worn=l.worn;
    const auto look=v.outfit.codes;
    l.set(0,SumpMucus,false,0,3);
    CHECK(l.valid() && g.command(0,{A::Bind,SumpMucus,0,{Place::Cell,0}}));
    b.diet.start(doseFor(HaloEye));
    want(g,false);
    g.events.clear();
    CHECK(g.command(0,{A::Quick,0}));
    CHECK(u.tolerance.doses==1 && !u.tolerance.trace);
    CHECK(l.units(0)==2 && !b.diet.has(B::Mend) && b.diet.has(B::Sight));
    CHECK(!g.command(0,{A::Use,SumpMucus}) && !g.command(0,{A::Jump}) && l.units(0)==2);
    CHECK(v.heave==1 && !b.shoulder);
    g.input[0].ads=g.input[0].fire=g.input[0].sprint=1;
    int shots=b.energy();
    CHECK(g.events.size()==1 && retch::valid(g.events[0]) && g.events[0].tone==retch::Inhale);
    const uint8_t take=g.events[0].take;
    int phase=1;
    const auto steps=g.variations[0][0];
    for(int n=1;n<=heaveFrames;++n) {
        if(n==85) {
            Snapshot s;
            CHECK(decodeSnapshot(encodeSnapshot(g,0),s) && s.a[0].heave==85);
            CHECK(s.a[0].outfit.codes==look);
            CHECK(s.player.diet.has(B::Sight) && !s.player.diet.has(B::Mend));
            CHECK(decodeSnapshot(encodeSnapshot(g,1),s) && s.a[0].heave==85 && !s.player.diet.has(B::Sight));
            CHECK(s.a[0].outfit.codes==look);
            auto copy=std::make_unique<Game>(8);
            Replication tx;
            CHECK(tx.refreshMarket(g,0) && receiveMarket(tx.market,*copy,0));
            CHECK(copy->user[0].tolerance==u.tolerance);
        }
        g.events.clear();
        g.step();
        for(const auto &e:g.events)if(e.who==0) {
            CHECK(e.kind!=Sound::Poisoned && e.kind!=Sound::Step && e.kind!=Sound::Clink);
            if(e.kind!=Sound::Retch)continue;
            CHECK(retch::valid(e) && e.tone==phase && e.take==take);
            if(phase==retch::First)CHECK(v.heave==firstHeave-5);
            if(phase==retch::Second)CHECK(v.heave==secondHeave-5);
            if(retch::wet(phase))CHECK(v.heave==g.retches[0].impact);
            if(phase==retch::Recover)CHECK(v.heave==heaveFrames-35);
            ++phase;
        }
        CHECK(v.outfit.codes==look && u.wardrobe.look.codes==look && l.worn==worn);
        CHECK(!v.weapon.raised && b.energy()==shots && !b.diet.has(B::Mend));
    }
    CHECK(phase==retch::Count && steps==g.variations[0][0]);
    CHECK(!v.heave && !b.diet.pause && !b.diet.odour);
    g.input[0]={};
    want(g,true);
    CHECK(g.command(0,{A::Use,SumpMucus}) && !v.heave && b.diet.has(B::Mend));
    CHECK(u.tolerance.doses==2 && u.tolerance.trace==1);
    b.diet.pause=0;
    CHECK(!g.command(0,{A::Quick,0}) && g.problem==Problem::ActiveDose);
    CHECK(l.units(0)==1 && u.tolerance.doses==2);
    g.settle(0,false);
    CHECK(!b.diet.has(B::Mend) && u.tolerance.doses==2);
    saveCheck(u);
}
void interruptRefit() {
    auto game=enter(true);
    auto &g=*game;
    const auto look=g.user[0].wardrobe.look.codes;
    auto &a=g.a[0];
    g.p[0].gear.set(0,HaloEye,false,0,1);
    want(g,false);
    CHECK(g.command(0,{A::Use,HaloEye}) && a.heave==1);
    for(int i=1;i<firstHeave;++i)g.step();
    CHECK(a.heave==firstHeave && a.outfit.codes==look);
    CHECK(g.command(0,{A::Abandon}) && !a.heave);
    CHECK(g.user[0].wardrobe.look.codes==look);
    CHECK(g.command(0,{A::Deploy}));
    CHECK(!a.heave && a.outfit.codes==look && !g.p[0].diet.pause);
}
void wounds() {
    auto game=enter();
    auto &g=*game;
    auto &b=g.p[0];
    auto &v=g.a[0];
    auto &h=b.health;
    auto &d=b.diet;
    g.injure(0,Zone::LeftArm,55,Harm::Blow);
    CHECK(h.bleed[3]==Bleed::Heavy);
    d.start(doseFor(GallBladder));
    g.injure(0,Zone::RightArm,33,Harm::Blow);
    CHECK(h.bleed[4]==Bleed::None);
    int before=h.total();
    for(int i=0;i<40*60;++i){g.advanceWounds(0);g.digest(0);}
    CHECK(h.total()==before && h.clock[3]==20 && d.rebound==20*60);
    for(int i=0;i<10;++i){g.advanceWounds(0);g.digest(0);}
    CHECK(h.total()==before-1 && h.bleeding());
    CHECK(h.treat(Bandage,Zone::LeftArm) && h.worst()==Bleed::Light);
    CHECK(h.treat(Bandage,Zone::LeftArm));
    before=h.total();
    for(int i=10;i<20*60;++i){g.advanceWounds(0);g.digest(0);}
    CHECK(!d.rebound && !h.bleeding() && h.total()==before);
    h.hp[6]=0;
    v.hp=h.vitality();
    before=h.total();
    d.start(doseFor(SumpMucus));
    for(int i=0;i<15*60;++i)g.digest(0);
    CHECK(!h.hp[6] && h.total()==before+30 && v.hp==h.vitality() && !d.has(B::Mend));
    b.venom=3300;b.poisonLoss=320;
    b.gear.set(0,VeninFang);
    want(g,true);
    CHECK(g.command(0,{A::Use,VeninFang}) && !b.venom && !b.poisonLoss);
    d.start(doseFor(KilnRib));
    before=h.hp[1];
    b.gear.clearGear();
    g.damage(0,20,clients,Zone::Chest);
    CHECK(h.hp[1]==before-16);
    auto sway=shooterAngles(b,239);
    d.start(doseFor(NerveWhorl));
    auto focused=shooterAngles(b,239);
    CHECK(sway.len()>.0001f && std::abs(focused.len()-.30f*sway.len())<.0001f);
}
void movementBenefits() {
    auto game=enter();
    auto &g=*game;
    Input forward{};
    forward.z=1;
    forward.sprint=1;
    auto run=[&](Item bonus,bool sprint=true,bool starve=false) {
        Player b=g.p[0];
        b.stam=45;
        if(starve)b.food=0;
        if(bonus!=None)b.diet.start(doseFor(bonus));
        Input in=sprint?forward:Input{};
        Actor v=g.a[0];
        for(int i=0;i<12;++i)CHECK(movement(v,b,in,g.bits)==sprint);
        // Compare the stored speed, independent of the slope underfoot.
        return std::pair{std::hypot(float(b.velX),float(b.velZ)),b.stam-45};
    };
    const auto normal=run(None);
    CHECK(normal.first>4000 && normal.second<0);
    const auto pace=run(SplitJaw);
    CHECK(std::abs(pace.first/normal.first-1.18f)<.002f);
    CHECK(std::abs(pace.second-normal.second)<.001f);
    const auto wind=run(RaspHock);
    CHECK(wind.first==normal.first && std::abs(wind.second*2-normal.second)<.001f);
    CHECK(run(HartHeart,false).second>run(None,false).second);
    CHECK(run(KilnLung,false,true).second==run(None,false,true).second);
}
void scent() {
    auto game=enter();
    auto &g=*game;
    auto &t=g.trails[0];
    auto &b=g.p[0];
    auto &v=g.a[0];
    for(int dose=0;dose<3;++dose) {
        b.gear.set(0,Item(dose==0?HaloEye:dose==1?SplitJaw:NerveWhorl));
        want(g,true);
        CHECK(g.command(0,{A::Use,b.gear.cells[0]}));
        for(int n=0;n<heaveFrames;++n){++g.time;g.digest(0);}
    }
    while(g.time<1199){++g.time;g.digest(0);}
    CHECK(g.user[0].tolerance.trace==3 && !t.last && b.diet.odour==101);
    while(g.time<2700){++g.time;g.digest(0);}
    CHECK(t.last && b.diet.odour>1 && b.diet.odour<=100);
    const Vec old=v.pos;
    v.pos=old+Vec{0,12};
    const auto follow=[&](int index,int faction) {
        auto &hunter=g.a[index];
        hunter={};hunter.faction=faction;hunter.hp=120;hunter.pos=old+Vec{0,2};
        hunter.deck=v.deck;
        if(index==firstVisitor){hunter.look=8;g.encounter[0]={};}
        auto &bot=g.bots[index];
        bot={};
        bot.target=0;
        g.followScent(index);
        CHECK(!bot.searchUntil);
        bot.target=-1;
        g.followScent(index);
        if(faction==2) {
            CHECK(bot.searchUntil>g.time && dist(bot.goal,old)<.01f && dist(bot.goal,v.pos)>10);
            CHECK(bot.target<0 && bot.heard<0 && bot.seen<0);
        } else CHECK(!bot.searchUntil);
    };
    follow(clients,2);
    follow(firstVisitor,2);
    follow(clients+hollowCount,1);
    g.settle(0,true);
    CHECK(g.user[0].tolerance.trace==3 && !t.last);
    for(int n=3;n>0;--n) {
        CHECK(g.command(0,{A::Deploy}));
        CHECK(t.inherited==n && !t.power);
        g.time+=1200;
        g.digest(0);
        CHECK(t.power>0);
        g.time+=2400;
        g.settle(0,true);
        CHECK(g.user[0].tolerance.trace==n-1);
    }
    CHECK(g.user[0].tolerance.doses==3);
}
void strength() {
    auto game=enter();
    auto &g=*game;
    auto &b=g.p[0];
    auto &v=g.a[0];
    auto &l=b.gear;
    auto &u=g.user[0];
    b.gear.clearGear();
    l.worn[Backpack-Head]=Hauler;
    l.worn[Rig-Head]=Webbing;
    l.worn[Body-Head]=Carapace;
    l.worn[Head-Head]=Shell;
    l.arms[Sling]={Breaker};
    l.arms[Back]={Breaker};
    l.arms[Holster]={Morrow};
    for(int i=1;i<4;++i)l.set(i,Ration,false,0,3);
    b.gear.set(0,PorterTendon);
    CHECK(l.valid());
    want(g,true);
    CHECK(g.command(0,{A::Use,PorterTendon}) && b.loadLimit()==120.f);
    CHECK(b.diet.left(B::Strength)==10800);
    const int site=int(g.loot.size());
    g.loot.emplace_back();
    auto &c=g.loot.back();
    c.pos=v.pos;c.deck=v.deck;c.searched=true;
    CHECK(c.bag.add(Motor,15));
    c.known[0].set();
    b.opened=site;
    int loads=0;
    while(g.command(0,{A::Take,Motor}))++loads;
    std::cout<<loads<<" motors / "<<b.load()<<" kg / "<<explain(g.problem)<<"\n";
    CHECK(loads>0 && l.weight()>maxLoad && !b.overloaded() && l.valid(boostedLoad));
    CHECK(b.canJump(v));
    for(int i=0;i<10800;++i)g.digest(0);
    CHECK(b.loadLimit()==60.f && b.overloaded() && !b.canJump(v));
    CHECK(l.count(Motor)==loads && !l.valid() && l.valid(boostedLoad));
    CHECK(g.command(0,{A::Drop,Motor}) && l.count(Motor)==loads-1);
    CHECK(!g.command(0,{A::Take,Motor}));
    g.closeSearch(0);
    u.emptyStash();
    CHECK(u.stash.add(Water,2*u.stash.capacity()));
    g.settle(0,true);
    CHECK(u.gear.count(Motor)==loads-1);
    saveCheck(u);
    if(u.gear.weight()>maxLoad) {
        CHECK(!g.command(0,{A::Deploy}) && g.problem==Problem::Overweight);
        u.emptyStash();
        while(u.gear.weight()>maxLoad) {
            int i=int(std::find(u.gear.cells.begin(),u.gear.cells.end(),Motor)-u.gear.cells.begin());
            CHECK(g.command(0,{A::Move,Motor,-1,{Place::Cell,i},{Place::Store}}));
        }
    }
    CHECK(g.command(0,{A::Deploy}) && b.loadLimit()==60);
}
}
int main() {
    try {
        doses(); rejection(); interruptRefit(); wounds(); movementBenefits(); scent(); strength();
        std::cout<<"All 29 parts, rejection, wound clocks, scent, strength, save and network checks passed.\n";
    } catch(std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
}
