#include "net.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace dc;
#define CHECK(e) do {if (!(e)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #e);} while(false)
namespace {
using P=Place;
using A=Action;
void refill(Game &g) {
    for(int i=0;i<180 && g.p[0].reload;i++)g.step();
    CHECK(!g.p[0].reload && !g.p[0].changeLoad);
}
void cycle(Item frame) {
    Game g;
    auto &u=g.user[0];
    auto &l=u.gear;
    u.emptyStash();
    l={};
    l.active=fits(frame);
    auto &arm=l.arms[l.active];
    arm=Kit{frame};
    const Item standard=arm.ammo(),rare=arm.alternate();
    CHECK(!sold(rare) && sold(standard) && !usable(rare) && arm.valid());
    const int cap=arm.capacity();
    arm.charge=cap-2;
    CHECK(u.stash.add(rare,cap+2));
    Command switchTo{A::Move,rare,-1,{P::Store,rare},{P::Wear,l.active}};
    CHECK(g.transfer(0,switchTo,true));
    CHECK(u.stash[rare]==cap+2 && arm.ammo()==standard);
    CHECK(g.command(0,switchTo));
    CHECK(arm.ammo()==rare && arm.charge==cap);
    CHECK(u.stash[rare]==2 && u.stash[standard]==cap-2 && u.valid());
    CHECK(!g.command(0,switchTo));
    CHECK(g.command(0,{A::Move,standard,-1,{P::Store,standard},{P::Cell,1}}));
    CHECK(g.command(0,{A::Move,rare,-1,{P::Store,rare},{P::Cell,0}}));
    CHECK(g.command(0,{A::Deploy}));
    for(int i=clients;i<actors;i++)g.a[i].hp=0;
    auto &b=g.p[0];
    CHECK(!g.command(0,{A::Reload}) && g.problem==Problem::AlreadyFull);
    CHECK(g.command(0,{A::Reload,1}) && b.changeLoad && b.reload);
    CHECK(!g.command(0,{A::Move,standard,-1,{P::Cell,1},{P::Ground}}) && g.problem==Problem::Busy);
    Snapshot snap;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snap) && snap.player.changeLoad && snap.player.kit().ammo()==rare);
    refill(g);
    CHECK(b.kit().ammo()==standard && b.energy()==cap-2 && !b.reserve());
    CHECK(b.gear.count(rare)==cap+2 && b.gear.valid());
    CHECK(!g.command(0,{A::Reload})); // A partial charge never mixes.
    CHECK(g.command(0,{A::Reload,1}));
    refill(g);
    CHECK(b.energy()==cap && b.kit().ammo()==rare && b.reserve()==2 && b.gear.count(standard)==cap-2);
    g.pulse(0);
    CHECK(b.energy()==cap-1 && g.command(0,{A::Reload}));
    refill(g);
    CHECK(b.energy()==cap && b.kit().ammo()==rare && b.reserve()==1);
    g.settle(0,true);
    CHECK(arm.ammo()==rare && u.valid());
    std::stringstream bytes;
    CHECK(writeProfile(bytes,u));
    Profile copy;
    CHECK(readProfile(bytes,copy) && copy.gear.arms[l.active].ammo()==rare);
    CHECK(g.command(0,{A::Move,frame,-1,{P::Wear,l.active},{P::Store}}));
    const auto stored=u.stored.kitAt(Pockets::storeKey(frame));
    CHECK(stored.ammo()==rare && stored.charge==cap);
    if (!items[frame].value) {
        // Free issue remains personal even when loaded. Swapping back recovers the payload.
        CHECK(!g.traderOffer(2,frame,0,1,stored));
        CHECK(!g.command(0,{A::Sell,frame,1,{P::Store,frame},{},0,0,None,2}));
        CHECK(!g.command(0,{A::List,frame,38,{P::Store,frame}}));
        CHECK(g.command(0,{A::Move,frame,-1,{P::Store,frame},{P::Wear,Holster}}));
        const int held=u.stash[rare]+l.count(rare);
        CHECK(u.stash.add(standard,1));
        CHECK(g.command(0,{A::Move,standard,-1,{P::Store,standard},{P::Wear,Holster}}));
        CHECK(l.arms[Holster].ammo()==standard && u.stash[rare]+l.count(rare)==held+cap && u.valid());
        return;
    }
    CHECK(g.traderOffer(2,frame,0,1,stored)==g.traderOffer(2,frame)+g.traderOffer(2,rare,0,cap));
    CHECK(g.command(0,{A::List,frame,38,{P::Store,frame}}));
    Replication tx;
    Game peer;
    CHECK(tx.refreshMarket(g,1) && receiveMarket(tx.market,peer,1));
    CHECK(peer.orders.at(0).kit.ammo()==rare && peer.orders.at(0).kit.charge==cap);
    CHECK(g.command(1,{A::Purchase,1}));
    auto &buyer=g.user[1];
    CHECK(buyer.stored.kitAt(Pockets::storeKey(frame,buyer.stash[frame]-1)).ammo()==rare);
}
void stashAndFullPockets() {
    Game g;
    auto &u=g.user[0];
    u.gear={};u.emptyStash();
    CHECK(u.stash.add(Lumen) && u.stash.add(LumenCinder,10));
    CHECK(g.command(0,{A::Move,Lumen,-1,{P::Store,Lumen},{P::Wear,Sling}}));
    auto &l=u.gear;
    auto &arm=l.arms[Sling];
    CHECK(arm.charge==10 && arm.ammo()==LumenCinder && !u.stash[LumenCinder]);
    for(int i=1;i<pocketCount;i++) l.set(i,Patch);
    l.set(0,LumenShard,false,0,14);
    CHECK(u.valid());
    CHECK(!l.changeCharge(Sling));
    CHECK(arm.charge==10 && arm.ammo()==LumenCinder && l.count(LumenShard)==14);
    l.set(0,LumenShard,false,0,12);
    CHECK(l.changeCharge(Sling) && l.count(LumenCinder)==10);
    arm.charge=0;
    CHECK(l.reserveType(Sling)==LumenCinder && l.fill(Sling)==10 && arm.ammo()==LumenCinder);
    CHECK(!l.changeCharge(Sling));
    CHECK(u.stash.add(LumenShard,24*u.stash.capacity()));
    CHECK(!g.command(0,{A::Move,LumenShard,-1,{P::Store,LumenShard},{P::Wear,Sling}}));
    CHECK(arm.ammo()==LumenCinder && arm.charge==10 && u.stash[LumenShard]==24*u.stash.capacity() && u.valid());
    arm.payload=KiteWisp;
    CHECK(!arm.valid() && !u.valid());
}
void remains() {
    Game g;
    CHECK(g.command(0,{A::Deploy}));
    int id=clients,whorls=0,ordinary=0,empty=0;
    constexpr Item sample[]{SplitJaw,GallBladder,HaloEye,SumpMucus};
    const auto before=g.loot.size();
    for (int i=0;i<160;i++) {
        auto &v=g.a[id];
        v.hp=10;v.faction=2;v.look=uint8_t((i%4)<<4);
        g.damage(id,12,0);
        CHECK(g.loot.size()==before+1);
        auto &body=g.loot.back();
        CHECK(body.bag[sample[i%4]]<=1 && body.bag.validLayout());
        ordinary+=body.bag[sample[i%4]];
        empty+=!body.stocked();
        for (int k=0;k<Count;k++) CHECK(!body.bag[k] || specimen(k));
        whorls+=body.bag[NerveWhorl];
        g.loot.pop_back();
        g.effects.clear();
    }
    CHECK(whorls>0 && whorls<35 && ordinary>55 && ordinary<120 && empty>20 && empty<90);
}
}
int main()try {
    for (auto k:{Lumen,Vesper,Kite}) cycle(k);
    stashAndFullPockets();remains();
    std::cout<<"All charge swaps, timed reloads, persistence, exchange, rollback and Horror drops passed\n";
} catch (const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
