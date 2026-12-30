#include "return-fixture.hpp"
#include "equipped.hpp"
#include "search-fixture.hpp"
#include "app.hpp"
#include "undertide-fx.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <limits>
#include <zlib.h>

using namespace dc;
using Op = Action;
using Z = Place;
#define REQUIRE(expr) do { if (!(expr)) throw std::runtime_error(string(__func__) + " " + std::to_string(__LINE__) + " " + #expr); } while (false)
constexpr Slot store{Z::Store}, autoPack{Z::Auto}, equip{Z::Equip}, groundBag{Z::Ground};
Slot worn(int n) { return {Z::Wear,n}; }
Slot cell(int n) { return {Z::Cell,n}; }
Slot socket(int n) { return {Z::Mount,n}; }
bool move(Game &g, Item k, Slot source, Slot target, bool turn = false, int id = 0) {
    int context=g.a[id].hp>0 ? g.p[id].opened : -1;
    return g.command(id,{Op::Move,k,context,source,target,uint8_t(turn)});
}
static string save(const Profile &u) {
    std::ostringstream out(std::ios::binary);
    REQUIRE(writeProfile(out,u));
    return out.str();
}
static void catalogue() {
    // The catalogue has outgrown a single store. Exercise dense mixed
    // layouts and a full second set of specimens, including IDs > 127.
    Bag stash{},research{};
    int stock=0, samples=0;
    for (int i=0; i<Count; i++) {
        Item k=Item(i);
        auto size=footprint(k), turn=footprint(k,true);
        REQUIRE(size.w>0 && size.h>0 && size.w==turn.h && size.h==turn.w);
        REQUIRE(items[i].kg>0 && *items[i].name && *items[i].desc);
        const int units=isStackable(k) || k==Cable ? 3 : 1;
        REQUIRE(((specimen(k)||component(k)||roomKey(k))?research:stash).add(k,units));
        ((specimen(k)||component(k)||roomKey(k))?samples:stock)+=units;
    }
    REQUIRE(stash.arrange() && stash.validLayout() && stash.rows()<=storeRows && stash.slots()==stock);
    REQUIRE(research.arrange() && research.validLayout() && research.rows()<=storeRows && research.slots()==samples);
    for(int i=0;i<Count;i++){
        Item k = Item(i);
        const auto &bag=(specimen(k)||component(k)||roomKey(k))?research:stash;
        REQUIRE(bag.places[k]);
        auto size=footprint(k,bag.turned(k));
        for(int y=0;y<size.h;y++)
            for(int x=0;x<size.w;x++)
                REQUIRE(bag.owner(bag.anchor(k)+x+y*storeWidth)==i);
    }
    REQUIRE(!stash.place(Lumen,storeSize-1,false));
    REQUIRE(!stash.place(Motor,stash.anchor(Recording),false));
    REQUIRE(!stash.place(Torch,-1,true));
    REQUIRE(stash.place(Cable,storeSize-1-storeWidth,true));
    REQUIRE(stash.owner(storeSize-1)==Cable);
    REQUIRE(stash.take(Cable) && stash.turned(Cable));
    REQUIRE(stash.take(Cable) && stash.take(Cable) && !stash.places[Cable]);
}
static void pocketItems() {
    Game g;
    auto &u=g.user[0];
    auto &l=u.gear;
    u.stash={};
    l={};
    for (int k=0;k<Count;++k) {
        const Item item=Item(k);
        const bool single=footprint(item).area()==1;
        for (int i=0;i<pocketCount;++i) {
            REQUIRE(l.accepts(i,item)==single);
            REQUIRE(l.fitsAt(i,item,false)==single && l.fitsAt(i,item,true)==single);
        }
        if (!single || raidOnly(item)) continue;
        REQUIRE(u.stash.add(item,maxStack(item)));
        REQUIRE(move(g,item,store,cell(0)) && l.units(0)==maxStack(item) && u.valid());
        REQUIRE(move(g,item,cell(0),store) && u.stash[item]==maxStack(item));
        u.stash={};
    }
    // No bag or rig. A manual drop and a quick transfer can both use a
    // pocket, but storing an item never grants it a quick-use action.
    REQUIRE(u.stash.add(Prism) && u.stash.add(Tape,2) && u.stash.add(Cable));
    REQUIRE(move(g,Prism,store,cell(0)));
    REQUIRE(!g.command(0,{Op::Bind,Prism,0,cell(0)}));
    REQUIRE(!move(g,Cable,store,cell(1)) && !move(g,Cable,store,cell(1),true));
    REQUIRE(move(g,Tape,store,autoPack) && l.cells[1]==Tape && l.units(1)==2);
    REQUIRE(u.stash.add(Satchel) && move(g,Satchel,store,equip));
    REQUIRE(u.stash.add(Tape,4) && move(g,Tape,store,autoPack));
    REQUIRE(l.units(1)==4 && l.cells[readyCount]==Tape && l.units(readyCount)==2);
    REQUIRE(u.stash.add(Recording) && move(g,Recording,store,autoPack));
    REQUIRE(l.cells[readyCount+1]==Recording && l.cells[2]==None);
    for (int i=2;i<6;++i) l.set(readyCount+i,Amber);
    REQUIRE(u.stash.add(Torch) && !move(g,Torch,store,worn(Backpack)));
    REQUIRE(move(g,Torch,store,autoPack) && l.cells[2]==Torch);
    REQUIRE(u.stash.add(Circuit,2) && !move(g,Circuit,store,worn(Backpack)));
    REQUIRE(move(g,Circuit,store,autoPack) && l.cells[3]==Circuit && l.units(3)==2);
    REQUIRE(l.cargo()==6 && u.valid());
    auto data=save(u);
    std::istringstream input(data);
    Profile restored;
    REQUIRE(readProfile(input,restored) && data==save(restored));
    REQUIRE(g.command(0,{Op::Deploy}));
    // Picking a loose mod back up in the field also uses the open pocket
    // when every cargo square is occupied.
    REQUIRE(move(g,Prism,cell(0),groundBag));
    REQUIRE(g.command(0,{Op::Inspect,int(g.loot.size())-1}));
    finishSearch(g);
    REQUIRE(g.command(0,{Op::Take,Prism}) && g.p[0].gear.cells[0]==Prism);
    Snapshot snapshot;
    REQUIRE(decodeSnapshot(encodeSnapshot(g,0),snapshot));
    Game copy;
    applySnapshot(snapshot,copy,0);
    const auto &remote=copy.p[0].gear;
    REQUIRE(remote.cells[0]==Prism && remote.units(1)==4 && remote.cells[2]==Torch && remote.units(3)==2);
    g.settle(0,true);
    REQUIRE(l.cells[0]==Prism && l.units(1)==4 && l.cells[2]==Torch && l.units(3)==2);
    REQUIRE(!l.cargo() && u.stash[Recording]==1 && u.stash[Tape]==2 && u.valid());
}
static void backpacks() {
    Game g;
    equipWorkshopTest(g.user[0]);
    Profile &u=g.user[0];
    u.stash.add(Circuit,26);
    auto placeCircuit=[&](int i) {
        return g.command(0,{Op::Move,Circuit,-1,store,cell(readyCount+i),0,1});
    };
    REQUIRE(move(g,Courier,worn(Backpack),store));
    REQUIRE(!move(g,Circuit,store,autoPack) && g.problem==Problem::NeedPack);
    REQUIRE(move(g,Stim,store,autoPack));
    REQUIRE(u.gear.ready(Stim)==1);
    REQUIRE(move(g,Courier,store,equip));
    for(int i=0;i<12;i++) REQUIRE(placeCircuit(i));
    REQUIRE(u.gear.cargo()==12 && !move(g,Circuit,store,cell(readyCount+12)));
    REQUIRE(move(g,Survey,store,equip) && u.stash[Courier]==1);
    for(int i=0;i<6;i++) REQUIRE(placeCircuit(u.gear.cargo()));
    string full=save(u);
    REQUIRE(!move(g,Courier,store,equip) && g.problem==Problem::TooSmall && full==save(u));
    // Stowing the entire bag now keeps its own grid. Re-equipping it must
    // restore all eighteen cargo items, even when their cells are identical.
    REQUIRE(move(g,Survey,worn(Backpack),store));
    REQUIRE(!u.gear.capacity() && u.stash[Circuit]==8);
    auto stored = u.stored.get(Pockets::storeKey(Survey));
    REQUIRE(stored && stored->used()==18 && u.valid());
    REQUIRE(move(g,Survey,store,equip));
    REQUIRE(u.gear.cargo()==18 && u.gear.count(Circuit)==18 && u.stored.empty());
    u.stash.add(Hauler);
    REQUIRE(move(g,Hauler,store,equip));
    for(int i=0;i<6;i++) REQUIRE(placeCircuit(u.gear.cargo()));
    REQUIRE(u.gear.valid() && u.gear.cargo()==24);
    REQUIRE(g.command(0,{Op::Unload}) && u.stash[Circuit]==26 && !u.gear.cargo());
    REQUIRE(placeCircuit(maxCargo-1));
    REQUIRE(move(g,Courier,store,equip));
    REQUIRE(u.gear.count(Circuit)==1 && u.gear.cells[readyCount]==Circuit && u.gear.valid());
}
static void rotation() {
    Game g;
    equipWorkshopTest(g.user[0]);
    auto &u=g.user[0];
    u.stash[Cable]=3;
    u.stash[BlackBox]=1;
    u.stash.arrange();
    REQUIRE(move(g,Cable,store,{Z::Store,100},true));
    REQUIRE(u.stash.owner(108)==Cable);
    REQUIRE(!move(g,Cable,store,cell(readyCount+5)));
    REQUIRE(move(g,Cable,store,cell(readyCount+5),true));
    REQUIRE(u.gear.owner(readyCount+11)==readyCount+5 && u.gear.cargo()==2);
    REQUIRE(!move(g,Cable,cell(readyCount+5),cell(readyCount+5)));
    REQUIRE(move(g,Cable,cell(readyCount+5),cell(readyCount+3)));
    REQUIRE(move(g,Cable,cell(readyCount+3),cell(readyCount+3),true));
    REQUIRE(!move(g,BlackBox,store,cell(readyCount+1)));
    REQUIRE(move(g,BlackBox,store,cell(readyCount)));
    REQUIRE(u.gear.cargo()==8 && u.gear.valid());
    REQUIRE(!move(g,BlackBox,cell(readyCount),cell(readyCount),true));
    REQUIRE(!move(g,Trauma,store,cell(0)));
    REQUIRE(move(g,Trauma,store,cell(7)));
    REQUIRE(u.gear.owner(8)==7 && u.gear.ready(Trauma)==1);
    REQUIRE(!move(g,Trauma,cell(7),cell(7),true));
    REQUIRE(!move(g,Cell,cell(4),cell(8)));
}
static void packChanges() {
    Game g;
    equipWorkshopTest(g.user[0]);
    auto &u=g.user[0];
    auto &l=u.gear;
    u.stash.add(Carapace);
    u.stash.add(Hauler);
    u.stash.add(Tape,7);
    REQUIRE(u.stash.arrange());
    // Both vests fit in the two-row Courier, but only sideways.
    REQUIRE(move(g,Weave,store,equip));
    REQUIRE(move(g,Carapace,store,cell(readyCount),true));
    REQUIRE(move(g,Carapace,cell(readyCount),equip));
    REQUIRE(l.wear(Body)==Carapace && l.cells[readyCount]==Weave && l.turned(readyCount));
    REQUIRE(move(g,Carapace,worn(Body),store));
    REQUIRE(move(g,Weave,cell(readyCount),store));
    REQUIRE(move(g,Hauler,store,equip));
    for (int i=0;i<packWidth;i++)
        REQUIRE(g.command(0,{Op::Move,Tape,-1,store,cell(readyCount+i),0,1}));
    REQUIRE(move(g,Tape,store,cell(readyCount+8)));
    REQUIRE(move(g,Weave,store,cell(readyCount+6)));
    REQUIRE(move(g,Carapace,store,cell(readyCount+9)));
    // The first vest could be relocated onto the second vest's anchor, but
    // seven tape cells leave insufficient space for both in the smaller bag.
    string before=save(u);
    REQUIRE(!move(g,Survey,store,equip) && g.problem==Problem::TooSmall);
    REQUIRE(before==save(u));
    REQUIRE(move(g,Tape,cell(readyCount+8),store));
    REQUIRE(move(g,Survey,store,equip));
    REQUIRE(l.cargo()==18 && l.count(Weave)==1 && l.count(Carapace)==1 && l.count(Tape)==6);
    REQUIRE(l.turned(readyCount+6) && l.turned(readyCount+9) && u.valid());
}
static void issueWeight() {
    Game g;
    auto &u=g.user[0];
    auto &l=u.gear;
    u.stash={};
    l={};
    l.arms[Sling]=l.arms[Back]={Keel,{Horizon,Drum,Surge,Gyro,Torch,Walnut,Post,Cradle,Lance,WellMag}};
    l.arms[Holster]={Kite,{None,None,None,None,Torch}};
    l.worn={Visor,Carapace,Webbing,None};
    l.helmetMod=NightGlass;
    l.armourMod=Liner;
    for(int i=0;i<8;++i) l.set(i,Ration,false,0,maxStack(Ration));
    l.set(8,Flare);
    REQUIRE(u.valid() && l.weight()+items[Satchel].kg>maxLoad);
    string before=save(u);
    REQUIRE(!u.canIssue(Satchel) && !g.command(0,{Op::Issue,Satchel}));
    REQUIRE(before==save(u));
    REQUIRE(move(g,Ration,cell(4),store));
    REQUIRE(g.command(0,{Op::Issue,Satchel}) && u.valid());
}
static void limitAndFallback() {
    Game g;
    equipWorkshopTest(g.user[0]);
    auto &u=g.user[0];
    REQUIRE(u.stash.add(Motor,6) && u.stash.add(Hauler));
    REQUIRE(move(g,Hauler,store,equip));
    REQUIRE(move(g,Vesper,store,equip));
    REQUIRE(move(g,Carapace,store,equip)==false);
    REQUIRE(move(g,Weave,store,equip));
    for(int i=0;i<6;i++) REQUIRE(move(g,Motor,store,autoPack));
    REQUIRE(u.gear.weight()>56 && u.gear.valid());
    REQUIRE(u.stash.add(Carapace));
    REQUIRE(move(g,Carapace,store,equip));
    REQUIRE(!move(g,Shell,store,equip) && g.problem==Problem::Overweight && u.stash[Shell]==1);
    REQUIRE(g.command(0,{Op::Deploy}));
    REQUIRE(g.command(0,{Op::Abandon}));
    REQUIRE(u.gear.contents().slots()==0);
    REQUIRE(g.loot.back().bag[Carapace] && !g.loot.back().bag[Motor]);
    auto hauler=g.loot.back().packs.get(Pockets::storeKey(Hauler));
    REQUIRE(hauler && std::count(hauler->cells.begin(),hauler->cells.end(),Motor)==6);
    u.stash={};
    REQUIRE(g.command(0,{Op::Issue,Kite}));
    REQUIRE(g.command(0,{Op::Issue,Satchel}));
    REQUIRE(!g.command(0,{Op::Issue,Kite}));
    REQUIRE(!g.command(0,{Op::Issue,Satchel}));
    REQUIRE(u.gear.active==Holster && u.gear.capacity()==6);
    REQUIRE(move(g,Kite,worn(Holster),store));
    REQUIRE(!g.command(0,{Op::Sell,Kite}) && !g.command(0,{Op::List,Kite,1}));
}
static void attachments() {
    Game g;
    equipWorkshopTest(g.user[0]);
    auto &u=g.user[0];
    REQUIRE(!u.stash[NightGlass] && u.stash.add(NightGlass));
    REQUIRE(!move(g,NightGlass,store,equip));
    REQUIRE(move(g,Shell,store,equip));
    REQUIRE(move(g,Torch,store,worn(Head)));
    REQUIRE(u.gear.helmetMod==Torch && u.gear.condition(Head)==100 && !u.gear.condition(Body));
    REQUIRE(move(g,Shell,worn(Head),cell(readyCount)));
    REQUIRE(u.gear.helmetMod==None && u.gear.count(Torch)==1 && u.gear.cargo()==5);
    REQUIRE(move(g,Shell,cell(readyCount),worn(Head)));
    REQUIRE(move(g,Weave,store,equip) && move(g,Liner,store,worn(Body)));
    REQUIRE(u.gear.condition(Head)==100 && u.gear.condition(Body)==100);
    REQUIRE(!move(g,Flux,store,worn(Head)));
    REQUIRE(move(g,NightGlass,store,equip));
    REQUIRE(move(g,Flux,store,worn(Sling)));
    REQUIRE(g.command(0,{Op::Deploy}));
    auto &b=g.p[0];
    REQUIRE(b.gear.helmetMod==NightGlass);
    REQUIRE(g.command(0,{Op::Light,1}) && g.command(0,{Op::Light,0}));
    REQUIRE(b.vision && b.torch && (g.a[0].look&8));
    REQUIRE(!move(g,Flux,socket(mount(Sling,1)),autoPack) && g.problem==Problem::Workbench);
    REQUIRE(b.kit().has(Flux));
    REQUIRE(move(g,NightGlass,socket(headMount),autoPack));
    REQUIRE(!b.vision && !g.command(0,{Op::Light,1}));
    REQUIRE(move(g,Torch,socket(mount(Sling,4)),worn(Head)));
    REQUIRE(b.gear.helmetMod==Torch && b.torch);
    REQUIRE(move(g,Torch,socket(headMount),autoPack));
    REQUIRE(!b.torch && !g.command(0,{Op::Light}));
    g.damage(0,50,6);
    REQUIRE(g.a[0].hp==maxHealth-38); // Chest + insert only. Helmet has no contribution.
    REQUIRE(b.gear.condition(Head)==100 && b.gear.condition(Body)<100);
    REQUIRE(move(g,Weave,worn(Body),groundBag));
    REQUIRE(g.loot.back().bag[Liner] && g.loot.back().bag[Weave] && b.gear.condition(Head)==100 && !b.gear.condition(Body));
    REQUIRE(b.opened<0 && g.command(0,{Op::Inspect,int(g.loot.size())-1}));
    REQUIRE(move(g,Weave,store,equip));
    REQUIRE(move(g,Liner,store,worn(Body)));
    const auto before=b.gear.cells;
    REQUIRE(g.command(0,{Op::Abandon}));
    const auto &body=g.loot.back();
    REQUIRE(!body.bag[Flux] && !body.bag[Torch] && !body.bag[NightGlass]);
    const auto *pack=body.packs.get(Pockets::storeKey(Courier));
    REQUIRE(pack && std::equal(before.begin()+readyCount,before.begin()+readyCount+pack->capacity(),pack->cells.begin()));
    REQUIRE(std::count(pack->cells.begin(),pack->cells.end(),Torch)==2);
    REQUIRE(std::count(pack->cells.begin(),pack->cells.end(),NightGlass)==1);
    REQUIRE(body.packs.kitAt(Pockets::storeKey(Lumen)).has(Flux));
}
static void armSlots() {
    Game g;
    equipWorkshopTest(g.user[0]);
    auto &u=g.user[0];
    REQUIRE(u.stash.add(Lumen));
    REQUIRE(move(g,Kite,store,equip) && move(g,Vesper,store,equip));
    REQUIRE(!move(g,Lumen,store,equip) && move(g,Lumen,store,autoPack));
    REQUIRE(u.gear.cells[readyCount]==Lumen && move(g,Lumen,cell(readyCount),store));
    REQUIRE(!move(g,Lumen,store,cell(pocketCount)));
    REQUIRE(!move(g,Lumen,store,worn(Holster)));
    REQUIRE(!move(g,Flux,store,worn(Holster)));
    REQUIRE(move(g,Torch,store,worn(Holster)));
    REQUIRE(move(g,Flux,store,worn(Back)));
    REQUIRE(g.command(0,{Op::Deploy}));
    auto &b=g.p[0];
    REQUIRE(b.kit().frame==Lumen && b.energy()==12);
    g.pulse(0);
    REQUIRE(b.energy()==11);
    REQUIRE(g.command(0,{Op::Select,Back}) && b.kit().frame==Vesper && b.energy()==18);
    REQUIRE(!g.command(0,{Op::Light}));
    REQUIRE(g.command(0,{Op::Select,Holster}) && b.kit().frame==Kite && b.energy()==8);
    REQUIRE(g.command(0,{Op::Light}) && b.torch);
    REQUIRE(g.command(0,{Op::Select,Sling}) && b.energy()==11);
    REQUIRE(move(g,Lumen,worn(Sling),worn(Back)));
    REQUIRE(b.gear.active==Back && b.kit().frame==Lumen && b.energy()==11 && b.kit().has(Prism));
    REQUIRE(g.command(0,{Op::Reload}));
    REQUIRE(!g.command(0,{Op::Select,Sling}) && !move(g,Lumen,worn(Back),groundBag));
    for(int i=0;i<100;i++) g.step();
    REQUIRE(b.energy()==12 && b.reserve()==11);
    REQUIRE(move(g,Lumen,worn(Back),groundBag));
    const auto &drop=g.loot.back();
    auto build=drop.packs.kitAt(Pockets::storeKey(Lumen));
    REQUIRE(drop.bag[Lumen] && !drop.bag[Prism] && !drop.bag[Torch] && !drop.bag[LumenShard]);
    REQUIRE(build.has(Prism) && build.has(Torch) && build.charge==12);
    REQUIRE(b.gear.count(LumenShard)==11 && b.gear.active==Sling && !b.torch);
    REQUIRE(b.opened<0 && g.command(0,{Op::Inspect,int(g.loot.size())-1}));
    REQUIRE(g.command(0,{Op::Take,Lumen}));
    REQUIRE(b.gear.arms[Back].charge==12 && b.gear.arms[Back].parts==build.parts);
    REQUIRE(b.gear.count(LumenShard)==11 && drop.packs.empty() && !drop.bag.slots());
}
static void supplies() {
    Game g;
    equipWorkshopTest(g.user[0]);
    auto &u=g.user[0];
    REQUIRE(move(g,Trauma,store,cell(readyCount)));
    REQUIRE(!g.command(0,{Op::Bind,Trauma,2,cell(readyCount)}));
    REQUIRE(move(g,Trauma,cell(readyCount),cell(7)));
    REQUIRE(g.command(0,{Op::Bind,Trauma,2,cell(7)}));
    REQUIRE(g.command(0,{Op::Bind,Water,1,cell(2)}));
    REQUIRE(!g.command(0,{Op::Bind,Patch,2,cell(-1)}));
    REQUIRE(g.command(0,{Op::Deploy}));
    auto &b=g.p[0];
    REQUIRE(!g.command(0,{Op::Quick,0}) && b.gear.ready(Bandage)==1);
    REQUIRE(g.command(0,{Op::Quick,1}) && b.water==100);
    REQUIRE(!g.command(0,{Op::Quick,1}));
    g.damage(0,42,6);
    REQUIRE(b.health.worst()==Bleed::Light && b.health.clock[1]==120);
    for(int j=0;j<120;j++) g.step();
    REQUIRE(g.a[0].hp==maxHealth-43);
    REQUIRE(g.command(0,{Op::Quick,0}) && !b.health.bleeding() && g.a[0].hp==maxHealth-31);
    REQUIRE(g.command(0,{Op::Quick,2}) && g.a[0].hp==maxHealth-1 && b.gear.owner(8)==-1);
    REQUIRE(!g.command(0,{Op::Quick,2}));
    b.gear.set(readyCount,Bandage);
    g.damage(0,18,6);
    REQUIRE(!g.command(0,{Op::Quick,0}) && b.gear.count(Bandage)==1);
    REQUIRE(g.command(0,{Op::Use,Bandage,0,cell(readyCount)}) && g.a[0].hp==maxHealth-7);
    b.stam=1; b.water=30;
    b.gear.set(7,Stim);
    b.gear.set(8,Salts);
    REQUIRE(g.command(0,{Op::Use,Stim}) && b.stam==56);
    REQUIRE(g.command(0,{Op::Use,Salts}) && b.stam==81 && b.water==55);
    g.settle(0,true);
    REQUIRE(u.gear.quick[2]==Trauma && u.gear.quick[1]==Water && !u.gear.count(Bandage));
}
static void nightRaid() {
    Game g;
    equipWorkshopTest(g.user[0]);
    g.night=true;
    REQUIRE(g.command(0,{Op::Deploy}));
    auto &b=g.p[0];
    REQUIRE(!g.lit(0));
    REQUIRE(g.command(0,{Op::Light}) && g.lit(0));
    REQUIRE(g.command(0,{Op::Light}) && !g.lit(0));
    REQUIRE(g.command(0,{Op::Quick,5}) && g.lit(0));
    REQUIRE(g.beacons[0].kind==Glowstick && g.beacons[0].until==7200);
    REQUIRE(g.command(0,{Op::Quick,6}) && g.beacons[1].kind==Flare);
    g.time=2699;
    Snapshot s;
    REQUIRE(decodeSnapshot(encodeSnapshot(g,0),s) && s.night && s.beacons[1].until==2700);
    g.time=2700;
    REQUIRE(decodeSnapshot(encodeSnapshot(g,0),s) && s.beacons[1].kind==None);
    g.time=7200;
    REQUIRE(!g.lit(0));
    g.a[0].pos={-4,59};
    g.a[0].yaw=0;
    b.gear.set(5,Flare);
    REQUIRE(g.command(0,{Op::Use,Flare}) && g.beacons[0].pos.z>57);
    for (auto &light:g.beacons) light={g.a[0].pos,g.time+500,Glowstick};
    b.gear.set(6,Glowstick);
    REQUIRE(!g.command(0,{Op::Use,Glowstick}) && b.gear.count(Glowstick)==1);
    g.reset();
    REQUIRE(g.night && !g.beacons[0].until);
}
static void sharedLoot() {
    Game g;
    for(int id=0;id<2;id++){
        REQUIRE(g.command(id,{Op::Deploy}));
        g.a[id].pos=sites[28];
        REQUIRE(g.command(id,{Op::Inspect,28}));
        finishSearch(g,id);
    }
    REQUIRE(move(g,Survey,store,equip));
    REQUIRE(!move(g,Survey,store,equip,false,1));
    REQUIRE(g.p[0].gear.capacity()==18 && g.loot[28].bag[Courier]==1);
    REQUIRE(move(g,Cable,store,cell(readyCount+2),true));
    Snapshot net;
    auto encoded=encodeSnapshot(g,0);
    REQUIRE(encoded.size<1100 && decodeSnapshot(encoded,net));
    Game copy;
    applySnapshot(net,copy,0);
    REQUIRE(copy.p[0].gear.turned(readyCount+2) && copy.p[0].gear.owner(readyCount+8)==readyCount+2);
    REQUIRE(copy.loot[28].bag.places==g.loot[28].bag.places && copy.loot[28].bag[Courier]);
    REQUIRE(!g.command(0,{Op::Move,Torch,0,store,equip}));
    g.a[0].pos=sites[0];
    REQUIRE(!move(g,Torch,store,equip));
    REQUIRE(!move(g,Cable,cell(readyCount+2),store));
    REQUIRE(!g.command(0,{Op::Take,Courier}));
    REQUIRE(g.command(0,{Op::Close}));
    REQUIRE(move(g,Cable,cell(readyCount+2),groundBag));
    REQUIRE(g.p[0].opened<0 && !g.command(0,{Op::Take,Cable}));
    REQUIRE(g.command(0,{Op::Inspect,int(g.loot.size())-1}));
    int bag=g.p[0].opened;
    REQUIRE(bag>=int(sites.size()) && g.loot[bag].bag[Cable]);
    REQUIRE(g.command(0,{Op::Take,Cable}));
    REQUIRE(!g.command(0,{Op::Take,Cable}));
    g.settle(0,true);
    REQUIRE(g.user[0].stash[Cable]==1 && g.user[0].gear.capacity()==18);
    REQUIRE(g.user[0].gear.cargo()==0 && g.p[0].recovered==1);
}
static void delayedLoot() {
    for (bool extracted : {false,true}) {
        Game g;
        auto &u=g.user[0];
        REQUIRE(u.stash.place(Water,storeSize-1,false));
        REQUIRE(g.command(0,{Op::Deploy}));
        g.a[0].pos=world(g.bits).sites[28];
        REQUIRE(g.command(0,{Op::Inspect,28}));
        finishSearch(g,0);
        REQUIRE(!g.command(0,{Op::Sort,0,-1}));
        REQUIRE(g.command(0,{Op::Sort,0,28}));
        g.settle(0,extracted);
        string before=save(u);
        Command request{Op::Move,Water,28,store,autoPack};
        REQUIRE(!g.transfer(0,request,true));
        REQUIRE(!g.command(0,request) && g.problem==Problem::OutOfReach);
        REQUIRE(!g.command(0,{Op::Sort,0,28}) && g.problem==Problem::OutOfReach);
        REQUIRE(before==save(u));
        REQUIRE(g.command(0,{Op::Sort,0,-1}) && u.stash.anchor(Water)!=storeSize-1);
    }
}
static void corpseBudget() {
    Game g;
    REQUIRE(g.command(1,{Op::Deploy}));
    REQUIRE(g.placeVisitor(operatorSlot,Visitor::Operator,exchanges[g.bits.district][0].pos));
    REQUIRE(g.a[operatorSlot].named());
    REQUIRE(g.placeVisitor(BagWake::slot,Visitor::Porter,world(g.bits).sites[1]));
    REQUIRE(g.command(0,{Op::Deploy}) && g.command(0,{Op::Abandon}));
    size_t first=g.loot.size();
    REQUIRE(g.command(0,{Op::Deploy}) && g.command(0,{Op::Abandon}));
    REQUIRE(g.loot.size()==first);
    g.user[0].stash={};
    for (int i=0;i<lootLimit;i++) {
        REQUIRE(g.command(0,{Op::Issue,Satchel}));
        if (!g.command(0,{Op::Deploy})) break;
        REQUIRE(g.command(0,{Op::Abandon}) && g.loot.back().bag[Satchel]==1);
    }
    REQUIRE(g.problem==Problem::Limit && g.user[0].gear.wear(Backpack)==Satchel);
    REQUIRE(g.loot.size()+actors-clients+1==g.lootCeiling());
    for (int i=clients;i<actors;i++) g.damage(i,5000,1);
    REQUIRE(g.loot.size()==lootLimit-1);
    g.a[1].pos=g.loot.back().pos;
    REQUIRE(g.command(1,{Op::Inspect,lootLimit-2}));
    finishSearch(g,1);
    Snapshot s;
    REQUIRE(decodeSnapshot(encodeSnapshot(g,1),s) && s.inspected.slots()>0);
    REQUIRE(g.command(1,{Op::Abandon}) && g.loot.size()==lootLimit);
    REQUIRE(decodeSnapshot(encodeSnapshot(g,1),s) && s.count==lootLimit);
    REQUIRE(g.command(0,{Op::Deploy}) && g.loot.size()==world(g.bits).sites.size());
}
static void chosenLoot() {
    Game g;
    REQUIRE(g.command(0,{Op::Accept,0,0}));
    REQUIRE(g.command(0,{Op::Deploy}));
    auto &b=g.p[0];
    for(int i=0; i<11;i++) b.gear.set(readyCount+i,Tape);
    g.a[0].pos=sites[0];
    REQUIRE(g.command(0,{Op::Inspect,0}));
    auto &bag=g.loot[0].bag;
    bag={};
    bag[Recording]=bag[Motor]=bag[Circuit]=1;
    bag.arrange();
    finishSearch(g);
    REQUIRE(g.command(0,{Op::Take,Recording}));
    REQUIRE(b.gear.count(Recording)==1 && b.gear.cargo()==12 && bag[Motor] && bag[Circuit]);
    REQUIRE(!g.command(0,{Op::Take,Circuit}));
    // A contract pickup is no longer a guaranteed summon.
    REQUIRE(g.haunt.choirAt<0);
    g.settle(0,true);
    REQUIRE(g.command(0,{Op::Deliver,0,0}));
    REQUIRE(g.user[0].stash[Credits]==340 && g.user[0].stash[Tape]==11);
}
static void profiles() {
    Game g;
    equipWorkshopTest(g.user[0]);
    auto &u=g.user[0];
    u.stash[Cable]=2;
    u.stash[NightGlass]=1;
    u.stash.arrange();
    REQUIRE(move(g,Cable,store,cell(readyCount+1),true));
    REQUIRE(move(g,Cable,store,{Z::Store,140},true));
    REQUIRE(move(g,Shell,store,equip) && move(g,NightGlass,store,equip));
    REQUIRE(g.command(0,{Op::Bind,Bandage,6,cell(0)}));
    string bytes=save(u);
    Profile loaded;
    std::istringstream src(bytes);
    REQUIRE(readProfile(src,loaded));
    REQUIRE(save(loaded)==bytes && loaded.gear.helmetMod==NightGlass);
    REQUIRE(loaded.gear.turned(readyCount+1) && loaded.gear.quick[6]==Bandage);
    for(size_t i=0;i<bytes.size();i++){
        std::istringstream cut(bytes.substr(0,i));
        REQUIRE(!readProfile(cut,loaded) && save(loaded)==bytes);
        string damaged=bytes;
        damaged[i]^=1;
        std::istringstream bad(damaged);
        REQUIRE(!readProfile(bad,loaded) && save(loaded)==bytes);
    }
}
static void freshProfile() {
    App app(1986);
    const auto dir=std::filesystem::current_path()/
        ("runner-"+std::to_string(std::random_device{}()));
    REQUIRE(std::filesystem::create_directory(dir));
    const auto file=(dir/"profile.bin").string();
    const auto preferences=(dir/"preferences.ini").string();
    std::ofstream(preferences)<<"effects=61\n";
    auto read=[&](const string &name) {
        std::ifstream stream(name,std::ios::binary);
        return string(std::istreambuf_iterator<char>(stream),{});
    };
    auto &p=app.user();
    REQUIRE(p.stash.add(Credits,9900));
    p.runs=112;
    p.accepted=3;
    p.stash.add(Amber,10);
    auto old=save(p);
    old.replace(0,4,"TEST"); // a different development revision
    std::ofstream(file,std::ios::binary)<<old;
    app.loadProfile(file);
    const auto fresh=save(Profile{});
    REQUIRE(read(file)==fresh && save(p)==fresh);
    REQUIRE(p.stash[Credits]==200 && !p.runs && !p.accepted && p.stash[Amber]==0);
    REQUIRE(app.dispatch({Op::Buy,LumenShard,2}));
    REQUIRE(p.stash[Credits]==164 && p.stash[LumenShard]==36);
    auto bought=save(p);
    p={};
    app.loadProfile(file);
    REQUIRE(save(p)==bought && read(file)==bought);

    // Exercise the actual disk checkpoints, including the interval where kit
    // belongs to a live raid and can't be restored by quitting the process.
    auto disk=[&] {
        Profile q;
        std::ifstream in(file,std::ios::binary);
        REQUIRE(readProfile(in,q) && q.valid());
        return q;
    };
    auto &g=app.game;
    REQUIRE(p.stash.add(Survey));
    auto inner=Slot{Z::CarriedBag,0,Pockets::cellKey(readyCount)};
    REQUIRE(app.dispatch({Op::Accept,0,jobs[0].vendor}));
    REQUIRE(app.dispatch({Op::Move,Survey,-1,store,cell(readyCount),1}));
    REQUIRE(app.dispatch({Op::Move,LumenShard,-1,store,inner,0,7}));
    auto prepared=disk();
    REQUIRE(prepared.packed.get(inner.bag) && prepared.packed.get(inner.bag)->units(0)==7);
    REQUIRE(prepared.stash[LumenShard]==29);
    REQUIRE(app.dispatch({Op::Deploy}));
    app.update(0);
    REQUIRE(app.alive && app.page==Raid && app.pack().energy()==12);
    auto inFlight=disk();
    REQUIRE(inFlight.runs==1 && inFlight.accepted==1 && inFlight.stash[LumenShard]==29);
    REQUIRE(!inFlight.gear.contents().slots() && inFlight.packed.empty() && !inFlight.stash[Survey]);
    for(int id=clients;id<actors;id++) g.a[id].hp=0;
    app.me().pos=world(g.bits).sites[jobs[0].site];
    REQUIRE(app.dispatch({Op::Inspect,jobs[0].site}));
    finishSearch(app.game);
    REQUIRE(app.dispatch({Op::Move,Recording,jobs[0].site,store,{Z::CarriedBag,1,inner.bag}}));
    auto &site=g.loot[jobs[0].site];
    REQUIRE(site.bag.putStack(LumenShard,9,storeSize-1));
    REQUIRE(app.dispatch({Op::Move,LumenShard,jobs[0].site,
        {Z::Store,LumenShard,storeSize},inner,0,5}));
    REQUIRE(site.bag.unitsAt(storeSize-1)==4 && g.carried[0].get(inner.bag)->units(0)==12);
    app.save();
    REQUIRE(app.pack().xp[3]>inFlight.xp[3]);
    inFlight.xp[3]=app.pack().xp[3];
    REQUIRE(read(file)==save(inFlight));
    for(int i=0;i<4;i++) if(app.pack().exits&(1<<i)) app.me().pos=returnTest::approach(world(g.bits).exits[i],g.bits);
    for(int i=0;i<245 && app.alive;i++) app.update(tick);
    returnTest::cross(g);
    app.update(tick);
    REQUIRE(!app.alive && app.page==Debrief && app.pack().result==1);
    REQUIRE(g.reports[0].outcome==End::Extracted);
    SDL_Event leaveReport{};
    leaveReport.type=SDL_EVENT_KEY_DOWN;
    leaveReport.key.scancode=SDL_SCANCODE_RETURN;
    app.event(leaveReport);
    REQUIRE(app.page==Base);
    REQUIRE(disk().secured==1 && !disk().accepted && save(disk())==save(p));
    p={};
    app.loadProfile(file);
    auto returned=p.stored.get(Pockets::storeKey(Survey));
    REQUIRE(returned && returned->units(0)==12 && returned->cells[0]==LumenShard && !returned->units(1));
    REQUIRE(p.stash[LumenShard]==29 && p.gear.count(LumenShard)==24 && p.gear.arms[Sling].charge==12);
    REQUIRE(app.dispatch({Op::Deliver,0,jobs[0].vendor}));
    REQUIRE(!app.dispatch({Op::Deliver,0,jobs[0].vendor}));
    REQUIRE(disk().done==1 && disk().stash[Credits]==304);
    REQUIRE(app.dispatch({Op::Deploy}));
    app.update(0);
    REQUIRE(app.dispatch({Op::Abandon}));
    app.update(0);
    REQUIRE(!app.alive && disk().runs==2 && disk().done==1 && disk().stash[Credits]==304);
    auto afterLoss=disk();
    auto safe=afterLoss.stored.get(Pockets::storeKey(Survey));
    REQUIRE(!afterLoss.gear.contents().slots() && safe && safe->units(0)==12);
    REQUIRE(afterLoss.stash[LumenShard]==29 && save(p)==read(file));
    for(bool skip:{false,true}) {
        // The bag and stash are already settled before the display plays.
        // A solo death stops the game clock. The view has its own clock.
        app.event(leaveReport);
        REQUIRE(app.dispatch({Op::Deploy}));
        // A delayed presentation frame cannot mask a new spawn or swallow input.
        app.v.descent=30;
        app.v.gripAtDeath=11;
        REQUIRE(!app.v.finalBite(g,0));
        app.update(0);
        REQUIRE(app.alive && app.page==Raid && app.v.descent<0 && app.v.gripAtDeath==0);
        auto &h=g.haunt;
        h.captive=0;
        REQUIRE(!app.v.liveBite(g,0));
        h.breachAt=g.time;h.leapAt=Haunting::commit;h.captive=0;
        h.breach=app.me().pos;h.aimZ=420;
        g.time+=h.leapAt+Haunting::bite+11;
        REQUIRE(h.inMouth(0,g.time) && app.v.liveBite(g,0));
        const int started=g.reports[0].started;
        g.reports[0].started=g.time;
        REQUIRE(!app.v.liveBite(g,0));
        g.reports[0].started=started;
        g.damage(0,2000,tideSource,Zone::Chest,Impact::Standard,Harm::Lash);
        app.update(tick);
        REQUIRE(!app.alive && app.page==Debrief && app.v.descent==0 && app.v.finalBite(g,0));
        REQUIRE(g.reports[0].outcome==End::Consumed && disk().gear.contents().slots()==0);
        REQUIRE(save(p)==read(file) && app.v.gripAtDeath==11);
        const int death=g.time;
        app.event(leaveReport);
        REQUIRE(app.page==Debrief && app.v.descent==0);
        if(skip) {
            auto esc=leaveReport;esc.key.scancode=SDL_SCANCODE_ESCAPE;
            app.event(esc);
        } else {
            for(int i=1;i<Haunting::swallow;++i)app.update(tick);
            REQUIRE(app.v.descent>=Haunting::swallow-1 && g.time==death);
            app.update(tick);
        }
        REQUIRE(app.page==Debrief && app.v.descent<0 && !app.v.gripAtDeath && g.time==death);
    }

    REQUIRE(read(preferences)=="effects=61\n");
    REQUIRE(!std::filesystem::exists(file+".tmp"));
    std::filesystem::remove(file);
    std::filesystem::remove(preferences);
    std::filesystem::remove(dir);
}
struct Controls {
    App &app;
    void key(SDL_Scancode k, SDL_Keymod mod=SDL_KMOD_NONE, bool down=true) {
        SDL_Event e{};
        e.type=down?SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP;
        e.key.scancode=k;
        e.key.mod=mod;
        app.event(e);
    }
    void point(Bounds b, uint32_t action=SDL_EVENT_MOUSE_MOTION, uint8_t button=SDL_BUTTON_LEFT,int clicks=1) {
        SDL_Event e{};
        e.type=action;
        float x=b.x+b.w/2, y=b.y+b.h/2;
        if (action==SDL_EVENT_MOUSE_MOTION) {e.motion.x=x;e.motion.y=y;}
        else {e.button.x=x;e.button.y=y;e.button.button=button;e.button.clicks=clicks;}
        app.event(e);
    }
    void twice(Bounds b) {
        click(b);
        point(b,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_BUTTON_LEFT,2);
        point(b,SDL_EVENT_MOUSE_BUTTON_UP,SDL_BUTTON_LEFT,2);
    }
    void click(Bounds b,SDL_Keymod mods=SDL_KMOD_NONE){
        if(mods) key(SDL_SCANCODE_LCTRL,mods);
        point(b,SDL_EVENT_MOUSE_BUTTON_DOWN);
        point(b,SDL_EVENT_MOUSE_BUTTON_UP);
        if(mods)key(SDL_SCANCODE_LCTRL,SDL_KMOD_NONE,false);
    }
    void drag(Bounds from, Bounds to, bool rotate=false) {
        point(from,SDL_EVENT_MOUSE_BUTTON_DOWN);
        if (rotate) key(SDL_SCANCODE_R);
        point(to);
        REQUIRE(app.inv.dragging);
        point(to,SDL_EVENT_MOUSE_BUTTON_UP);
        REQUIRE(!app.inv.dragging);
    }
};
static void papers(){
    for(int area=0;area<districtCount;area++) {
        std::bitset<128> seen;
        for(int seed=1;seed<=30;seed++) {
            Game g(seed);
            REQUIRE(g.selectDistrict(area));
            const auto &sites=world(g.bits).sites;
            int total=0,found=-1;
            Item note=None;
            for(int i=0;i<int(sites.size());++i) {
                for(int k=RelaySlip;k<=FerrySlip;++k) {
                    if(!g.loot[i].bag[k])continue;
                    REQUIRE((k>=ChapelSlip)==bool(area) && g.loot[i].bag[k]==1);
                    REQUIRE(!sites[i].hidden() && !sites[i].loose() && !sites[i].weapon());
                    REQUIRE(g.loot[i].bag.validLayout());
                    const int bit=1<<(k-(area?ChapelSlip:RelaySlip));
                    REQUIRE(!(total&bit));
                    total|=bit;
                    if(i<128)seen.set(i);
                    if(k==(area?FerrySlip:RailSlip)){found=i;note=Item(k);}
                }
            }
            REQUIRE(total==15 && found>=0);
            if(seed!=1)continue;
            g.invocation.remaining=0;
            REQUIRE(g.command(0,{Op::Deploy}));
            g.a[0].pos=sites[found];
            REQUIRE(g.command(0,{Op::Inspect,found}));
            REQUIRE(!g.visibleBag(0)[note] && !g.command(0,{Op::Take,note}));
            finishSearch(g);
            REQUIRE(g.visibleBag(0)[note] && g.command(0,{Op::Take,note}));
            g.settle(0,true);
            REQUIRE(g.user[0].stash[note]==1);
            std::istringstream bytes(save(g.user[0]));
            Profile u;
            REQUIRE(readProfile(bytes,u) && u.stash[note]==1);
        }
        REQUIRE(seen.count()>4);
    }
    App app(1986);
    auto &u=app.user();
    auto &g=app.game;
    REQUIRE(u.stash.add(Survey));
    for(int k=RelaySlip;k<=FerrySlip;++k)REQUIRE(!u.stash[k] && !u.canIssue(Item(k)));
    REQUIRE(!g.command(0,{Op::Issue,RailSlip}));
    for(int i=0;i<jobCount;i++) {
        const Item slip=enclosure[i];
        REQUIRE(g.command(0,{Op::Accept,i,jobs[i].vendor}));
        REQUIRE(u.stash[slip]==1 && !g.command(0,{Op::Issue,slip}));
    }
    Controls controls{app};
    app.show(Pack);
    InventoryLayout l(app.ui.w);
    auto read=[&](Bounds b,Item k) {
        controls.twice(b);
        REQUIRE(app.inv.reading==k && !app.click && app.inv.held==None);
        controls.key(SDL_SCANCODE_M);
        REQUIRE(app.inv.reading==k);
        controls.key(SDL_SCANCODE_ESCAPE);
        REQUIRE(app.page==Pack && app.inv.reading==None);
    };
    auto old=save(u);
    auto at=u.stash.anchor(RelaySlip);
    app.scroll=std::max(0,at/storeWidth-2);
    read(l.storage(at,app.scroll),RelaySlip);
    REQUIRE(old==save(u));
    REQUIRE(move(g,RelaySlip,store,autoPack));
    int n=int(std::find(u.gear.cells.begin(),u.gear.cells.end(),RelaySlip)-u.gear.cells.begin());
    REQUIRE(n<cellCount);
    read(l.carried(n),RelaySlip);
    REQUIRE(!u.canIssue(RelaySlip));
    REQUIRE(move(g,RelaySlip,cell(n),{Z::StoredBag,0,Pockets::storeKey(Survey)}));
    app.openBag({Z::Store,Survey});
    read(l.pocket(0),RelaySlip);
    REQUIRE(!app.bagTrail.empty() && !u.canIssue(RelaySlip));
    app.popBag(true);
    REQUIRE(move(g,RelaySlip,{Z::StoredBag,0,Pockets::storeKey(Survey)},store));
    REQUIRE(u.stash.take(RelaySlip) && g.command(0,{Op::Issue,RelaySlip}));
    REQUIRE(!g.command(0,{Op::Sell,RelaySlip}) && !g.command(0,{Op::List,RelaySlip,1}));
    Game full;
    auto &profile=full.user[0];
    profile.stash={};
    REQUIRE(profile.stash.add(RailSlip,storeSize));
    REQUIRE(full.command(0,{Op::Accept,0,0}) && profile.canIssue(RelaySlip));
    REQUIRE(!full.command(0,{Op::Issue,RelaySlip}));
    REQUIRE(profile.stash.take(RailSlip) && full.command(0,{Op::Issue,RelaySlip}));
}
static auto artRoot() {
    return std::filesystem::path(__FILE__).parent_path().parent_path()/"assets";
}
static void pointAt(App &app,V3 target) {
    Renderer &r=app.scene;
    const auto &a=app.me();
    const Vec q=a.view();
    const V3 eye{q.x,a.eye(app.game.bits),q.z};
    auto line=V3::unit(target-eye);
    app.v.yaw=std::atan2(line.x,-line.z);
    app.v.pitch=std::asin(line.y);
    if(!r.width) {
        r.width=960; r.height=540;
        r.finds.read((artRoot()/"finds.bin.gz").string());
    }
    r.data.clear();
    r.lootFocus.begin(app.game,eye,line);
    r.drawLoot(app.game,q,app.v,1.47f);
    r.drawFallen(q);
    r.blockOccluded();
}
static void faceBag(App &app,int i) {
    auto &s=world(app.game.bits).sites[i];
    app.me().pos=s+Vec{0,1.13f};
    pointAt(app,{s.x,s.sy+.127f,s.z});
}
// Open a full-sized moving rift against every door in both districts.
// Refit using the same patch at both limits and while each leaf retracts.
static void portalLimits(Renderer &r,int area) {
    WorldState bits{0,uint8_t(area)};
    const auto &district=world(bits);
    int passages=0,triangles=0;
    auto verify=[&](Vec p,float t,bool near,bool returning){
        r.data.clear();
        tide::rift(r,p,elevation(p,bits),t,near,&bits,returning);
        const auto &cut=r.breachSurface(p,bits);
        REQUIRE(r.data.size()%3==0);
        int faceCount=0;
        for(size_t j=0;j<r.data.size();j+=3) {
            auto &v=r.data[j];auto &w=r.data[j+1];auto &u=r.data[j+2];
            for(auto q:{v.p,w.p,u.p})REQUIRE(std::isfinite(q.x+q.y+q.z));
            if(v.material!=53)continue;
            ++faceCount;
            for(auto q:{v.p,w.p,u.p,(v.p+w.p+u.p)*(1/3.f)}) {
                Vec site{q.x,q.z};
                REQUIRE(!blocked(site,bits,.003f));
                if(std::abs(q.y-cut.height(site))>=.09f)
                    std::cerr<<"rift "<<p.x<<","<<p.z<<" @ "<<t<<" -> "<<q.x<<","<<q.z<<" gap "<<q.y-cut.height(site)<<" terrain "<<elevation(site,bits)<<" surface "<<cut.height(site)<<"\n";
                REQUIRE(std::abs(q.y-cut.height(site))<.09f);
            }
        }
        REQUIRE(faceCount>16);
        triangles+=faceCount;
    };
    for(int i=0;i<int(district.doors.size());++i) {
        const auto &gate=district.doors[i];
        const auto &hall=district.rooms[gate.room];
        const Vec d{0,hall.z<gate.z?1.f:-1.f};
        Vec p=gate-d*1.18f;
        bits.doors=0;bits.position(i,0);
        const float shut=r.breachSurface(p,bits).limit(d);
        REQUIRE(shut<1.22f);
        verify(p,2.89f,true,false);
        bits.reverse(i);bits.position(i,WorldState::travel/2);
        verify(p,2.59f,false,true);
        bits.position(i,0);
        const float clear=r.breachSurface(p,bits).limit(d);
        if(clear>shut+.7f)++passages;
        verify(p,3.01f,true,false);
    }
    REQUIRE(passages>=8);
    // Sample unconstrained hills, lowland banks, and obstructions.
    int slopes=0;
    for(int i=0;i<200 && slopes<15;++i) {
        Vec p{-78.f+(i*37)%154,-79.f+(i*51)%157};
        if(blocked(p,bits,Haunting::body) ||
           std::abs(elevation(p+Vec{2,0},bits)-elevation(p,bits))<.25f)continue;
        verify(p,2.83f,true,false);
        ++slopes;
    }
    REQUIRE(slopes>=10);
    std::cout<<"District "<<area<<" door openings "<<passages<<", slopes "<<slopes
             <<", "<<triangles<<" fitted triangles\n";
    r.data.clear();
}
static void quickDrop() {
    App app(4186);auto &g=app.game;
    Controls keys{app};
    REQUIRE(move(g,Shell,store,cell(readyCount)));
    REQUIRE(g.command(0,{Op::Deploy}));
    app.alive=true;app.show(Raid);
    const auto count=g.loot.size();
    keys.key(SDL_SCANCODE_C);
    keys.key(SDL_SCANCODE_Z);
    REQUIRE(app.me().pose==1 && app.dropTap>0);
    keys.key(SDL_SCANCODE_TAB);
    REQUIRE(!app.dropTap && app.page==Pack);
    keys.key(SDL_SCANCODE_TAB);
    keys.key(SDL_SCANCODE_Z);
    app.update(.107f);
    keys.key(SDL_SCANCODE_Z);
    REQUIRE(!app.dropTap && app.me().pose==1 && !app.pack().gear.capacity());
    REQUIRE(g.loot.size()==count+1 && g.loot.back().bag[Courier]);
    auto held=g.loot.back().packs.get(Pockets::storeKey(Courier));
    REQUIRE(held && held->cells[0]==Shell);
    REQUIRE(g.command(0,{Op::Inspect,int(count)}) && move(g,Courier,store,equip));
    REQUIRE(app.pack().gear.cells[readyCount]==Shell && !app.pack().gear.hiddenKg);
    keys.key(SDL_SCANCODE_Z);
    for(int i=0;i<4;++i)app.update(.07f);
    REQUIRE(app.me().pose==2 && app.pack().gear.wear(Backpack)==Courier);
}
static void cursorLoot(){
    App app(1986);
    Controls input{app};
    auto &g=app.game;
    auto &r=app.scene;
    for(int area=0;area<districtCount;area++) {
        if(area) {g.settle(0,true); g.reset();}
        REQUIRE(g.selectDistrict(area) && g.command(0,{Op::Deploy}));
        app.alive=true;app.show(Raid);
        auto &sites=world(g.bits).sites;
        // The courier knot next to the cover is scenery. The actual lid
        // gets a ray test, even on a steeply pitched verge.
        auto file=gzopen((artRoot()/(area?"silt.bin.gz":"kestrel.bin.gz")).string().c_str(),"rb");
        float head[2]{};
        REQUIRE(file && gzread(file,head,8)==8);
        r.batches.resize(int(head[0]));
        vector<uint8_t> vertices(int(head[1])*16);
        int bytes=int(r.batches.size()*sizeof(Batch));
        REQUIRE(gzread(file,r.batches.data(),bytes)==bytes);
        REQUIRE(gzread(file,vertices.data(),int(vertices.size()))==int(vertices.size()));
        REQUIRE(gzclose(file)==Z_OK);
        r.readLids(area,vertices);
        r.buildCover(vertices,area);
        auto mem=r.coverData.order.capacity()*sizeof(uint32_t)+r.cover.size()*sizeof(Renderer::CoverCell);
        for(const auto &page:r.coverData.pages)mem+=page.capacity()*sizeof(Renderer::CoverTriangle);
        std::cout<<"Scenery occlusion, district "<<area<<" "<<mem/1024<<" KiB\n";
        REQUIRE(mem<7*1024*1024 && !r.coverData.order.empty());
        REQUIRE(r.ruptures.size()==5);
        size_t patchBytes=0;
        for(auto &entry:r.ruptures) {
            int i=entry.site;
            const auto &s=sites[i];
            REQUIRE(s.luggage());
            const auto &patch=r.breachSurface(s,g.bits,i);
            REQUIRE(std::abs(patch.height(s)-s.sy)<.045f);
            if (s.pool==Pool::Field) {
                Vec kerb=s+Vec{area?-.122f:.461f,0};
                REQUIRE(patch.height(kerb)>elevation(kerb,g.bits)+.106f);
            }
            REQUIRE(!patch.seats.empty());
            patchBytes+=patch.course.size()+patch.seats.size()*sizeof(Vec);
            float narrow=10,wide=0;int seen=0;
            for(int a=0;a<16;++a) {
                Vec q=s+front(a*pi/8)*.72f;
                if(blocked(q,g.bits,.64f) || !clear(s,q,g.bits))continue;
                const auto &fit=r.breachSurface((s+q)*.5f,g.bits,i);
                narrow=std::min(narrow,fit.nearest);
                for(float x:fit.extent)wide=std::max(wide,x);
                for(int j=0;j<64;++j) {
                    Vec p=fit.trim(fit.centre+front(j*pi/32)*1.48f,.05f);
                    REQUIRE(!blocked(p,g.bits,.008f));
                    REQUIRE(std::abs(fit.height(p)-elevation(p,g.bits))<.18f);
                }
                ++seen;
            }
            std::cout<<"Floor "<<area<<"/"<<i<<" clearance "<<narrow<<" / "<<wide<<" over "<<seen<<" approaches\n";
            REQUIRE(seen && narrow>.33f && wide>.88f);
        }
        REQUIRE(patchBytes<100*1024);
        portalLimits(r,area);
        int checked=0;
        for(int i=0;i<int(sites.size());++i) {
            if(!sites[i].hidden())continue;
            auto s=sites[i];
            app.me().pos=s+Vec{0,1.f};
            REQUIRE(g.reachable(0,i) && !r.lids[i].empty());
            const auto &lid=r.lids[i];
            auto top=std::max_element(lid.begin(),lid.end(),[](V3 a,V3 b){return a.y<b.y;});
            size_t n=(top-lid.begin())/3*3;
            pointAt(app,(lid[n]+lid[n+1]+lid[n+2])*(1.f/3));
            REQUIRE(app.nearby().op==Op::Inspect && app.nearby().k==i);
            pointAt(app,{s.x+1,elevation(s,g.bits),s.z});
            REQUIRE(app.nearby().op!=Op::Inspect || app.nearby().k!=i);
            checked++;
        }
        REQUIRE(checked>=10);
        // Exercise the actual packed scenery, including multiple occupied
        // shelves on one rack, both shell states and a sleeping ragdoll.
        REQUIRE(r.motions.load((artRoot()/"motions.bin.gz").string()));
        for(int i=0;i<int(sites.size());i++)if(sites[i].loose()) {
            g.loot[i].bag={};
            g.loot[i].bag.add(Bandage);
        }
        int missed=0,examined=0,tiers=0;
        for(int i=0;i<int(sites.size());i++) {
            const auto &s=sites[i];
            if(s.hidden())continue;
            if(s.shelf())tiers++;
            auto body=s.pool==Pool::Body;
            const Vec at=s.display();
            if(body) {
                app.me().pos=at;
                for(int t=0;t<60;t++)r.updateEffects(g,.1f,0);
                REQUIRE(r.hasBody(i));
            }
            for(int opened=0;opened<=(!s.loose() && !body);opened++) {
                vector<Vertex> target;
                if(body) {
                    for(auto &f:r.fallen)if(f.index==i){
                        r.data.clear();f.pose.draw(r,at);target.swap(r.data);
                    }
                } else {
                    int kind=s.loose()?int(Bandage):surfaceItems+int(s.pool);
                    g.loot[i].searched=opened;
                    r.finds.place(target,kind,opened,false,{at.x,s.sy,at.z},s.axis);
                }
                REQUIRE(!target.empty());
                bool found=false;
                for(int j=0;j<16 && !found;j++) {
                    app.me().pos=s.shelf()?s+front(j*pi/8)*(.39f*(j!=0)):at+front(j*pi/8)*1.38f;
                    if(blocked(app.me().pos,g.bits) || !g.reachable(0,i))continue;
                    for(int facet=0;facet<16;facet++) {
                        size_t n=3*((facet*317+1)%(target.size()/3));
                        pointAt(app,(target[n].p+target[n+1].p+target[n+2].p)*(1.f/3));
                        auto use=app.nearby();
                        if(use.k==i && use.op==(s.loose()?Op::Pickup:Op::Inspect)) {found=true;break;}
                    }
                }
                if(!found) {
                    std::cout<<"Cannot aim at "<<i<<" "<<s.name<<" state "<<opened<<"\n";
                    missed++;
                }
                examined++;
            }
        }
        std::cout<<"Surface aims "<<examined-missed<<"/"<<examined<<" incl. "<<tiers<<" shelves\n";
        REQUIRE(tiers && !missed);

        // Two dropped bags, the one to the left is closer but the one
        // on the right has the crosshair. Empty bags keep their silhouette.
        Vec q=app.me().pos={0,0};
        auto base=int(g.loot.size());
        Vec left=q+Vec{-.54f,-.86f},right=q+Vec{.48f,-1.59f};
        g.loot.push_back({left,2});g.loot.push_back({right,2});
        g.loot[base].bag.add(Cable);
        auto target=[&](Vec p) {return V3{p.x,elevation(p,g.bits)+.127f,p.z};};
        pointAt(app,target(right));
        REQUIRE(app.nearby().op==Op::Inspect && app.nearby().k==base+1);
        pointAt(app,target(left));
        REQUIRE(app.nearby().op==Op::Inspect && app.nearby().k==base);
        pointAt(app,{q.x,app.me().eye(g.bits),q.z+1});
        input.key(SDL_SCANCODE_F);
        REQUIRE(app.page==Raid && app.pack().opened==-1 && !g.loot[base].searched);
        pointAt(app,target(right));
        // A nearer opaque triangle wins regardless of submission order.
        auto ray=r.lootFocus;
        auto p=ray.eye+ray.line*.5f;
        const vector<V3> surface{p+V3{-1,-1,0},p+V3{1,-1,0},p+V3{0,1,0}};
        ray.test(-1,surface);
        REQUIRE(ray.target(g)<0);
        ++g.round;
        REQUIRE(r.lootFocus.target(g)<0);
        // A shelf between the camera and the loot blocks the command
        // even when the panel is too thin for a navigation hull.
        vector<uint8_t> panel(3*16);
        const int16_t pts[][3]={{-433,0,-100},{433,0,-100},{0,701,-100}};
        for(int j=0;j<3;j++)std::memcpy(panel.data()+16*j,pts[j],6);
        r.batches={{0,3,0,0,1,0}};
        r.buildCover(panel);
        pointAt(app,target(right));
        REQUIRE(app.nearby().op!=Op::Inspect && r.lootFocus.index==-1);
    }
}
static void porterInput(){
    for(bool active:{false,true}) {
        App app(1986);
        Controls input{app};
        Game &g=app.game;
        REQUIRE(g.command(0,{Op::Deploy}));
        app.alive=true; app.show(Raid);
        const int site=28;
        REQUIRE(world(g.bits).sites[site].luggage());
        for(int j=clients;j<actors;j++)g.a[j]={};
        while(BagWake::triggers(g.raidSeed,0,site)!=active)++g.raidSeed;
        faceBag(app,site);
        const auto target=app.nearby();
        REQUIRE(target.op==Op::Inspect && target.k==site);
        input.key(SDL_SCANCODE_F);
        REQUIRE(g.bags.active()==active);
        REQUIRE(app.page==(active?Raid:Pack));
        REQUIRE(app.pack().opened==(active?-1:site));
        if(active) {
            REQUIRE(!g.reachable(0,site));
            REQUIRE(app.nearby().op!=Op::Inspect || app.nearby().k!=site);
            input.key(SDL_SCANCODE_TAB);
            REQUIRE(app.page==Pack);
        }
    }
}
static void inputPath(){
    App app(1986);
    equipWorkshopTest(app.user());
    Controls input{app};
    InventoryLayout l(app.ui.w);
    auto &u=app.user();
    u.stash[Cable]=1;
    u.stash.arrange();
    input.key(SDL_SCANCODE_TAB);
    REQUIRE(app.page==Pack);
    input.key(SDL_SCANCODE_F);
    REQUIRE(app.page==Pack);
    auto stash=[&](Item k){
        auto r=l.storage(u.stash.anchor(k),0);
        REQUIRE(r.y<461 && r.y>=118);
        return r;
    };
    input.click(stash(Shell),SDL_KMOD_LALT);
    REQUIRE(u.gear.wear(Head)==Shell);
    input.drag(stash(Torch),l.wear(Head));
    REQUIRE(u.gear.helmetMod==Torch);
    input.click(stash(Vesper),SDL_KMOD_LALT);
    input.click(stash(Kite),SDL_KMOD_LALT);
    REQUIRE(u.gear.wear(Back)==Vesper && u.gear.wear(Holster)==Kite);
    input.click(stash(Stim),SDL_KMOD_LCTRL);
    REQUIRE(u.gear.cells[7]==Stim);
    input.drag(l.carried(7),l.key(9));
    REQUIRE(u.gear.quick[6]==Stim);
    input.point(l.carried(7));
    input.key(SDL_SCANCODE_8);
    REQUIRE(u.gear.quick[4]==Stim && u.gear.quick[6]==None);
    input.drag(stash(Cable),l.carried(readyCount),!u.stash.turned(Cable));
    REQUIRE(u.gear.turned(readyCount) && u.gear.cells[readyCount]==Cable);
    input.drag(l.carried(readyCount+6),l.carried(readyCount+8));
    REQUIRE(u.gear.turned(readyCount+2) && u.gear.cells[readyCount+2]==Cable);
    input.point(l.carried(readyCount+2));
    input.key(SDL_SCANCODE_R);
    REQUIRE(!u.gear.turned(readyCount+2));
    input.click(l.carried(readyCount+3),SDL_KMOD_LCTRL);
    REQUIRE(u.stash[Cable]==1 && !u.gear.count(Cable));
    input.drag(stash(Flux),l.wear(Back));
    REQUIRE(u.gear.arms[Back].has(Flux));
    input.click(l.wear(Back));
    REQUIRE(u.gear.active==Back);
    input.key(SDL_SCANCODE_TAB);
    REQUIRE(app.page==Base);
    input.key(SDL_SCANCODE_RETURN);
    REQUIRE(!app.alive && app.page==Briefing);
    input.key(SDL_SCANCODE_M);
    REQUIRE(app.page==RaidMap && app.mapReturn==Briefing);
    input.key(SDL_SCANCODE_M);
    REQUIRE(app.page==Briefing);
    input.key(SDL_SCANCODE_RETURN);
    app.update(.016f);
    REQUIRE(app.alive && app.page==Raid && app.pack().kit().frame==Vesper);
    app.show(Briefing);
    input.key(SDL_SCANCODE_M);
    REQUIRE(app.page==RaidMap && app.mapReturn==Raid);
    input.key(SDL_SCANCODE_ESCAPE);
    REQUIRE(app.page==Raid && !app.watchHold);
    input.key(SDL_SCANCODE_O);
    REQUIRE(app.watchHold==3 && !app.showExits);
    SDL_Event repeat{};
    repeat.type=SDL_EVENT_KEY_DOWN;
    repeat.key.scancode=SDL_SCANCODE_O;
    repeat.key.repeat=true;
    app.event(repeat);
    REQUIRE(!app.showExits);
    app.update(.12f);
    input.key(SDL_SCANCODE_O);
    REQUIRE(app.page==Raid && app.showExits && app.watchHold==5);
    input.key(SDL_SCANCODE_O);
    for(int i=0;i<5;i++) app.update(.08f);
    input.key(SDL_SCANCODE_O);
    REQUIRE(!app.showExits && app.watchHold==3);
    input.key(SDL_SCANCODE_TAB);
    input.key(SDL_SCANCODE_M);
    input.key(SDL_SCANCODE_O);
    REQUIRE(app.page==Pack && !app.watchHold && !app.watchTap);
    input.key(SDL_SCANCODE_TAB);
    input.key(SDL_SCANCODE_1); REQUIRE(app.pack().kit().frame==Kite);
    input.key(SDL_SCANCODE_2); REQUIRE(app.pack().kit().frame==Lumen);
    input.key(SDL_SCANCODE_3); REQUIRE(app.pack().kit().frame==Vesper);
    input.key(SDL_SCANCODE_L); REQUIRE(app.pack().torch);
    app.pack().stam=30;
    input.key(SDL_SCANCODE_8);
    REQUIRE(app.pack().stam==85 && !app.pack().gear.count(Stim));
    faceBag(app,28);
    input.key(SDL_SCANCODE_F);
    REQUIRE(app.page==Pack && app.pack().opened==28);
    finishSearch(app.game);
    auto &bag=app.game.loot[28].bag;
    input.click(l.storage(bag.anchor(Survey),0),SDL_KMOD_LALT);
    REQUIRE(app.pack().gear.capacity()==18 && bag[Courier]==1);
    const int before=bag.slots();
    input.click(l.storage(bag.anchor(Cable),0));
    REQUIRE(bag[Cable] && !app.pack().gear.count(Cable));
    input.click(l.storage(bag.anchor(Cable),0),SDL_KMOD_LCTRL);
    REQUIRE(!bag[Cable] && app.pack().gear.count(Cable)==1 && bag.slots()==before-1 && bag[Courier]==1);
    input.point(l.carried(readyCount));
    input.key(SDL_SCANCODE_BACKSPACE);
    REQUIRE(app.game.loot.back().type==2 && app.game.loot.back().bag[Cable]==1);
    REQUIRE(!app.pack().gear.count(Cable));
    input.key(SDL_SCANCODE_TAB);
    REQUIRE(app.page==Raid && app.pack().opened<0);
}
static void bagModal() {
    App app(1986);
    equipWorkshopTest(app.user());
    Controls input{app};
    InventoryLayout l(app.ui.w);
    auto &u = app.user();
    u.stash.add(Survey,2);
    u.stash.add(Cable);
    u.stash.arrange(true);
    app.show(Pack);
    auto at=[&](Item k,int copy=0) {
        int a=u.stash.anchor(k,copy);
        REQUIRE(a>=0);
        app.scroll=std::max(0,a/storeWidth-1);
        return l.storage(a,app.scroll);
    };
    input.twice(at(Survey));
    REQUIRE(app.bagTrail.size()==1 && app.bagTrail.back().type==Survey);
    input.key(SDL_SCANCODE_RIGHT);
    REQUIRE(app.selectedCopy(Survey)==1);
    input.key(SDL_SCANCODE_LEFT);
    REQUIRE(app.selectedCopy(Survey)==0);
    input.drag(at(Survey),l.pocket(0));
    REQUIRE(u.stash[Survey]==3 && u.valid()); // cannot put the open bag in itself
    input.drag(at(Survey,1),l.pocket(0));
    REQUIRE(u.stash[Survey]==2 && u.valid());
    auto root = Pockets::storeKey(Survey);
    auto grid = u.stored.get(root);
    REQUIRE(grid && grid->cells[0]==Survey);
    uint32_t inside = grid->children[0];
    SDL_Event e{};
    e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;
    e.button.x=l.pocket(6).x+5;
    e.button.y=l.pocket(6).y+5;
    e.button.button=SDL_BUTTON_LEFT;
    e.button.clicks=2;
    app.event(e);
    REQUIRE(app.bagTrail.size()==2 && app.bagTrail.back().grid.bag==inside);
    input.drag(at(Cable),l.pocket(5),!u.stash.turned(Cable));
    REQUIRE(u.stored.get(inside)->turned(5) && u.stored.get(inside)->owner(11)==5);
    input.drag(l.pocket(11),l.carried(readyCount+6));
    REQUIRE(u.gear.cells[readyCount]==Cable && u.gear.turned(readyCount));
    input.drag(l.carried(readyCount),l.pocket(0),true);
    REQUIRE(u.stored.get(inside)->cells[0]==Cable && !u.stored.get(inside)->turned(0));
    input.click(l.pocket(1),SDL_KMOD_LCTRL);
    REQUIRE(u.stash[Cable]==1 && !u.stored.get(inside)->used());
    input.key(SDL_SCANCODE_ESCAPE);
    REQUIRE(app.page==Pack && app.bagTrail.size()==1);
    input.drag(at(Cable),l.pocket(1));
    REQUIRE(u.stored.get(inside)->cells[0]==Cable);
    int dst=storeSize-storeWidth*3;
    app.scroll=storeRows-7;
    input.drag(l.pocket(0),l.storage(dst,app.scroll));
    REQUIRE(u.stash[Survey]==3 && u.valid());
    input.key(SDL_SCANCODE_ESCAPE);
    REQUIRE(app.page==Pack && app.bagTrail.empty());
    input.twice(l.wear(Backpack));
    REQUIRE(app.bagTrail.size()==1);
    input.drag(at(Patch),l.pocket(3));
    REQUIRE(u.gear.cells[readyCount+3]==Patch);
    input.click(l.pocket(3),SDL_KMOD_LCTRL);
    REQUIRE(u.stash[Patch]==1);
    input.key(SDL_SCANCODE_TAB);
    REQUIRE(app.page==Base && app.bagTrail.empty());
}
static void fittedControls() {
    App app(1986);
    equipWorkshopTest(app.user());
    Controls input{app};
    InventoryLayout l(app.ui.w);
    auto &u=app.user();
    u.stash={};
    u.gear.arms[Sling].charge=6;
    u.gear.arms[Back]={Lumen,{Oracle,Reservoir,Hush,Glass,None},17};
    u.gear.worn[Backpack-Head]=Hauler;
    auto first=Slot{Z::Store,Lumen,0},second=Slot{Z::Store,Lumen,1};
    app.show(Pack);
    input.click(l.wear(Sling),SDL_KMOD_LCTRL);
    input.drag(l.wear(Back),l.storage(4,0));
    REQUIRE(app.itemKit(first).has(Torch) && app.itemKit(second).has(Oracle));
    REQUIRE(app.itemKit(first).charge==6 && app.itemKit(second).charge==17);
    // Pick up from a continuation square and rotate the whole assembly.
    input.drag(l.storage(4+storeWidth+2,0),l.carried(readyCount+2*packWidth+1),true);
    REQUIRE(u.gear.turned(readyCount) && app.itemKit(cell(readyCount)).has(Glass));
    input.click(l.carried(readyCount+3*packWidth),SDL_KMOD_LALT);
    REQUIRE(u.gear.arms[Sling].charge==17 && u.gear.arms[Sling].has(Hush));
    input.drag(l.storage(u.stash.anchor(Lumen),0),l.wear(Sling));
    REQUIRE(u.gear.arms[Sling].charge==6 && app.itemKit(first).charge==17);
    input.click(l.wear(Sling),SDL_KMOD_LCTRL);
    REQUIRE(u.stash[Lumen]==2 && u.valid());
    // The exchange arrows select a physical build and the selected copy
    // moves to escrow. Empty slots, parts and charges remain distinguishable.
    app.show(Market);
    auto marketClick=[&](int x) {
        app.mx=x;
        app.my=180;
        app.click=true;
        app.market();
        REQUIRE(!app.click);
    };
    marketClick(int(app.ui.w)-215);
    REQUIRE(app.listingCopy[Lumen-Shell]==1);
    marketClick(int(app.ui.w)-124);
    REQUIRE(app.game.orders.size()==1 && app.game.orders[0].kit.charge==6);
    REQUIRE(app.itemKit(first).charge==17);
    REQUIRE(app.dispatch({Op::Cancel,app.game.orders[0].id}));
    app.show(Pack);
    input.click(l.storage(u.stash.anchor(Lumen,1),0),SDL_KMOD_LALT);
    REQUIRE(u.gear.arms[Sling].charge==6 && app.itemKit(first).charge==17);
    REQUIRE(app.dispatch({Op::Deploy}));
    app.update(0);
    app.show(Pack);
    const auto charge=app.pack().energy();
    input.click(l.wear(Sling),SDL_KMOD_LCTRL);
    REQUIRE(!app.store() && app.itemKit(cell(readyCount)).has(Torch));
    REQUIRE(app.itemKit(cell(readyCount)).charge==charge && app.pack().gear.wear(Sling)==None);
    input.click(l.carried(readyCount),SDL_KMOD_LCTRL);
    REQUIRE(app.pack().kit().has(Prism) && app.pack().energy()==charge);
    input.point(l.wear(Sling));
    input.key(SDL_SCANCODE_DELETE);
    REQUIRE(!app.store());
    REQUIRE(app.dispatch({Op::Inspect,int(app.game.loot.size())-1}));
    REQUIRE(app.store() && app.itemKit(first).has(Prism) && app.itemKit(first).charge==charge);
    input.drag(l.storage(app.store()->anchor(Lumen),0),l.carried(readyCount));
    REQUIRE(app.itemKit(cell(readyCount)).has(Torch));
    input.click(l.carried(readyCount),SDL_KMOD_LCTRL);
    REQUIRE(app.itemKit(first).has(Prism));
    input.click(l.storage(app.store()->anchor(Lumen),0),SDL_KMOD_LALT);
    REQUIRE(app.pack().kit().has(Prism) && app.pack().energy()==charge && !app.store()->slots());
}
static void firstRaid() {
    Game g;
    auto &u=g.user[0];
    const auto untouched=save(g.user[1]);
    REQUIRE(u.valid() && u.stored.empty() && u.packed.empty() && u.staged.empty() && !u.table.slots());
    Bag expected{};
    expected[Kite]=6;
    expected[Patch]=expected[Water]=12;
    expected[Ration]=18;
    expected[Shell]=expected[Weave]=4;
    expected[Lumen]=expected[Courier]=2;
    expected[Satchel]=4;
    expected[Webbing]=6;
    expected[Bandage]=24;
    expected[KiteSpark]=200;
    expected[LumenShard]=60;
    expected[Credits]=200;
    auto carried=u.gear.contents();
    for(int k=0;k<Count;k++) REQUIRE(carried[k]+u.stash[k]==expected[k]);
    REQUIRE(u.gear.wear(Rig)==Webbing && u.gear.wear(Backpack)==Courier);
    REQUIRE(!u.gear.cargo() && u.gear.capacity()==12 && u.gear.active==Sling);
    REQUIRE(u.gear.weight()<maxLoad && u.gear.condition(Head)==100 && u.gear.condition(Body)==100);
    for(Item k:{KiteSpark,Patch,Bandage,Ration,Water}) REQUIRE(u.stash.stackCount(k)==5);
    REQUIRE(u.stash.stackCount(LumenShard)==1);
    REQUIRE(u.stash.stackCount(Credits)==1 && u.stash.stackAt(0)==Credits && u.stash.unitsAt(0)==200);
    for(int i=0;i<storeSize;++i) {
        auto item=u.stash.stackAt(i);
        if(item!=None && item!=Credits) REQUIRE(u.stash.unitsAt(i)==maxStack(item));
    }
    for(int i=0;i<cellCount;++i)
        if(u.gear.cells[i]!=None) REQUIRE(u.gear.units(i)==maxStack(u.gear.cells[i]));
    // Refit entirely from the stash after each loss. Free issue should
    // only become available once all six backpacks have been lost.
    for(int raid=0;raid<6;++raid) {
        const Item pack=raid<2?Courier:Satchel;
        REQUIRE(!u.canIssue(Kite) && !u.canIssue(Satchel));
        if(raid) {
            REQUIRE(move(g,pack,store,worn(Backpack)));
            REQUIRE(move(g,Webbing,store,worn(Rig)));
            REQUIRE(move(g,Kite,store,worn(Holster)));
            if(raid==1) REQUIRE(move(g,Lumen,store,worn(Sling)));
            if(raid<4) {
                REQUIRE(move(g,Shell,store,worn(Head)));
                REQUIRE(move(g,Weave,store,worn(Body)));
            }
            for(int i=0;i<pocketCount;++i) REQUIRE(move(g,u.gear.quick[i],store,cell(i)));
            REQUIRE(move(g,KiteSpark,store,cell(pocketCount+1)));
            if(raid==1) REQUIRE(move(g,LumenShard,store,cell(pocketCount)));
        }
        REQUIRE(u.gear.arms[Holster].charge==8);
        REQUIRE(u.gear.arms[Sling].charge==(raid<2 ? 12 : 0));
        REQUIRE(g.command(0,{Op::Deploy}));
        auto &kit=g.p[0].gear;
        REQUIRE(kit.wear(Backpack)==pack && kit.wear(Rig)==Webbing);
        REQUIRE(kit.capacity()==(raid<2?12:6) && !kit.cargo());
        REQUIRE(kit.wear(Holster)==Kite && kit.arms[Holster].charge==8 && kit.count(KiteSpark)==(raid?24:32));
        REQUIRE(kit.wear(Sling)==(raid<2?Lumen:None) && kit.count(LumenShard)==(!raid?24:raid==1?12:0));
        REQUIRE(kit.wear(Head)==(raid<4?Shell:None) && kit.wear(Body)==(raid<4?Weave:None));
        REQUIRE(kit.ready(Bandage)==4 && kit.ready(Patch)==2 && kit.ready(Water)==2 && kit.ready(Ration)==3);
        for(int i=0;i<pocketCount;++i) REQUIRE(kit.quick[i]==kit.cells[i]);
        REQUIRE(g.command(0,{Op::Abandon}));
        REQUIRE(u.valid() && !u.gear.contents().slots() && u.stash[Kite]==5-raid);
    }
    REQUIRE(u.runs==6 && u.stash.slots()==200 && u.stash[Credits]==200 && u.canIssue(Kite) && u.canIssue(Satchel));
    REQUIRE(g.command(0,{Op::Issue,Satchel}) && u.gear.wear(Backpack)==Satchel && u.valid());
    REQUIRE(save(g.user[1])==untouched);
}
static void limitedStock() {
    Game g;
    auto &u=g.user[0];
    const Profile fresh{};
    std::array<int,3> shelves{};
    for(int k=0;k<Count;k++){
        u.stash={};
        if(k!=Credits) REQUIRE(u.stash.add(Credits,1000));
        const int vendor=stockist(k);
        REQUIRE(vendor>=-1 && vendor<3);
        if (vendor>=0) shelves[vendor]++;
        if (specimen(k) || cacheWeight(Item(k))<=4 || (isAmmo(k) && k>=LumenCinder && k<=KiteWisp) || k==Slug) {
            REQUIRE(!sold(k) && (k==Credits || !fresh.stash[k]) && !fresh.gear.count(k));
        }
        for(int from=-1;from<=3;from++) {
            if(from==vendor && sold(k))continue;
            int before=u.stash[Credits];
            REQUIRE(!g.command(0,{Op::Buy,k,from}) && u.stash[Credits]==before && !u.stash[k]);
        }
        if(!sold(k))continue;
        const int cost=g.lotPrice(k),cash=u.stash[Credits];
        REQUIRE(g.command(0,{Op::Buy,k,vendor}));
        REQUIRE(u.stash[k]==stockLot(k) && u.stash[Credits]==cash-cost);
    }
    REQUIRE(shelves[0]==12 && shelves[1]==19 && shelves[2]==24);
    // Selling an organ to a trader never unlocks it on that counter.
    u.stash={};
    REQUIRE(u.stash.add(HaloEye));
    REQUIRE(g.command(0,{Op::Sell,HaloEye,g.traderOffer(0,HaloEye),{Z::Store,HaloEye},{},0,0,None,0}));
    REQUIRE(!g.command(0,{Op::Buy,HaloEye,0}) && !u.stash[HaloEye]);
}
static void privateOffers() {
    Game g;
    for (int k=0;k<Count;k++) {
        const auto bids=purchaseRates(k);
        for (int i=0;i<3;i++) {
            if (items[k].value) {
                REQUIRE(bids.at(i)>0 && bids.at(i)<=64 && bids.at(i)!=bids.at((i+1)%3));
                REQUIRE(g.traderOffer(i,k)<=g.price(k)*64/100);
            } else REQUIRE(!bids.at(i) && !g.traderOffer(i,k));
        }
    }
    REQUIRE(g.traderOffer(0,Bandage)>g.traderOffer(1,Bandage));
    REQUIRE(g.traderOffer(1,Motor)>g.traderOffer(2,Motor));
    REQUIRE(g.traderOffer(2,Circuit)>g.traderOffer(0,Circuit));
    REQUIRE(g.traderOffer(1,Carapace,79)<g.traderOffer(1,Carapace));
    REQUIRE(!g.traderOffer(0,KiteSpark) && g.traderOffer(0,KiteSpark,0,32)>0);
    REQUIRE(!g.traderOffer(3,Amber) && !g.traderOffer(-1,Amber) && !g.traderOffer(1,None));
    Kit kit{Lumen,{Oracle,Reservoir,Hush,Glass,Torch},20,LumenCinder};
    REQUIRE(kit.valid() && kit.charge>maxStack(LumenCinder));
    for (int i=0;i<3;i++) {
        int sum=g.traderOffer(i,Lumen)+g.traderOffer(i,LumenCinder,0,20);
        for(auto part:kit.parts) sum+=g.traderOffer(i,part);
        REQUIRE(g.traderOffer(i,Lumen,0,1,kit)==sum);
    }

    auto &u=g.user[0];
    u.stash={};
    REQUIRE(u.stash.add(Bandage,3) && u.valid());
    const auto saved=save(u);
    const int offer=g.traderOffer(0,Bandage,0,3);
    Command sell{Op::Sell,Bandage,offer,{Z::Store,Bandage},{},0,3,None,0};
    for(int buyer:{1,2,3,255}) {
        sell.buyer=uint8_t(buyer);
        REQUIRE(!g.command(0,sell) && g.problem==Problem::QuoteChanged && save(u)==saved);
    }
    sell.buyer=0;
    sell.quantity=2;
    sell.value=g.traderOffer(0,Bandage,0,2);
    REQUIRE(!g.command(0,sell) && g.problem==Problem::QuoteChanged && save(u)==saved);
    sell.quantity=3;
    sell.value=offer;
    g.prices[Bandage]=1.5f;
    REQUIRE(!g.command(0,sell) && g.problem==Problem::QuoteChanged && save(u)==saved);
    sell.value=g.traderOffer(0,Bandage,0,3);
    const auto cash=u.stash[Credits];
    REQUIRE(g.command(0,sell) && u.stash[Credits]==cash+sell.value && !u.stash[Bandage] && u.valid());
    REQUIRE(!g.command(0,sell) && u.stash[Credits]==cash+sell.value);
}
static void tradingControls() {
    App app(1986);
    Controls input{app};
    InventoryLayout layout(app.ui.w);
    auto &u=app.user();
    u.stash={};
    u.stash[Satchel]=u.stash[Salts]=u.stash[Kite]=1;
    u.stash[Survey]=2;
    REQUIRE(u.stash.arrange());
    auto loaded=Pockets::storeKey(Survey);
    REQUIRE(move(app.game,Salts,store,{Z::StoredBag,0,loaded}));
    auto intact=[&] {
        auto grid=u.stored.get(loaded);
        REQUIRE(grid && grid->cells[0]==Salts && u.valid());
    };
    app.show(Pack);
    app.openBag({Z::Store,Survey,0});
    auto sell=[&] {
        input.click(layout.storage(u.stash.anchor(Survey,app.selectedCopy(Survey)),0));
        app.mx=int(layout.end)-50;
        app.my=541;
        app.click=true;
        app.inventory();
        return !app.click;
    };
    int before=u.stash[Credits], offer=app.game.traderOffer(1,Survey);
    REQUIRE(!sell() && u.stash[Credits]==before && u.stash[Survey]==2);
    input.key(SDL_SCANCODE_RIGHT);
    REQUIRE(sell() && app.inv.panel==ItemPanel::Buyers && !app.inv.quote && u.stash[Credits]==before && u.stash[Survey]==2);
    input.key(SDL_SCANCODE_DOWN);
    input.key(SDL_SCANCODE_DOWN);
    input.key(SDL_SCANCODE_RETURN);
    REQUIRE(app.inv.panel==ItemPanel::Offer && app.inv.buyer==1 && app.inv.quote==offer);
    input.key(SDL_SCANCODE_UP);
    input.key(SDL_SCANCODE_RETURN);
    REQUIRE(u.stash[Credits]==before+offer && u.stash[Survey]==1 && app.inv.panel==ItemPanel::Closed);
    intact();

    // Render exchange controls against local state for synchronous dispatch.
    app.show(Market);
    auto list=[&](int row) {
        app.mx=int(app.ui.w)-132;
        app.my=180+row*41;
        app.click=true;
        app.market();
        return !app.click;
    };
    REQUIRE(!list(0) && !list(1) && !list(2)); // Satchel, loaded Survey, Kite
    REQUIRE(app.game.orders.empty());
    REQUIRE(u.stash.add(Survey) && list(1));
    REQUIRE(app.game.orders.size()==1 && app.game.orders.front().item==Survey && u.stash[Survey]==1);
    intact();
}
static void conservationRun(bool samples){
    Game g;
    auto &u=g.user[0];
    // Cover the whole catalogue across two dense layouts.
    for(int i=0;i<permanentItems;i++){
        const Item k=permanentItem(i);
        if(samples ? (!specimen(k) && !isStackable(k) && !isPack(k) && !isFrame(k)) : k>=ChoirLarynx)continue;
        u.stash[k]=isStackable(k) ? 4 : isArmour(k) ? 2 : 1;
    }
    REQUIRE(u.stash.arrange(true));
    auto totals=[&]{
        Bag counts=u.gear.contents();
        for(int i=0;i<Count;i++) counts[i]+=u.stash[i];
        auto addKits=[&](const KitIndex &index) {
            for (const auto &[key,kit]:index.kits) {
                for (Item part:kit.parts) if (part!=None) counts[part]++;
                counts[kit.ammo()]+=kit.charge;
            }
        };
        for (const auto *tree : {&u.stored,&u.packed}) {
            addKits(*tree);
            for (const auto &node : tree->nodes) {
                addKits(node.second);
                for (int i=0;i<node.second.capacity();i++)
                    if (auto k=node.second.cells[i]; k!=None) counts[k]+=node.second.units(i);
            }
        }
        return counts;
    };
    const auto baseline=totals();
    std::mt19937 rng(2026);
    auto random=[&](int n){return int(rng()%n);};
    int commits=0;
    for(int test=0;test<9000;test++){
        std::vector<Slot> available;
        for(int i=0;i<cellCount;i++) if(u.gear.cells[i]!=None) available.push_back(cell(i));
        for(int i=0;i<WearCount;i++) if(u.gear.wear(i)!=None) available.push_back(worn(i));
        for(int i=0;i<=chestMount;i++) if(u.gear.at(socket(i))!=None) available.push_back(socket(i));
        Slot from=available.empty() || random(2) ? store : available[random(int(available.size()))];
        Item k=from.place==Z::Store ? Item(random(Count)) : u.gear.at(from);
        Slot dests[]={autoPack,equip,store,cell(random(cellCount)),worn(random(WearCount)),
                      socket(random(chestMount+1)),{Z::Store,random(storeSize)},cell(random(cellCount))};
        Slot to=dests[random(8)];
        if (test%5==0 && from.place!=Z::Store)to=store;
        string prev=save(u);
        Command c{Op::Move,k,-1,from,to,uint8_t(random(2))};
        bool preview=g.transfer(0,c,true);
        REQUIRE(prev==save(u));
        bool valid=g.command(0,c);
        REQUIRE(valid==preview && u.valid());
        if(!valid) REQUIRE(prev==save(u));
        else commits++;
        Bag now=totals();
        REQUIRE(std::equal(now.begin(),now.end(),baseline.begin()));
    }
    REQUIRE(commits>1000);
    std::cout<<commits<<" valid transfers in 9000 attempts, all items conserved\n";
}
static void conservation(){conservationRun(false);conservationRun(true);}
static void invalidInput(){
    Game g;
    auto previous=save(g.user[0]);
    for(int n : {-999,-1,999,2147483647}){
        REQUIRE(!move(g,Shell,store,cell(n)));
        REQUIRE(!move(g,Torch,store,socket(n)));
        REQUIRE(!move(g,Torch,store,worn(n)));
        REQUIRE(!move(g,Shell,worn(n),store));
        REQUIRE(!g.command(0,{Op::Quick,n}));
        REQUIRE(!g.command(0,{Op::Select,n}));
        REQUIRE(!g.command(0,{Op::Bind,Water,n,cell(2)}));
    }
    REQUIRE(!g.command(0,{Op::Move,None,-1,store,equip}));
    REQUIRE(!g.command(0,{Op::Move,Water,-1,store,cell(5),3}));
    REQUIRE(!g.command(0,{Op::Move,Torch,-1,store,{Z::Ground}}));
    REQUIRE(!g.command(0,{Op::Move,Water,-1,{Z::Quick,2},store}));
    REQUIRE(!g.command(0,{Op::Move,Cable,-1,{Z::Invalid},store}));
    REQUIRE(previous==save(g.user[0]));
}
int main() {
    try {
        int n=0;
        for(auto f : {catalogue,pocketItems,backpacks,rotation,packChanges,issueWeight,limitAndFallback,attachments,
                      armSlots,supplies,nightRaid,sharedLoot,delayedLoot,corpseBudget,chosenLoot,profiles,freshProfile,
                      papers,quickDrop,cursorLoot,porterInput,inputPath,bagModal,fittedControls,firstRaid,limitedStock,privateOffers,tradingControls,conservation,invalidInput}) {
            f();
            n++;
        }
        std::cout<<n<<" gear and UI test groups passed\n";
    } catch(std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
}
