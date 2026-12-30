#include "net.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace dc;
using Op=Action;
using P=Place;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#expr); } while (false)

namespace {
constexpr Item families[]{Lumen,Vesper,Kite};
void cycle(Item frame) {
    Game g;
    auto &u=g.user[0];
    auto &b=g.p[0];
    const int slot=fits(frame);
    const Item k=ammoFor(frame),foreign=k==KiteSpark?LumenShard:KiteSpark;
    const int load=stockLot(k);
    u.gear={};
    CHECK(u.stash.add(k,load));
    u.gear.active=slot;
    u.gear.arms[slot].frame=frame;
    u.gear.set(0,k,false,0,load+3);
    u.gear.set(1,foreign,false,0,maxStack(foreign));
    CHECK(u.valid());
    const int stock=u.stash[k];
    const float mass=u.gear.weight();
    CHECK(g.command(0,{Op::Deploy}));
    for(int i=clients;i<actors;i++) g.a[i].hp=0;
    CHECK(b.energy()==load && b.reserve()==3 && !g.command(0,{Op::Reload}));
    CHECK(std::abs(b.load()-mass)<.0001f);
    for(int i=0;i<load-1;i++) {
        b.cd=0;
        g.pulse(0);
        g.pulse(0); // still cooling down
        CHECK(b.energy()==load-i-1);
    }
    CHECK(g.command(0,{Op::Reload}) && b.reload>0);
    CHECK(!g.command(0,{Op::Move,k,-1,{P::Cell,0},{P::Ground}}));
    b.cd=0;
    g.pulse(0);
    CHECK(b.energy()==1 && b.reserve()==3);
    for(int i=0;i<125 && b.reload;i++) g.step();
    CHECK(!b.reload && b.energy()==4 && b.reserve()==0);
    CHECK(!g.command(0,{Op::Reload}) && g.problem==Problem::NoAmmo);
    CHECK(b.gear.count(foreign)==maxStack(foreign));
    CHECK(std::abs(mass-b.load()-(load-1)*items[k].kg)<.001f);
    g.settle(0,true);
    CHECK(u.valid() && u.stash[k]==stock);
    std::stringstream save;
    CHECK(writeProfile(save,u) && readProfile(save,u));
    // A raid transition and a save/load must never create spare energy.
    for(int i=4;i>=0;i--) {
        CHECK(g.command(0,{Op::Deploy}));
        CHECK(b.reserve()==0 && b.energy()==i);
        g.pulse(0);
        CHECK(b.energy()==std::max(0,i-1));
        g.settle(0,true);
        CHECK(u.valid() && u.stash[k]==stock);
    }
    CHECK(g.command(0,{Op::Move,k,-1,{P::Store},{P::Wear,slot},{},uint8_t(3)}));
    CHECK(u.gear.arms[slot].charge==3 && u.stash[k]==stock-3);
    CHECK(!g.command(0,{Op::Move,foreign,-1,{P::Cell,1},{P::Wear,slot}}));
    CHECK(g.command(0,{Op::Deploy}) && b.energy()==3);
    CHECK(g.command(0,{Op::Move,frame,-1,{P::Wear,slot},{P::Ground}}));
    auto &dropped=g.loot.back().bag;
    CHECK(dropped[frame]==1 && !dropped[k] && dropped.validLayout());
    CHECK(g.loot.back().packs.kitAt(Pockets::storeKey(frame)).charge==3);
    CHECK(b.opened<0 && g.command(0,{Op::Inspect,int(g.loot.size())-1}));
    CHECK(g.command(0,{Op::Move,frame,b.opened,{P::Store},{P::Equip}}));
    CHECK(b.energy()==3 && !b.reserve() && !dropped[frame] && g.loot.back().packs.empty());
    CHECK(dropped.add(k,2) && g.command(0,{Op::Move,k,b.opened,{P::Store},{P::Auto}}));
    CHECK(b.reserve()==2 && !dropped[k]);
    CHECK(!g.command(0,{Op::Move,k,b.opened,{P::Cell,0},{P::Wear,slot}}) && g.problem==Problem::UseReload);
    g.settle(0,false);
    CHECK(g.loot.back().bag[k]==2 && g.loot.back().bag[foreign]==maxStack(foreign));
    CHECK(g.loot.back().packs.kitAt(Pockets::storeKey(frame)).charge==3);
}
void stock() {
    int paired=0,loose=0;
    for(int area:dc::mapSize::rotation) {
        array<int,3> supply{};
        for(int seed=0;seed<96;seed++) {
            Game g(2401+seed);
            CHECK(g.selectDistrict(area));
            const auto &sites=world(g.bits).sites;
            for(int n=0;n<int(sites.size());n++) {
                auto &bag=g.loot[n].bag;
                CHECK(bag.validLayout());
                for (auto frame:families) {
                    Item k=ammoFor(frame);
                    if (sites[n].displayFrame() && bag[frame]) {
                        CHECK(bag[frame]==1 && bag.slots()==1);
                        if(n+1<int(sites.size()) && sites[n+1].pool==Pool::Rounds) {
                            const auto &carton=g.loot[n+1].bag;
                            CHECK(carton[k]>=2 && carton[k]<=6 && carton.slots()==carton[k]);
                        }
                    } else if (!sites[n].hidden() && bag[frame]) {
                        CHECK(bag[k]>=stockLot(k)/2);
                        ++paired;
                    }
                    if (bag[k]) {
                        ++supply[k-LumenShard];
                        if(!bag[frame]) ++loose;
                    }
                }
            }
            g.time=militiaStart;
            g.musterWatch();
            int guard=clients;
            while(guard<firstScav && (g.a[guard].faction!=1 || g.a[guard].hp<=0)) ++guard;
            CHECK(guard<firstScav);
            g.damage(guard,5000,0,Zone::Chest);
            auto &drop=g.loot.back().bag;
            CHECK(g.loot.size()==sites.size()+1 && drop.validLayout());
            Item fuel=KiteSpark;
            for (Item frame:frames) if (drop[frame]) fuel=ammoFor(frame);
            const auto &packs=g.loot.back().packs;
            int supplyLeft=drop[fuel];
            for(const auto &[id,grid]:packs.nodes)
                for(int cell:grid.cells)if(cell==fuel)++supplyLeft;
            CHECK(supplyLeft>0);
        }
        for(int n:supply) CHECK(n>=60);
    }
    std::cout<<paired<<" paired frames, "<<loose<<" separate ammo finds across 192 district seeds\n";
}
void wire() {
    Bag original{};
    for (int i=0;i<Count;i++) if (isStackable(i))
        CHECK(original.putStack(Item(i),maxStack(i)*2+1));
    CHECK(original.add(Hauler) && original.arrange());
    Packet m(Type::Market);
    m.put(original);
    Bag decoded{};
    m.offset=1;
    CHECK(m.read(decoded) && !m.left());
    CHECK(decoded==original && decoded.stacks==original.stacks && decoded.places==original.places);
    for(size_t end=1;end<m.size;end++) {
        Packet shortPacket(m.data.data(),end);
        shortPacket.offset=1;
        CHECK(!shortPacket.read(decoded) && decoded.stacks==original.stacks);
    }
    auto reject=[&](Item k,int units,int second) {
        Packet bad(Type::Market);
        bad.put(uint8_t(0));bad.put(uint16_t(2));
        bad.put(uint8_t(33));bad.put(uint16_t((Bandage<<8)|2));
        bad.put(uint8_t(second));bad.put(uint16_t((k<<8)|units));
        bad.offset=1;
        CHECK(!bad.read(decoded) && decoded.stacks==original.stacks);
    };
    reject(Water,3,34);reject(Amber,2,33);reject(LumenShard,25,110);
    reject(KiteSpark,0,56);reject(Torch,1,40);reject(None,1,186);
    Game g;
    auto &l=g.user[0].gear;
    auto before=l;
    CHECK(!g.command(0,{Op::Move,Water,-1,{P::Store},{P::Cell,0},0,255}));
    CHECK(l.cells==before.cells && l.extra==before.extra);
    l.extra[1]=255;
    CHECK(!g.command(0,{Op::Deploy}) && !g.user[0].valid());
}
} // namespace
int main() try {
    for(auto k:families) cycle(k);
    wire();stock();
    std::cout<<"Typed charges, dry deployments, packet quantities and loot pairing passed\n";
} catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
