#include "search-fixture.hpp"
#include "net.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace dc;
using P = Place;
using Op = Action;
#define CHECK(x) do {if (!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#x);} while(false)

constexpr Slot store{P::Store},equip{P::Equip},backpack{P::Wear,Backpack},groundBag{P::Ground};
Slot hold(int i=0) {return {P::Cell,readyCount+i};}
Slot copyOf(Item k, uint32_t n) {return {P::Store,k,n};}
Slot inStore(Item k,int i=-1,uint32_t n=0) {return {P::StoredBag,i,Pockets::storeKey(k,n)};}
Slot inCarry(int anchor,int i=-1) {return {P::CarriedBag,i,Pockets::cellKey(readyCount+anchor)};}
Slot below(const Pockets &p,Slot s,int i=-1) {
    const auto *grid = p.get(s.bag);
    CHECK(grid && isPack(grid->cells[s.index]));
    return {s.place,i,grid->children[s.index]};
}
bool move(Game &g,Item k,Slot from,Slot to,bool turn=false,int id=0) {
    int site = g.a[id].hp>0 ? g.p[id].opened : -1;
    Command c{Op::Move,k,site,from,to,uint8_t(turn)};
    bool preview = g.transfer(id,c,true);
    bool yes = g.command(id,c);
    CHECK(yes==preview && g.user[id].valid() && g.carried[id].valid(g.p[id].gear));
    if (site>=0) CHECK(g.loot[site].packs.valid(g.loot[site].bag));
    return yes;
}
string bytes(const Profile &p) {
    std::ostringstream out;
    CHECK(writeProfile(out,p));
    return out.str();
}
void restore(Profile &p) {
    auto data = bytes(p);
    std::istringstream in(data);
    Profile next;
    CHECK(readProfile(in,next) && data==bytes(next));
    p = std::move(next);
}
void recursiveBags() {
    Game g;
    auto &p = g.user[0];
    constexpr int layers=512;
    CHECK(p.stash.add(Satchel));
    auto dest = inStore(Satchel,0);
    for (int i=1;i<layers;i++) {
        CHECK(p.stash.add(Satchel));
        CHECK(move(g,Satchel,copyOf(Satchel,1),dest));
        dest = below(p.stored,dest,0);
    }
    CHECK(p.stash[Satchel]==1 && p.stored.nodes.size()==layers);
    CHECK(move(g,Stim,store,dest));
    auto saved = bytes(p);
    CHECK(saved.size()>2048);
    restore(p);
    CHECK(!move(g,Satchel,store,dest) && g.problem==Problem::Cycle);
    CHECK(!move(g,Satchel,inStore(Satchel,0),dest) && g.problem==Problem::Cycle);
    CHECK(!move(g,Satchel,store,inStore(Satchel)) && g.problem==Problem::Cycle);
    CHECK(!move(g,Satchel,store,hold()) && g.problem==Problem::Overweight);
    CHECK(bytes(p)==saved);
    for (size_t i=0;i<saved.size();i+=97) {
        std::istringstream shortFile(saved.substr(0,i));
        CHECK(!readProfile(shortFile,p));
        auto damaged=saved;
        damaged[i]^=64;
        std::istringstream corrupt(damaged);
        CHECK(!readProfile(corrupt,p));
    }
    CHECK(bytes(p)==saved && move(g,Stim,dest,store) && p.stash[Stim]==1);
    CHECK(move(g,Satchel,inStore(Satchel,0),store));
    CHECK(p.stash[Satchel]==2 && p.stored.nodes.size()==layers-1);
    CHECK(!p.stored.get(inStore(Satchel).bag));
    CHECK(p.stored.get(inStore(Satchel,0,1).bag));
    restore(p);
    // Large inventories use a counted sparse encoding. A byte cut must never
    // result in an apparently empty grid.
    Packet packet(Type::Market);
    packet.put(p.stored);
    packet.offset=1;
    Pockets out;
    CHECK(packet.size>2048 && packet.read(out) && out.valid(p.stash) && !packet.left());
    packet.offset=1; packet.size--;
    CHECK(!packet.read(out));
}
void independentCopies() {
    Game g;
    auto &u = g.user[0];
    u.stash.add(Survey,2);
    u.stash.add(Cable,2);
    u.stash.add(Motor);
    auto original = u.gear.weight();
    CHECK(move(g,Cable,store,inStore(Survey,3,0),true));
    CHECK(move(g,Motor,store,inStore(Survey,0,1)));
    CHECK(move(g,Salts,store,inStore(Survey,17,2)));
    CHECK(!move(g,Cable,store,inStore(Survey,3,0)));
    CHECK(!move(g,Cable,store,inStore(Survey,5,0)));
    CHECK(!move(g,Cable,store,inStore(Survey,0,9999)));
    CHECK(move(g,Cable,inStore(Survey,3),inStore(Survey,3),false));
    CHECK(!u.stored.get(inStore(Survey).bag)->turned(3));
    CHECK(!g.command(0,{Op::Sell,Survey}) && g.problem==Problem::Loaded);
    CHECK(!g.command(0,{Op::List,Survey,42}) && g.problem==Problem::Loaded);
    CHECK(move(g,Survey,copyOf(Survey,1),hold(0),true));
    CHECK(std::abs(u.gear.weight()-original-items[Survey].kg-items[Motor].kg)<.001f);
    CHECK(u.stored.get(inStore(Survey,0,1).bag)->cells[17]==Salts);
    CHECK(move(g,Survey,hold(),hold(2),true));
    CHECK(!u.packed.get(inCarry(0).bag) && u.packed.get(inCarry(2).bag)->cells[0]==Motor);
    CHECK(move(g,Motor,inCarry(2,0),store));
    CHECK(u.packed.empty() && u.gear.packedKg==0 && u.stash[Motor]==1);
    CHECK(g.command(0,{Op::Unload}) && u.stash[Survey]==3);
    CHECK(g.command(0,{Op::List,Survey,100}) && u.stash[Survey]==2 && u.valid());
    CHECK(move(g,Survey,copyOf(Survey,0),inStore(Survey,0,1)));
    CHECK(u.stash[Survey]==1 && u.stored.get(inStore(Survey).bag)->cells[17]==Salts);
    auto inner = below(u.stored,inStore(Survey,0),3);
    CHECK(move(g,Cable,inner,store) && u.stash[Cable]==2);
    CHECK(move(g,Survey,store,backpack));
    CHECK(u.gear.wear(Backpack)==Survey && u.gear.cells[readyCount]==Survey);
    CHECK(move(g,Survey,backpack,store) && u.gear.capacity()==0 && u.stash[Survey]==1);
    CHECK(u.stored.get(inStore(Survey).bag)->cells[17]==Salts);
    restore(u);
}
void multiplayer() {
    Game g;
    auto &u = g.user[0];
    u.stash.add(Satchel);
    CHECK(move(g,Satchel,store,inStore(Survey,0)));
    CHECK(move(g,Bandage,store,below(u.stored,inStore(Survey,0),0)));
    CHECK(move(g,Survey,store,hold(),true));
    float kg = u.gear.weight();
    restore(u);
    for (int i=0;i<2;++i) {
        CHECK(g.command(i,{Op::Deploy}));
        g.a[i].pos=sites[28];
        CHECK(g.command(i,{Op::Inspect,28}));
        finishSearch(g,i);
    }
    CHECK(!g.carried[0].empty() && u.packed.empty() && std::abs(kg-g.p[0].gear.weight())<.001f);
    CHECK(move(g,Survey,hold(),store));
    CHECK(g.loot[28].bag[Survey]==2 && g.carried[0].empty());
    CHECK(g.p[1].searchUntil && g.visiblePacks(1).empty());
    finishSearch(g,1);
    Snapshot s;
    auto wire = encodeSnapshot(g,1);
    CHECK(decodeSnapshot(wire,s));
    Game client;
    applySnapshot(s,client,1);
    CHECK(!client.loot[28].packs.empty());
    Slot child=below(client.loot[28].packs,inStore(Survey,0,1),0);
    CHECK(client.loot[28].packs.get(child.bag)->cells[0]==Bandage);
    CHECK(!g.command(0,{Op::Move,Bandage,27,child,hold()}));
    CHECK(move(g,Survey,copyOf(Survey,1),hold(0),true,1));
    CHECK(!move(g,Bandage,child,hold()));
    CHECK(decodeSnapshot(encodeSnapshot(g,1),s));
    CHECK(!s.carried.empty() && s.inspectedPacks.empty());
    CHECK(move(g,Survey,hold(),groundBag,false,1));
    int pile=int(g.loot.size())-1;
    CHECK(g.loot[pile].type==2 && g.loot[pile].packs.valid(g.loot[pile].bag));
    CHECK(g.command(0,{Op::Inspect,pile}));
    finishSearch(g,0);
    CHECK(move(g,Survey,store,hold(),true));
    CHECK(g.command(0,{Op::Abandon}));
    CHECK(g.loot.back().packs.valid(g.loot.back().bag) && !g.loot.back().packs.empty());
    CHECK(g.command(1,{Op::Inspect,int(g.loot.size())-1}));
    finishSearch(g,1);
    CHECK(move(g,Survey,store,hold(),true,1));
    g.settle(1,true);
    auto &v=g.user[1];
    CHECK(v.valid() && v.stash[Survey]==2 && v.packed.empty());
    restore(v);
    auto recovered=below(v.stored,inStore(Survey,0,1),0);
    CHECK(v.stored.get(recovered.bag)->cells[0]==Bandage);
    CHECK(v.stored.get(recovered.bag)->units(0)==3);
    CHECK(move(g,Bandage,recovered,store,false,1) && v.stash[Bandage]==6);
    CHECK(v.stash.stackCount(Bandage)==2 && v.stash.unitsAt(v.stash.anchor(Bandage))==4);
}
void contractsAndBadGrids() {
    Game g;
    auto &u=g.user[0];
    u.stash.add(Satchel);
    CHECK(move(g,Satchel,store,hold()));
    CHECK(g.command(0,{Op::Accept,0,0}) && g.command(0,{Op::Deploy}));
    g.a[0].pos=sites[0];
    CHECK(g.command(0,{Op::Inspect,0}));
    finishSearch(g,0);
    CHECK(move(g,Recording,store,inCarry(0,1)));
    CHECK(!move(g,Recording,inCarry(0,2),store));
    g.settle(0,true);
    CHECK((u.secured&1) && u.stash[Satchel]==1 && u.stored.empty() && u.valid());
    CHECK(g.command(0,{Op::Deliver,0,0}));
    Pockets bad;
    auto root=Pockets::storeKey(Satchel);
    uint32_t child=Pockets::childBase;
    auto &p=bad.nodes.try_emplace(root,Satchel).first->second;
    p.set(0,Satchel,false,child);
    CHECK(!bad.valid(u.stash));
    auto &c=bad.nodes.try_emplace(child,Satchel).first->second;
    CHECK(bad.valid(u.stash));
    c.set(0,Satchel,false,child);
    CHECK(!bad.valid(u.stash));
    c.set(0,None);
    p.set(2,Satchel,false,child);
    CHECK(!bad.valid(u.stash));
    p.set(2,None);
    p.set(1,Water);
    CHECK(!bad.valid(u.stash));
    p.set(1,None);
    c.set(5,Cable);
    CHECK(!bad.valid(u.stash));
    bad.nodes.erase(root);
    c.set(5,None);
    CHECK(!bad.valid(u.stash));
}
int main() {
    try {
        recursiveBags();
        independentCopies();
        multiplayer();
        contractsAndBadGrids();
        std::cout<<"512 layers, rotations, stack identity, mass, contracts, network, death and recovery passed\n";
    } catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
