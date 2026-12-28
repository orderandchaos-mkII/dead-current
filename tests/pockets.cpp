#include "equipped.hpp"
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
    equipWorkshopTest(g.user[0]);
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
    equipWorkshopTest(g.user[0]);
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
    equipWorkshopTest(g.user[1]);
    equipWorkshopTest(g.user[0]);
    auto &u = g.user[0];
    u.stash.add(Satchel);
    CHECK(move(g,Satchel,store,inStore(Survey,0)));
    CHECK(move(g,Bandage,store,below(u.stored,inStore(Survey,0),0)));
    CHECK(move(g,Survey,store,hold(),true));
    float kg = u.gear.weight();
    restore(u);
    // Put a second Survey in a searchable container, independent of the loot roll.
    g.loot[1].bag={};
    CHECK(g.loot[1].bag.add(Survey));
    for (int i=0;i<2;++i) {
        CHECK(g.command(i,{Op::Deploy}));
        g.a[i].pos=world(g.bits).sites[1];
        CHECK(g.command(i,{Op::Inspect,1}));
        finishSearch(g,i);
    }
    CHECK(!g.carried[0].empty() && u.packed.empty() && std::abs(kg-g.p[0].gear.weight())<.001f);
    CHECK(move(g,Survey,hold(),store));
    CHECK(g.loot[1].bag[Survey]==2 && g.carried[0].empty());
    CHECK(g.p[1].searchUntil && g.visiblePacks(1).empty());
    finishSearch(g,1);
    Snapshot s;
    auto wire = encodeSnapshot(g,1);
    CHECK(decodeSnapshot(wire,s));
    Game client;
    applySnapshot(s,client,1);
    CHECK(!client.loot[1].packs.empty());
    Slot child=below(client.loot[1].packs,inStore(Survey,0,1),0);
    CHECK(client.loot[1].packs.get(child.bag)->cells[0]==Bandage);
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
    CHECK(g.loot.back().packs.get(inStore(Courier).bag) && !g.loot.back().bag[Survey]);
    CHECK(move(g,Survey,inStore(Courier,0),hold(),true,1));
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
int bodyWithBags(Game &g) {
    for(int i=0;i<3;++i) {
        CHECK(g.command(i,{Op::Deploy}));
        g.a[i].pos=world(g.bits).sites[1];
    }
    int index=int(g.loot.size());
    g.loot.push_back({g.a[0].pos,1});
    auto &box=g.loot.back();
    for(Item k:{Survey,Webbing,Amber})CHECK(box.bag.add(k));
    CHECK(box.bag.arrange());
    for(auto &known:box.known)for(Item k:{Survey,Webbing})known.set(box.bag.anchor(k));
    auto &stock=box.packs;
    auto &pack=stock.nodes.try_emplace(inStore(Survey).bag,Survey).first->second;
    uint32_t child=stock.allocate();
    auto &inner=stock.nodes.try_emplace(child,Satchel).first->second;
    auto &rig=stock.nodes.try_emplace(inStore(Webbing).bag,Webbing).first->second;
    pack.set(0,Satchel,true,child);
    pack.set(5,Tape,false,0,0,3);
    pack.set(7,Shell,false,0,41);
    inner.set(0,Stim,false,0,0,2);
    rig.set(0,KiteSpark,false,0,0,19);
    rig.set(3,Salts);
    CHECK(stock.valid(box.bag));
    for(int i=0;i<3;++i)CHECK(g.command(i,{Op::Inspect,index}));
    return index;
}
void prioritiseSearch() {
    Game g;
    int n=bodyWithBags(g);
    const auto survey=inStore(Survey);
    auto &b=g.p[0];
    auto &u=g.p[1];
    auto &w=g.p[2];
    CHECK(g.command(2,{Op::Close}));
    CHECK(b.searchUntil && !b.searchPocket && !g.visibleBag(0)[Amber]);
    CHECK(g.visiblePacks(0).get(survey.bag)->partial);
    CHECK(g.command(0,{Op::Search,0,n}) && !b.searchUntil && b.searchPaused);
    g.time+=201;g.updateSearch(0);
    CHECK(b.searchPaused && !g.visibleBag(0)[Amber]);
    Snapshot s;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),s) && s.player.searchPaused);
    CHECK(s.inspectedPacks.nodes.size()==2 && s.inspectedPacks.get(survey.bag)->partial);
    CHECK(!move(g,Satchel,inStore(Survey,0),hold()));
    CHECK(!move(g,Tape,inStore(Survey,5),hold()));
    CHECK(!move(g,Stim,{P::StoredBag,0,Pockets::childBase},hold()));
    CHECK(g.command(0,{Op::Search,1,n,survey}) && b.searchUntil && b.searchPocket==survey.bag);
    g.time=b.searchUntil;g.updateSearch(0);
    CHECK(!g.visibleBag(0)[Amber] && b.xp[3]==1);
    auto child=below(g.visiblePacks(0),inStore(Survey,0),0);
    CHECK(g.visiblePacks(0).get(child.bag)->partial && !move(g,Stim,child,hold()));
    CHECK(g.command(0,{Op::Search,1,n,child}));
    g.time=b.searchUntil;g.updateSearch(0);
    CHECK(g.visiblePacks(0).get(child.bag)->units(0)==2);
    CHECK(!g.visibleBag(0)[Amber] && u.xp[3]==0 && w.xp[3]==0);
    CHECK(g.command(0,{Op::Search,0,n}));
    CHECK(g.command(0,{Op::Search,1,n}));
    CHECK(move(g,Stim,child,hold()) && b.gear.units(readyCount)==2);
    CHECK(!g.visiblePacks(1).get(child.bag));
    w.xp[3]=searchMastery;
    CHECK(g.command(2,{Op::Inspect,n}));
    g.time=std::max(g.time,int(w.searchUntil));g.updateSearch(2);
    CHECK(g.visibleBag(2)[Amber]==1);
    int seen=0;
    for(auto &[key,grid]:g.visiblePacks(2).nodes)
        for(auto k:grid.cells)seen+=k!=None;
    CHECK(seen==1 && w.searchUntil-g.time==searchTicks(searchMastery));
    finishSearch(g,0);
    CHECK(!b.searching() && b.xp[3]==7 && b.searchPocket==0);
}
void grabAndRun() {
    Game g;
    int n=bodyWithBags(g);
    auto &b=g.p[0];
    auto &sacks=g.carried[0];
    const auto key=inCarry(0).bag;
    const auto kg=b.gear.weight()+items[Survey].kg+
        items[Satchel].kg+3*items[Tape].kg+items[Shell].kg+2*items[Stim].kg;
    CHECK(move(g,Survey,store,hold(),true));
    CHECK(!g.loot[n].bag[Survey] && !g.visibleBag(1)[Survey]);
    CHECK(sacks.get(key) && sacks.get(key)->searchTag && !sacks.get(key)->used());
    CHECK(!move(g,Satchel,inCarry(0,0),hold(4)));
    CHECK(!move(g,Water,{P::Cell,2},inCarry(0,2)));
    CHECK(std::abs(b.gear.weight()-kg)<.0001f && b.gear.hiddenKg>0);
    Snapshot s;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
    CHECK(s.carried.get(key)->searchTag && s.carried.nodes.size()==1 && !s.carried.get(key)->used());
    CHECK(g.command(0,{Op::Close}) && g.command(0,{Op::Search,1,-1,inCarry(0)}));
    g.time=b.carryUntil;g.searchCarried(0);
    CHECK(sacks.get(key)->cells[0]==Satchel && b.carryUntil && b.xp[3]==1);
    const auto child=below(sacks,inCarry(0,0),0);
    CHECK(sacks.get(child.bag)->searchTag && !sacks.get(child.bag)->used());
    CHECK(g.command(0,{Op::Search,0,-1}) && !b.carryUntil);
    CHECK(g.command(0,{Op::Search,1,-1,child}));
    g.time=b.carryUntil;g.searchCarried(0);
    CHECK(!b.carryUntil && sacks.get(child.bag)->units(0)==2 && !sacks.get(child.bag)->searchTag);
    CHECK(std::abs(b.gear.weight()-kg)<.0001f);
    CHECK(move(g,Survey,hold(),groundBag));
    auto &drop=g.loot.back();
    CHECK(drop.packs.get(inStore(Survey).bag)->loss[7]==41);
    CHECK(drop.packs.get(inStore(Survey).bag)->units(5)==3);
    CHECK(!b.gear.hiddenKg && g.unseen[0].hidden.empty());
    CHECK(g.command(0,{Op::Inspect,int(g.loot.size())-1}));
    auto grid=g.visiblePacks(0).get(inStore(Survey).bag);
    CHECK(grid && grid->partial && grid->cells[0]==Satchel && grid->cells[5]==None);
    CHECK(move(g,Survey,store,backpack));
    CHECK(b.gear.unsearched[1] && b.gear.cells[readyCount]==Satchel && b.gear.cells[readyCount+5]==None);
    CHECK(g.command(0,{Op::Search,1,-1,backpack}));
    g.time=b.carryUntil;g.searchCarried(0);
    CHECK(b.gear.units(readyCount+5)==3 && b.gear.unsearched[1]);
    g.settle(0,true);
    auto &u=g.user[0];
    CHECK(u.valid() && !u.gear.hiddenKg && g.unseen[0].hidden.empty());
    CHECK(u.stored.lossAt(Pockets::storeKey(Shell,u.stash[Shell]-1))==41);
    restore(u);
    CHECK(move(g,Webbing,store,{P::Wear,Rig},false,1));
    auto &second=g.p[1];
    CHECK(second.gear.unsearched[0] && second.gear.ready(KiteSpark)==0);
    CHECK(g.command(1,{Op::Abandon}));
    CHECK(g.loot.back().packs.get(inStore(Webbing).bag)->units(0)==19);
}
void contractsAndBadGrids() {
    Game g;
    CHECK(g.selectDistrict(jobs[0].district));
    auto &u=g.user[0];
    const auto satchels=u.stash[Satchel];
    CHECK(move(g,Satchel,store,hold()));
    CHECK(g.command(0,{Op::Accept,0,0}) && g.command(0,{Op::Deploy}));
    const auto &site=world(g.bits).sites[jobs[0].site];
    g.a[0].pos=site;
    g.a[0].deck=site.standY()-elevation(site,g.bits);
    CHECK(g.command(0,{Op::Inspect,jobs[0].site}));
    finishSearch(g,0);
    CHECK(move(g,jobs[0].item,store,inCarry(0,1),true));
    CHECK(!move(g,jobs[0].item,inCarry(0,2),store));
    g.settle(0,true);
    CHECK((u.secured&1) && u.stash[Satchel]==satchels && u.stored.empty() && u.valid());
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
void bodySearch() {
    Game g;
    equipWorkshopTest(g.user[0]);
    equipWorkshopTest(g.user[1]);
    g.user[1].gear.worn[Head-Head]=Shell;
    g.user[1].gear.worn[Body-Head]=Weave;
    g.user[1].gear.worn[Rig-Head]=Webbing;
    g.user[1].gear.worn[Backpack-Head]=Courier;
    g.user[1].gear.set(pocketCount,Salts);
    g.user[1].gear.set(readyCount,Bandage);
    const Item gun=g.user[1].gear.arms[Sling].frame;
    CHECK(isFrame(gun));
    CHECK(g.command(0,{Op::Deploy}) && g.command(1,{Op::Deploy}));
    g.a[1].pos=g.a[0].pos;
    CHECK(g.command(1,{Op::Abandon}));
    const int raiderBody=int(g.loot.size())-1;
    CHECK(g.loot[raiderBody].type==1);
    CHECK(g.loot[raiderBody].bag[Shell] && g.loot[raiderBody].bag[Weave]);
    CHECK(g.loot[raiderBody].bag[Webbing] && g.loot[raiderBody].bag[Courier] && g.loot[raiderBody].bag[gun]);
    CHECK(g.command(0,{Op::Inspect,raiderBody}));
    CHECK(g.p[0].searching());
    // Worn equipment is visible on the body. The personal items inside
    // the rig and backpack stay hidden until the search discovers them.
    CHECK(g.visibleBag(0)[Shell] && g.visibleBag(0)[Weave] && g.visibleBag(0)[gun]);
    CHECK(g.visiblePacks(0).get(inStore(Webbing).bag)->cells[0]==None);
    CHECK(g.visiblePacks(0).get(inStore(Courier).bag)->cells[0]==None);
    Snapshot s;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
    CHECK(s.inspected[Shell] && s.inspected[Weave] && s.inspected[gun]);
    CHECK(s.inspectedPacks.get(inStore(Webbing).bag)->cells[0]==None);
    CHECK(s.inspectedPacks.get(inStore(Courier).bag)->cells[0]==None);
    g.time=g.p[0].searchUntil;
    g.updateSearch(0);
    CHECK(g.visibleBag(0).slots()>0 && g.p[0].searching());
    finishSearch(g,0);
    CHECK(!g.p[0].searching());
    CHECK(g.visibleBag(0)[Shell]==1 && g.visibleBag(0)[Weave]==1);
    CHECK(g.visibleBag(0)[Webbing]==1 && g.visibleBag(0)[Courier]==1 && g.visibleBag(0)[gun]==1);
    CHECK(g.visiblePacks(0).get(inStore(Webbing).bag)->cells[0]==Salts);
    CHECK(g.visiblePacks(0).get(inStore(Courier).bag)->cells[0]==Bandage);
    CHECK(g.command(0,{Op::Close}));

    // A militia helmet is visible immediately. Supplies remain hidden.
    g.time=std::max(g.time,militiaStart);
    g.musterWatch();
    int militia=-1;
    for (int i=clients;i<actors;++i) if (g.a[i].hp>0 && g.a[i].faction==1) {militia=i;break;}
    CHECK(militia>=0);
    const size_t before=g.loot.size();
    g.damage(militia,500,0);
    CHECK(g.loot.size()==before+1 && g.loot.back().type==1);
    const int militiaBody=int(before);
    CHECK(g.loot[militiaBody].bag[Shell]>0);
    g.a[0].pos=g.loot[militiaBody].pos;
    CHECK(g.command(0,{Op::Inspect,militiaBody}));
    CHECK(g.p[0].searching());
    CHECK(g.visibleBag(0)[Shell]);
    CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
    CHECK(s.inspected[Shell]);
    for(int k=0;k<Count;k++) if(!isGear(k))
        CHECK(!g.visibleBag(0)[k] && !s.inspected[k]);
    finishSearch(g,0);
    CHECK(!g.p[0].searching() && g.visibleBag(0)[Shell]>0);
    CHECK(g.command(0,{Op::Close}));

    // Player-dropped ground bags remain immediately visible to the dropper.
    CHECK(g.p[0].gear.wear(Backpack)==Courier);
    CHECK(move(g,Courier,backpack,groundBag));
    const int dropped=int(g.loot.size())-1;
    CHECK(g.loot[dropped].type==2);
    CHECK(g.command(0,{Op::Inspect,dropped}));
    CHECK(!g.p[0].searching() && g.visibleBag(0)[Courier]==1);
}
int main() {
    try {
        recursiveBags();
        independentCopies();
        multiplayer();
        prioritiseSearch();
        grabAndRun();
        contractsAndBadGrids();
        bodySearch();
        std::cout<<"512 layers, rotations, stack identity, mass, contracts, network, death and recovery passed\n";
    } catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
