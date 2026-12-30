#include "return-fixture.hpp"
#include "net.hpp"
#include <iostream>
#include <stdexcept>
using namespace dc;
using Op=Action;
#define CHECK(expr) do {if (!(expr)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #expr);} while(false)

namespace {
void step(Game &g,int n) { for (int i=0;i<n;++i) g.step(); }
void quiet(Game &g,int district,unsigned seed) {
    g=Game(seed);
    CHECK(g.selectDistrict(district));
    CHECK(g.command(0,{Op::Deploy}));
    for (int i=clients;i<actors;++i) g.a[i].hp=0;
}
bool emitted(Game &g,Sound sound) {
    return std::any_of(g.events.begin(),g.events.end(),[&](auto &e){return e.kind==sound;});
}
void checkWire(Game &g) {
    auto msg=encodeSnapshot(g,0);
    Snapshot snap;
    CHECK(decodeSnapshot(msg,snap));
    Game copy;
    applySnapshot(snap,copy,0);
    const auto &a=g.conditions,&b=copy.conditions;
    CHECK(a.watch==b.watch && a.surge==b.surge && a.first==b.first && a.breakers==b.breakers &&
          a.serviceUntil==b.serviceUntil && a.onCall==b.onCall && a.sounded==b.sounded);
    CHECK(copy.bonuses()==g.bonuses() && copy.p[0].calling==g.p[0].calling && copy.p[0].exits==g.p[0].exits);
}
void switches(int district) {
    for (int first:{0,1}) {
        Game g;
        const int gate=serviceExit(WorldState(0,district));
        bool picked=false;
        for (int seed=1;seed<100 && !picked;seed++) {
            quiet(g,district,seed);
            picked=!(g.p[0].exits&(1<<gate)) && g.conditions.first==first;
        }
        CHECK(picked);
        auto &s=g.conditions;
        auto &a=g.a[0];
        auto &b=g.p[0];
        auto base=b.exits;
        auto &c=cabinets[district];
        auto &exit=world(g.bits).exits[gate];
        a.pos=returnTest::approach(exit,g.bits);
        CHECK(!g.command(0,{Op::Call,gate}) && !g.command(0,{Op::Call,-1}) && !g.command(0,{Op::Call,4}));
        CHECK(!g.command(0,{Op::Switchboard,-1}) && !g.command(0,{Op::Switchboard,2}));
        CHECK(!g.command(0,{Op::Switchboard,0}));
        a.pos=c[1-first].approach();
        CHECK(!blocked(a.pos,g.bits) && g.command(0,{Op::Switchboard,1-first}));
        CHECK(!s.breakers && emitted(g,Sound::Alarm) && b.exits==base);
        a.pos=c[first].centre-c[first].facing*1.5f;
        CHECK(!g.command(0,{Op::Switchboard,first}));
        a.pos=c[first].approach();
        CHECK(!blocked(a.pos,g.bits) && g.command(0,{Op::Switchboard,first}));
        CHECK(s.breakers==(1<<first) && !g.command(0,{Op::Switchboard,first}));
        checkWire(g);
        a.pos=c[1-first].approach();
        CHECK(g.command(0,{Op::Switchboard,1-first}) && s.breakers==3 && s.serviceUntil==g.time+5400);
        CHECK((g.bonuses()&(1<<gate)) && !g.command(0,{Op::Call,gate}));
        a.pos=exit+Vec{0,Portal::reach+.48f};
        CHECK(!g.command(0,{Op::Call,gate}));
        a.pos=returnTest::approach(exit,g.bits);
        step(g,16);
        CHECK(!b.portal.seconds() && g.command(0,{Op::Call,gate}));
        step(g,110);
        CHECK(b.portal.seconds()>1 && b.calling==(1<<gate));
        checkWire(g);
        a.pos=c[first].approach();
        g.step();
        CHECK(!b.portal.seconds() && !b.calling && b.exits==base);
        a.pos=returnTest::approach(exit,g.bits);
        CHECK(g.command(0,{Op::Call,gate}));
        if (!first) {
            g.time=s.serviceUntil-2;
            step(g,3);
            CHECK(!s.breakers && !s.serviceUntil && !(g.bonuses()&(1<<gate)));
            CHECK(!b.portal.seconds() && !b.calling && b.exits==base && !b.result);
            for (int k=0;k<4;k++) if (b.exits&(1<<k)) { a.pos=returnTest::approach(world(g.bits).exits[k],g.bits);break; }
        }
        step(g,242);
        returnTest::cross(g);
        CHECK(b.result==1 && !g.live());
    }
}
void regions(int district) {
    Game g;
    const int drops=mapSize::full || district ? 12 : 10;
    int all=0,watch=0,randomExit=0,onCall=0,surge=0,full=0,total=0;
    for(int seed=0;seed<144;++seed) {
        quiet(g,district,seed);
        auto &d=world(g.bits);
        const auto &c=g.conditions;
        watch|=1<<c.watch;
        surge|=1<<c.surge;
        randomExit|=c.onCall;
        onCall+=!!c.onCall;
        for(int j=1;j<clients;++j) CHECK(g.command(j,{Op::Deploy}));
        int used=0;
        for(int j=0;j<clients;++j) {
            int mask=1<<g.p[j].spawn;
            CHECK(!(mask&used));
            used|=mask;
            all|=mask;
            int exits=0;
            for(int k=0;k<4;k++) if(g.p[j].exits&(1<<k)) {
                ++exits;
                CHECK((g.a[j].pos.z>0)!=(d.exits[k].z>0));
            }
            CHECK(exits==2);
        }
        int hidden=0;
        for(int i=0;i<int(d.sites.size());i++) if (d.sites[i].hidden()) {
            ++hidden;
            auto &site=g.loot[i];
            int parcels=site.bag.slots();
            for (int k=0;k<Count;k++) if (isAmmo(k) && site.bag[k])
                parcels+=site.bag.stackCount(Item(k))-site.bag[k];
            CHECK(site.bag.validLayout() && parcels>=1 && parcels<=3);
            full+=parcels>1;
            total+=parcels;
            g.a[0].pos=site.pos+Vec{0,1.5f};
            CHECK(!g.reachable(0,i));
            g.a[0].pos=site.pos;
            CHECK(!blocked(site.pos,g.bits) && g.reachable(0,i) && g.command(0,{Op::Inspect,i}));
            CHECK(g.command(0,{Op::Close}));
        }
        CHECK(hidden==drops);
        if (c.onCall && !(c.onCall&g.p[0].exits)) {
            int k=0;
            while ((1<<k)!=c.onCall) ++k;
            g.a[0].pos=returnTest::approach(d.exits[k],g.bits);
            step(g,241);
            CHECK(!g.p[0].portal.seconds() && g.command(0,{Op::Call,k}));
            step(g,241);
            returnTest::cross(g);
            CHECK(g.p[0].result==1);
        }
    }
    CHECK(all==(1<<world(g.bits).spawns.size())-1 && watch==63 && surge==10);
    CHECK(randomExit==(15^(1<<serviceExit(g.bits))) && onCall>38 && onCall<98);
    CHECK(full>75*drops && full<132*drops);
    std::cout<<world(g.bits).name<<" / "<<drops<<" hidden caches per map, 144 runs with "<<total
             <<" items, "<<onCall<<" extra pickups per 144 raids\n";
}
void alarms(int district) {
    Game g;
    quiet(g,district,1986);
    for (int i=0;i<6;i++) {
        g.events.clear();
        g.conditions.watch=i;
        g.conditions.sounded=0;
        g.a[0].pos=passages(g.bits)[i];
        CHECK(!blocked(g.a[0].pos,g.bits));
        g.a[0].pose=1;
        g.step();
        CHECK(!emitted(g,Sound::Alarm) && !g.conditions.sounded);
        g.a[0].pose=0;
        g.step();
        CHECK(emitted(g,Sound::Alarm) && g.conditions.sounded==g.time);
        g.events.clear();
        step(g,120);
        CHECK(!emitted(g,Sound::Alarm));
        checkWire(g);
    }
    Snapshot bad;
    g.conditions.watch=6;
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),bad));
    g.conditions.watch=1;
    g.conditions.onCall=3;
    CHECK(!decodeSnapshot(encodeSnapshot(g,0),bad));
}
void weights() {
    Game g;
    array<int,Count> tally{};
    for (int n=0;n<250000;++n) tally[g.cacheRoll()]++;
    int kinds=0;
    for (int i=0;i<Count;i++) {
        CHECK((tally[i]>0)==(cacheWeight(Item(i))>0));
        if (tally[i]) ++kinds;
    }
    // Neither the original four Hollow parts nor the newer exclusive tissues belong in caches.
    for (int k=SplitJaw;k<=SumpMucus;++k) CHECK(!tally[k]);
    for (int k=ChoirLarynx;k<=KilnLung;++k) CHECK(!tally[k]);
    for (int k=RelaySlip;k<=FerrySlip;++k) CHECK(!tally[k]);
    CHECK(!tally[Credits] && !tally[RedReel] && !tally[DiverBell] && !tally[Recording] && !tally[BlackBox] && !tally[Sample]);
    for(int k=MatLoom;k<Count;++k)CHECK(!tally[k]);
    CHECK(kinds==permanentItems-(FerrySlip-RelaySlip+1)-4-2*huntKinds-(Count-MatLoom));
    CHECK(tally[NerveWhorl]>=60 && tally[NerveWhorl]<375);
    CHECK(tally[Pearl]>=60 && tally[Pearl]<375 && tally[Pearl]*40<tally[Water]);
    std::cout<<kinds<<" possible finds / "<<tally[Pearl]<<" pearls in 250000 cache draws\n";
}
}
int main() try {
    for(int d:dc::mapSize::rotation) {regions(d);switches(d);alarms(d);}
    weights();
} catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
