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
bool same(const Bag &a,const Bag &b) {return a==b && a.places==b.places && a.stacks==b.stacks && a.upper==b.upper;}
bool same(const Pockets &a,const Pockets &b) {
    vector<uint8_t> first,second;
    a.encode(first); b.encode(second);
    return first==second;
}
void matches(const Game &g,const Game &replica,int id) {
    CHECK(replica.time==g.time && replica.round==g.round && replica.bits.district==g.bits.district);
    CHECK(replica.bits.weatherSeed==g.bits.weatherSeed);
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
void districtExtent(int district) {
    Game g(1986);
    CHECK(g.selectDistrict(district));
    CHECK(g.command(0,{A::Deploy}));
    g.time=100;
    const Vec west{-378.793f,-202.8f},east{379.57f,201.63f};
    g.a[0].pos=west;
    g.a[1].pos=east;
    g.bits.liftTravel=37;
    g.beacons[0]={east,150,Flare};
    g.bolts[0]={west,east,1,1,90,125,0,7,Halo};
    Snapshot s;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
    auto near=[](Vec a,Vec b){return std::abs(a.x-b.x)<=.00782f && std::abs(a.z-b.z)<=.00782f;};
    CHECK(s.bits.weatherSeed==g.bits.weatherSeed);
    CHECK(s.bits.liftTravel==37 && near(s.a[0].pos,west) && near(s.a[1].pos,east));
    CHECK(near(s.beacons[0].pos,east) && near(s.bolts[0].start,west) && near(s.bolts[0].end,east));
    const auto &links=trial::layout(district).links;
    // These are ground-floor districts. A fabricated landing cannot
    // teleport a peer. Test every real gate at a partially-open pose.
    if(links.empty())CHECK(!g.command(0,{A::Landing,0,g.round}));
    for(int i=0;i<WorldState::gates;i++){
        g.bits.position(i,13);
        CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
        CHECK(s.bits.aperture(i)==g.bits.aperture(i));
        g.bits.position(i,0);
    }
    for(int k=0;k<int(links.size());++k) {
        const auto &link=links[k];
        CHECK(!g.command(0,{A::Landing,k,g.round}));
        g.a[0].pos=link.at;
        CHECK(!g.command(0,{A::Landing,k,g.round-1}));
        g.a[1].pos=link.to;
        g.a[1].hp=90;
        CHECK(!g.command(0,{A::Landing,k,g.round}));
        g.a[1].pos=east;
        CHECK(g.command(0,{A::Landing,k,g.round}));
        CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
        CHECK(near(s.a[0].pos,link.to));
        g.a[0].pos=west;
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
    g.a[0].pos=world(g.bits).sites[1];
    CHECK(g.command(0,{A::Inspect,1}));
    finishSearch(g);
    CHECK(host.refresh(g,0));
    auto initial=host.contents;
    auto motion=host.motion(g,0);
    CHECK(motion.size<720 && remote.observe(motion,sample,replica,0));
    CHECK(replica.bits.weatherSeed==g.bits.weatherSeed);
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
    const int priorShard=replica.loot[1].bag[LumenShard];
    CHECK(g.command(0,{A::Move,LumenShard,1,{P::Cell,9},{P::Store,205},0,5}));
    CHECK(host.refresh(g,0));
    auto changed=host.contents;
    Packet changedMotion=host.motion(g,0);
    // Reliable contents arrived first. Never splice them onto an old frame.
    CHECK(remote.receive(changed,replica,0));
    CHECK(replica.loot[1].bag[LumenShard]==priorShard);
    CHECK(remote.observe(changedMotion,sample,replica,0) && remote.ready());
    matches(g,replica,0);
    CHECK(!remote.receive(initial,replica,0));
    CHECK(replica.loot[1].bag.unitsAt(205)==5);
    CHECK(g.command(0,{A::Move,LumenShard,1,{P::Store,LumenShard,206},{P::Cell,8},0,2}));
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
    CHECK(g.selectDistrict(mapSize::cycle(district,1)) && g.command(0,{A::Deploy}));
    CHECK(host.refresh(g,0) && remote.receive(host.contents,replica,0));
    CHECK(remote.observe(host.motion(g,0),sample,replica,0) && remote.ready());
    CHECK(!remote.observe(changedMotion,sample,replica,0));
    CHECK(!remote.receive(changed,replica,0));
    matches(g,replica,0);
}
void lateRaid() {
    // 18:12.267 was the first tick that used to wrap. Exercise the actual
    // command path and the private and shared parts of a snapshot.
    Game g(272);
    equipWorkshopTest(g.user[0]);
    CHECK(g.command(0,{A::Deploy}));
    constexpr int rollover=1<<16;
    static_assert(limit>rollover);
    g.time=rollover-8;
    g.a[0].pos=world(g.bits).sites[1];
    CHECK(g.command(0,{A::Inspect,1}));
    const int first=g.p[0].searchUntil;
    CHECK(first>rollover);
    Snapshot s;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),s) && s.player.searchUntil==first);
    g.time=rollover+5;
    g.updateSearch(0);
    CHECK(g.p[0].searchUntil==first);
    g.bolts[0]={{0,0},{1,2},1,1,rollover-9,rollover+12,rollover+3,clients,Canker};
    CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
    CHECK(s.bolts[0].fired==rollover-9 && s.bolts[0].impact==rollover+3);
    finishSearch(g);
    CHECK(g.time>=first);
    g.summon(0);
    g.connect(0,0,handset::Static);
    CHECK(g.choir.since==g.time+1 && g.switchboard.lines[0].quietUntil>g.time);
    g.damage(0,7,clients,Zone::RightArm);
    g.bolts[0]={{0,0},{1,2},1,1,g.time-12,g.time+9,g.time-1,clients,Canker};
    g.bolts[1]={{3,4},{4,5},1,1,g.time-1,g.time+19,0,clients,Venin};
    CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
    CHECK(s.choir.since==g.time+1 && s.switchboard.lines[0].began==g.time);
    CHECK(s.player.hitTick==g.time+1 && s.bolts[0].impact==g.bolts[0].impact);
    CHECK(s.bolts[1].fired==g.time-1 && s.bolts[1].arrival==g.time+19);
    Game timeout(272);
    CHECK(timeout.command(0,{A::Deploy}));
    timeout.time=limit-1;
    timeout.step();
    CHECK(timeout.p[0].result<0 && decodeSnapshot(encodeSnapshot(timeout,0),s));
    CHECK(s.report.outcome==End::TimedOut && s.report.duration==limit);
}
void mixedFlights() {
    Game g(272),replica(1412);
    Replication host;
    StorageSync remote;
    Snapshot whole,motion;
    CHECK(g.command(0,{A::Deploy}));
    const int t=g.time=(1<<16)+31;
    // Mix exact endpoints at both limits of the short form with a shot
    // one grid step beyond it, raised floors and a lingering pool.
    const float step=mapSize::full ? 1.f/64 : .01f;
    for (int i=0;i<boltCount;++i) {
        Vec from{float(i-8),float(8-i)};
        Vec to=from+Vec{float(i%2 ? -2048 : 2047)*step,float(i%2 ? 2047 : -2048)*step};
        g.bolts[i]={from,to,127*step,0,t-17,t+17,0,int8_t(actors-1-i),Venin};
    }
    g.bolts[1].end.x-=step;
    g.bolts[2].end.z-=step;
    g.bolts[3].y=128*step;
    g.bolts[4].h=-step;
    g.bolts[5].arrival=t+133;
    g.bolts[6]={{2,3},{3,-1},1,127*step,t-399,t-273,t-273,clients,Canker};
    g.bolts[7]={{-1,2},{4,-2},1,1,t-31,t+15,t,clients,Halo};
    CHECK(host.refresh(g,0) && remote.receive(host.contents,replica,0));
    CHECK(decodeSnapshot(encodeSnapshot(g,0),whole));
    CHECK(remote.observe(host.motion(g,0),motion,replica,0) && remote.ready());
    for (int i=0;i<boltCount;++i) {
        const auto &a=whole.bolts[i],&b=replica.bolts[i];
        CHECK(a.live(t) && b.live(t) && a.owner==b.owner && a.kind==b.kind);
        CHECK(!dist(a.start,b.start) && !dist(a.end,b.end) && a.y==b.y && a.h==b.h);
        CHECK(a.fired==b.fired && a.arrival==b.arrival && a.impact==b.impact);
    }
    g.bolts[0].impact=t+1;
    CHECK(!remote.observe(host.motion(g,0),motion,replica,0));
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
    auto &build=u.builds.back();
    build.frame=Lumen;
    build.parts[coilSlot]=DuskCoil;
    build.name={'B','L','U','E'};
    CHECK(u.valid() && tx.refreshMarket(g,1));
    CHECK(tx.market.size>4000 && receiveMarket(tx.market,replica,1));
    CHECK(same(u.stored,replica.user[1].stored));
    CHECK(u.builds==replica.user[1].builds);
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
    CHECK(replica.orders.empty() && replica.user[1].stash[Credits]==222 && g.user[0].stash[LumenShard]==count+7);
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
    for(int d:dc::mapSize::rotation) {districtExtent(d);itemDelay(d);}
    lateRaid();mixedFlights();fullRaid();storageAndEscrow();
} catch (const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
