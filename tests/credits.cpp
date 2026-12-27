#include "net.hpp"
#include "search-fixture.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace dc;
using A=Action;
using P=Place;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#x); } while(false)

namespace {
void amounts() {
    // Sample the same amount generator used in tills via cheap pocket draws.
    // Cover every whole amount, especially both sides of the old byte limit.
    std::bitset<501> seen;
    int militia=0,raiders=0,common=0,high=0;
    constexpr int trials=8'000'000;
    for (int i=0;i<trials;++i) {
        const uint32_t seed=uint32_t(i)*0x9e3779b9u;
        int cr=pocketCredits(seed,{},firstScav,0);
        militia+=pocketCredits(seed,{},clients,0)>0;
        CHECK(cr>=0 && cr<=500);
        seen.set(cr);
        raiders+=cr>0;
        common+=cr>=10 && cr<=50;
        high+=cr>100;
    }
    CHECK(seen.all());
    CHECK(militia>.07*trials && militia<.09*trials);
    CHECK(raiders>.13*trials && raiders<.15*trials);
    CHECK(common>.79*raiders && common<.83*raiders);
    CHECK(high>.02*raiders && high<.04*raiders);
}
void wideStacks() {
    Bag till{};
    for (int n:{1,255,256,257,499,500}) CHECK(till.putStack(Credits,n,till.stackCount(Credits)));
    CHECK(till.validLayout() && !till.putStack(Credits,501,10));
    Packet packet(Type::Contents);
    packet.put(till);
    Type type;
    Bag replica{};
    CHECK(packet.read(type) && packet.read(replica) && !packet.left());
    CHECK(replica==till && replica.stacks==till.stacks && replica.unitsAt(2)==256);
    CHECK(replica.moveStack(Credits,244,5,2) && replica.unitsAt(2)==500 && replica.unitsAt(5)==256);
    CHECK(!replica.moveStack(Credits,1,5,2));
    Pockets packs;
    auto &grid=packs.nodes.try_emplace(Pockets::cellKey(readyCount),Satchel).first->second;
    for (int i=0;i<6;i++) grid.set(i,Credits,false,0,0,till.unitsAt(i));
    vector<uint8_t> bytes;
    packs.encode(bytes);
    Pockets copy;
    size_t offset=0;
    CHECK(copy.decode(bytes.data(),bytes.size(),offset) && offset==bytes.size());
    CHECK(copy.credits({})==till[Credits]);
    offset=0;
    CHECK(!copy.decode(bytes.data(),bytes.size()-1,offset));
    CHECK(!sold(Credits) && raidOnly(Credits) && !isSurfaceItem(Credits));
    Profile profile;
    CHECK(profile.stash.add(Credits,1) && !profile.valid());
    profile.stash={};
    profile.gear.set(0,Credits,false,0,500);
    CHECK(!profile.valid());
}
int drawers(Game &g) {
    const auto &sites=world(g.bits).sites;
    int trials=0,hits=0,multiple=0,largest=0,at=-1;
    for (int i=0;i<int(sites.size());++i) {
        const auto &site=sites[i];
        if (site.pool!=Pool::Cash) {
            if (site.pool!=Pool::Body) CHECK(!g.loot[i].bag[Credits]);
            continue;
        }
        if (!site.level && at<0) {
            g.a[0].pos=site;
            if (g.reachable(0,i)) at=i;
        }
        // One raid seed per test. Reopening and the current hot zone must
        // never change the rolls or combine their individual anchors.
        for (unsigned pass=0;pass<1200;++pass) {
            const uint32_t seed=pass*0x9e3779b9u;
            Loot stock{site},again{site};
            stockContainer(stock,seed,g.bits,i,1);
            stockContainer(again,seed,g.bits,i,3);
            auto &bag=stock.bag;
            CHECK(bag.arrange() && bag.validLayout() && again.bag.arrange());
            CHECK(bag[Credits]==again.bag[Credits]);
            int stacks=bag.stackCount(Credits);
            CHECK(stacks<=3 && stacks==again.bag.stackCount(Credits));
            for (int p=0;p<3;p++) if (bag.stackAt(p)==Credits)
                CHECK(bag.unitsAt(p)<=500 && bag.stacks[p]==again.bag.stacks[p]);
            ++trials;
            hits+=stacks>0;
            multiple+=stacks>1;
            largest=std::max(largest,bag[Credits]);
        }
    }
    CHECK(at>=0 && hits>.57*trials && hits<.69*trials);
    CHECK(multiple>.07*trials && multiple<.14*trials);
    if (trials>10000) CHECK(largest>500);
    std::cout<<districts[g.bits.district].name<<"  "<<hits<<" / "<<trials<<" paid, "
             <<multiple<<" multi-stack, highest drawer "<<largest<<" CR\n";
    return at;
}
Slot stack(int pos) { return {P::Store,Credits,uint32_t(pos+1)}; }
bool move(Game &g,int id,Slot from,Slot to,uint16_t amount=0) {
    return g.command(id,{A::Move,Credits,g.p[id].opened,from,to,0,amount});
}
void raid(int district) {
    auto game=std::make_unique<Game>(1986);
    Game &g=*game;
    CHECK(g.selectDistrict(district));
    for (int id:{0,1}) CHECK(g.command(id,{A::Deploy}));
    const int at=drawers(g);
    auto &box=g.loot[at];
    box.bag={};
    CHECK(box.bag.putStack(Credits,500,0) && box.bag.putStack(Credits,257,1));
    g.invocation={};
    auto &u=g.user[0];
    const int start=u.cash;
    for (int id:{0,1}) {
        g.a[id].pos=world(g.bits).sites[at];
        CHECK(g.command(id,{A::Inspect,at}));
        CHECK(!g.visibleBag(id)[Credits] && !move(g,id,stack(1),{P::Auto}));
    }
    Snapshot snap;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snap) && !snap.inspected[Credits]);
    finishSearch(g);
    CHECK(g.visibleBag(0)[Credits]==757 && !g.visibleBag(1)[Credits]);
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snap) && snap.inspected.unitsAt(1)==257);
    finishSearch(g,1);
    CHECK(!move(g,0,stack(0),{P::Auto},501));
    CHECK(move(g,0,stack(0),{P::Cell,readyCount},301));
    CHECK(box.bag.unitsAt(0)==199 && g.visibleBag(1).unitsAt(0)==199);
    CHECK(!move(g,1,stack(0),{P::Auto},301));
    CHECK(move(g,0,stack(0),{P::Auto}));
    CHECK(!move(g,1,stack(0),{P::Auto}));
    CHECK(g.p[0].gear.units(readyCount)==500);
    CHECK(g.command(0,{A::Close}) && g.command(0,{A::Inspect,at}));
    finishSearch(g);
    CHECK(g.visibleBag(0)[Credits]==257 && g.command(0,{A::Take,Credits}));
    CHECK(!box.bag[Credits] && !g.visibleBag(1)[Credits] && !g.command(1,{A::Take,Credits}));
    CHECK(u.cash==start && g.carried[0].credits(g.p[0].gear)==757);
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snap) && snap.player.gear.count(Credits)==757);
    g.settle(0,true);
    g.settle(0,true);
    CHECK(u.cash==start+757 && g.reports[0].credits==757 && u.valid());
    CHECK(!u.stash[Credits] && !u.packed.credits(u.gear));
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snap) && snap.report.credits==757);
    std::stringstream bytes;
    Profile loaded;
    CHECK(writeProfile(bytes,u) && readProfile(bytes,loaded) && loaded.cash==u.cash);
    Replication peer;
    CHECK(peer.refreshMarket(g,0) && receiveMarket(peer.market,g,0) && g.user[0].cash==start+757);
}
void recovery() {
    auto game=std::make_unique<Game>(42);
    Game &g=*game;
    CHECK(g.command(0,{A::Deploy}) && g.command(1,{A::Deploy}));
    auto &gear=g.p[0].gear;
    gear.set(0,Credits,false,0,256);
    gear.set(readyCount,Satchel);
    auto &bags=g.carried[0];
    auto root=Pockets::cellKey(readyCount),child=bags.allocate();
    bags.nodes.try_emplace(root,Satchel).first->second.set(0,Satchel,false,child);
    auto &inner=bags.nodes.try_emplace(child,Satchel).first->second;
    inner.set(1,Credits,false,0,0,500);
    inner.set(2,Salts);
    gear.packedKg=bags.weight();
    CHECK(bags.valid(gear) && bags.credits(gear)==756);
    // Losing the kit drops its actual stacks. No minted bonus on players.
    const int body=int(g.loot.size()),start=g.user[0].cash;
    g.a[1].pos=g.a[0].pos;
    g.settle(0,false);
    CHECK(g.user[0].cash==start && g.reports[0].credits==756);
    CHECK(g.loot[body].bag[Credits]==256 && g.loot[body].packs.credits({})==500);
    CHECK(g.command(1,{A::Inspect,body}));
    // Packing an unsearched bag must not reveal the hidden CR amount.
    CHECK(g.command(1,{A::Move,Courier,body,{P::Store,Courier},{P::Wear,Backpack}}));
    CHECK(g.p[1].gear.unsearched[Backpack-Rig] && !g.carried[1].credits(g.p[1].gear));
    const int bank=g.user[1].cash;
    g.settle(1,true);
    const auto &survivor=g.user[1];
    CHECK(survivor.valid() && survivor.cash==bank+500 && g.reports[1].credits==500);
    CHECK(survivor.stored.contains(Salts) && !survivor.stored.contains(Credits));
    CHECK(g.loot[body].bag[Credits]==256 && !g.loot[body].packs.contains(Credits));
}
void enemies() {
    auto game=std::make_unique<Game>(616);
    Game &g=*game;
    CHECK(g.command(0,{A::Deploy}));
    const Vec point=g.a[0].pos;
    for (int id:{clients,firstScav}) {
        for (bool paid:{false,true}) {
            while ((pocketCredits(g.raidSeed,g.bits,id,g.time)>0)!=paid) ++g.time;
            int cr=pocketCredits(g.raidSeed,g.bits,id,g.time);
            if (id==firstScav) {
                g.enterScav(0,point);
                CHECK(g.scavs[0].gear.count(Credits)==cr);
                // A rival can also keep a stack stolen during this raid.
                g.scavs[0].gear.set(3,Credits,false,0,490);
                cr+=490;
            } else {
                g.a[id].hp=65;
                g.a[id].faction=1;
                g.a[id].pos=point;
            }
            const auto n=g.loot.size();
            g.damage(id,10000,0);
            CHECK(g.loot.size()==n+1 && g.loot.back().bag[Credits]==cr);
            const auto &body=g.loot.back();
            CHECK(body.bag.validLayout());
            if (cr) CHECK(!body.known[0][body.bag.stackPos(Credits)]);
            g.damage(id,10000,0);
            CHECK(g.loot.size()==n+1);
            ++g.time;
        }
    }
    g.a[clients].faction=2;
    g.a[clients].hp=1;
    g.a[clients].look=0;
    g.damage(clients,10000,0);
    CHECK(!g.loot.back().bag[Credits]);
}
} // namespace

int main() {
    try {
        amounts();
        wideStacks();
        for (int district:mapSize::rotation) raid(district);
        recovery();
        enemies();
        std::cout<<"CR distribution, shared searches, extraction and recovered kit passed\n";
    } catch (const std::exception &e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
