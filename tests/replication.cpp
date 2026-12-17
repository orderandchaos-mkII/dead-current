#include "equipped.hpp"
#include "search-fixture.hpp"
#include "net.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
using A=Action;
using P=Place;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#expr); } while (false)

namespace {
bool same(const Bag &a,const Bag &b) {return a==b && a.places==b.places && a.stacks==b.stacks;}
bool same(const Pockets &a,const Pockets &b) {
    vector<uint8_t> first,second;
    a.encode(first); b.encode(second);
    return first==second;
}
void matches(const Game &g,const Game &replica,int id) {
    CHECK(replica.time==g.time && replica.round==g.round && replica.bits.district==g.bits.district);
    CHECK(replica.p[id].opened==g.p[id].opened && replica.p[id].energy()==g.p[id].energy());
    CHECK(replica.p[id].gear.extra==g.p[id].gear.extra);
    CHECK(same(g.carried[id],replica.carried[id]));
    CHECK(replica.loot.size()==g.loot.size());
    for (int i=0;i<int(g.loot.size());i++) {
        const auto &a=g.loot[i], &b=replica.loot[i];
        CHECK(a.type==b.type && a.outfit==b.outfit);
        CHECK(dist(a.pos,b.pos)<.011f && bool(a.bag.slots())==b.stocked());
        if (i==g.p[id].opened) {
            CHECK(same(a.bag,b.bag) && same(a.packs,b.packs));
        } else CHECK(b.packs.empty() && !b.bag.slots() && b.bag.validLayout());
    }
}
void itemDelay(int district) {
    Game g(272),replica(1412);
    equipWorkshopTest(g.user[0]);
    Replication host;
    StorageSync remote;
    Snapshot sample;
    CHECK(g.selectDistrict(district));
    CHECK(g.command(0,{A::Deploy}));
    g.a[0].pos=world(g.bits).sites[28];
    CHECK(g.command(0,{A::Inspect,28}));
    finishSearch(g);
    CHECK(host.refresh(g,0));
    auto initial=host.contents;
    auto motion=host.motion(g,0);
    CHECK(motion.size<720 && remote.observe(motion,sample,replica,0));
    CHECK(!remote.ready() && replica.p[0].opened==-1);
    // Missing inventory cannot stall motion, even with a dropped motion
    // packet and a late copy of the packet immediately before it.
    for (int i=1;i<=21;i++) {
        g.time+=2;
        g.a[0].yaw=i*.06f;
        CHECK(!host.refresh(g,0));
        Packet frame=host.motion(g,0);
        if (i%6==0) continue;
        CHECK(remote.observe(frame,sample,replica,0));
        CHECK(!remote.observe(motion,sample,replica,0));
        CHECK(replica.time==g.time && std::abs(replica.a[0].yaw-g.a[0].yaw)<.001f);
        CHECK(!remote.ready() && replica.p[0].opened==-1);
    }
    CHECK(remote.receive(initial,replica,0) && remote.ready());
    matches(g,replica,0);
    CHECK(!remote.receive(initial,replica,0));
    CHECK(g.command(0,{A::Move,LumenShard,28,{P::Cell,9},{P::Store,205},0,5}));
    CHECK(host.refresh(g,0));
    auto changed=host.contents;
    Packet changedMotion=host.motion(g,0);
    // Reliable contents arrived first. Never splice them onto an old frame.
    CHECK(remote.receive(changed,replica,0));
    CHECK(!replica.loot[28].bag[LumenShard]);
    CHECK(remote.observe(changedMotion,sample,replica,0) && remote.ready());
    matches(g,replica,0);
    CHECK(!remote.receive(initial,replica,0));
    CHECK(replica.loot[28].bag.unitsAt(205)==5);
    CHECK(g.command(0,{A::Move,LumenShard,28,{P::Store,LumenShard,206},{P::Cell,8},0,2}));
    CHECK(host.refresh(g,0));
    auto intermediate=host.contents;
    CHECK(g.command(0,{A::Close}));
    CHECK(host.refresh(g,0));
    CHECK(remote.observe(host.motion(g,0),sample,replica,0));
    CHECK(!remote.receive(intermediate,replica,0));
    CHECK(remote.receive(host.contents,replica,0) && remote.ready());
    matches(g,replica,0);
    // A frame from the preceding raid must never undo a new deployment.
    g.settle(0,true);
    CHECK(g.selectDistrict(1-district) && g.command(0,{A::Deploy}));
    CHECK(host.refresh(g,0) && remote.receive(host.contents,replica,0));
    CHECK(remote.observe(host.motion(g,0),sample,replica,0) && remote.ready());
    CHECK(!remote.observe(changedMotion,sample,replica,0));
    CHECK(!remote.receive(changed,replica,0));
    matches(g,replica,0);
}
void fullRaid() {
    Game g(999),replica(755);
    Replication host;
    StorageSync remote;
    Snapshot sample;
    CHECK(g.command(0,{A::Deploy}));
    g.time=100;
    for(auto &b:g.beacons) b={{0,1},150,Flare};
    for(auto &q:g.bolts) q={{1,2},{3,4},1,1,90,125,0,7,Halo};
    for(int i=0;i<actors;++i)g.a[i].wound=Bleed(i%3);
    g.loot.resize(lootLimit);
    for(int i=int(world(g.bits).sites.size());i<lootLimit;i++)
        g.loot[i]={{float(i%45),float(i/5)},2};
    g.p[0].opened=lootLimit-1;
    CHECK(g.loot.back().bag.add(KiteSpark,storeSize*maxStack(KiteSpark)));
    CHECK(host.refresh(g,0));
    auto whole=encodeSnapshot(g,0);
    auto motion=host.motion(g,0);
    CHECK(motion.size<1100 && whole.size>2*motion.size);
    for (size_t size=0;size<motion.size;size++) {
        Packet packet(motion.data.data(),size);
        CHECK(!remote.observe(std::move(packet),sample,replica,0));
    }
    CHECK(!remote.sequence);
    for(size_t size=0;size<host.contents.size;size++) {
        Packet packet(host.contents.data.data(),size);
        CHECK(!remote.receive(std::move(packet),replica,0));
    }
    CHECK(!remote.revision && remote.receive(host.contents,replica,0));
    CHECK(remote.observe(motion,sample,replica,0) && remote.ready());
    CHECK(replica.bolts.back().live(100) && replica.beacons.back().until==150);
    for(int i=0;i<actors;++i)
        CHECK(g.a[i].faction==replica.a[i].faction && g.a[i].wound==replica.a[i].wound);
    matches(g,replica,0);
    std::cout<<"Worst activity / "<<whole.size<<" bytes complete / "<<motion.size
             <<" bytes motion / "<<host.contents.size<<" bytes on inventory change\n";
}

void storageAndEscrow() {
    Game g,replica(234);
    Replication tx;
    StorageSync sync;
    Snapshot sample;
    auto &u=g.user[1];
    equipWorkshopTest(u);
    constexpr int depth=512;
    CHECK(u.stash.add(Satchel));
    uint32_t parent=Pockets::storeKey(Satchel);
    for (int i=1;i<depth;i++) {
        auto child=u.stored.allocate();
        auto &grid=u.stored.nodes.try_emplace(parent,Satchel).first->second;
        grid.set(0,Satchel,false,child);
        parent=child;
    }
    u.stored.nodes.try_emplace(parent,Satchel).first->second.set(0,KiteSpark,false,0,0,28);
    CHECK(u.valid() && tx.refreshMarket(g,1));
    CHECK(tx.market.size>4000 && receiveMarket(tx.market,replica,1));
    CHECK(same(u.stored,replica.user[1].stored));
    CHECK(!tx.refreshMarket(g,1));
    auto pile=u.stash.stackPos(LumenShard);
    CHECK(g.command(1,{A::List,LumenShard,22,{P::Store,LumenShard,uint32_t(pile+1)},{},0,7}));
    CHECK(tx.refreshMarket(g,1));
    auto bad=tx.market;
    bad.data.back()=255;
    CHECK(!receiveMarket(bad,replica,1) && replica.orders.empty());
    CHECK(receiveMarket(tx.market,replica,1) && replica.orders.size()==1);
    auto order=replica.orders[0];
    CHECK(order.quantity==7 && order.price==22);
    const auto count=g.user[0].stash[LumenShard];
    CHECK(g.command(0,{A::Purchase,order.id}));
    CHECK(tx.refreshMarket(g,1) && receiveMarket(tx.market,replica,1));
    CHECK(replica.orders.empty() && replica.user[1].cash==222 && g.user[0].stash[LumenShard]==count+7);
    CHECK(!tx.refreshMarket(g,1));

    CHECK(g.command(1,{A::Move,Survey,-1,{P::Store},{P::Cell,readyCount},1}));
    auto pack=Pockets::cellKey(readyCount);
    CHECK(g.command(1,{A::Move,Bandage,-1,{P::Store},{P::CarriedBag,0,pack}}));
    CHECK(g.command(1,{A::Deploy}));
    CHECK(tx.refresh(g,1));
    CHECK(sync.receive(tx.contents,replica,1));
    CHECK(sync.observe(tx.motion(g,1),sample,replica,1));
    matches(g,replica,1);
    CHECK(replica.carried[1].get(pack)->units(0)==3);
    for(int i=1;i<=240;i++) {
        g.time+=2;
        g.a[1].yaw=i*.016f;
        CHECK(!tx.refresh(g,1));
        CHECK(sync.observe(tx.motion(g,1),sample,replica,1));
        if(i%30==0) matches(g,replica,1);
    }
    auto regular=tx.motion(g,1);
    std::cout<<depth<<" nested stashed bags / "<<regular.size
             <<" bytes per regular motion update, 0 repeated contents in 240 updates\n";
}
}
int main() try {
    for(int d=0;d<districtCount;d++) itemDelay(d);
    fullRaid();storageAndEscrow();
} catch (const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
