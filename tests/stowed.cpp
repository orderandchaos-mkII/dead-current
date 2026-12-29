#include "equipped.hpp"
#include "search-fixture.hpp"
#include "net.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <zlib.h>
using namespace dc;
namespace {
using P=Place;
using A=Action;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #x); } while(false)
constexpr Kit night{Lumen,{Oracle,Reservoir,Hush,Glass,Torch,None,None,None,None,None,DuskCoil},13,None,4};
constexpr Kit flash{Lumen,{Prism,Flux,Surge,Echo,Torch,None,None,None,None,None,RedlineCoil},7,None,3};
constexpr Kit ember{Vesper,{Prism,Reservoir,Hush,None,Torch,None,None,None,None,None,DuskCoil},16,None,2};
constexpr Kit kite{Kite,{None,None,None,None,Torch},3};
constexpr Slot sling{P::Wear,Sling}, back{P::Wear,Back}, holster{P::Wear,Holster};
constexpr Slot wearPack{P::Wear,Backpack}, store{P::Store}, automatic{P::Auto}, ground{P::Ground}, equip{P::Equip};
Slot cell(int i) { return {P::Cell,readyCount+i}; }
Slot copy(int n) { return {P::Store,Lumen,uint32_t(n)}; }
bool same(const Kit &a,const Kit &b) {
    return a.frame==b.frame && a.parts==b.parts && a.charge==b.charge && a.payload==b.payload && a.spent==b.spent;
}
bool close(float a,float b) { return std::abs(a-b)<.0001f; }
Kit stored(const Pockets &p,Item k,int n=0) { return p.kitAt(Pockets::storeKey(k,n)); }
Kit packed(const Pockets &p,int n) { return p.kitAt(Pockets::cellKey(readyCount+n)); }
void reset(Profile &u,Item pack=Hauler) {
    u=Profile{};
    u.emptyStash();
    u.gear={};
    u.gear.worn[Backpack-Head]=pack;
    CHECK(u.valid());
}
string save(const Profile &u) {
    std::ostringstream out(std::ios::binary);
    CHECK(writeProfile(out,u));
    return out.str();
}
void reload(Profile &u) {
    const auto bytes=save(u);
    CHECK(bytes.substr(0,4)=="DC17");
    std::istringstream in(bytes,std::ios::binary);
    Profile v;
    CHECK(readProfile(in,v) && v.valid() && save(v)==bytes);
    u=std::move(v);
}
string state(Game &g,int id) {
    string data=save(g.user[id]);
    if (g.a[id].hp>0) {
        auto p=encodeSnapshot(g,id);
        for (auto &c:g.loot) { p.put(c.bag); p.put(c.packs); }
        data.append(reinterpret_cast<const char*>(p.data.data()),p.size);
    }
    return data;
}
bool move(Game &g,Item k,Slot a,Slot b,bool rotate=false,int id=0) {
    auto before=state(g,id);
    Command c{A::Move,k,g.a[id].hp>0 ? g.p[id].opened : -1,a,b,uint8_t(rotate)};
    bool preview=g.transfer(id,c,true);
    CHECK(before==state(g,id));
    bool ok=g.command(id,c);
    CHECK(ok==preview && g.user[id].valid());
    if (!ok) CHECK(before==state(g,id));
    if (g.a[id].hp>0) {
        CHECK(g.carried[id].valid(g.p[id].gear) && g.p[id].gear.valid());
        for (const auto &site:g.loot) CHECK(site.packs.valid(site.bag) && site.bag.validLayout());
    }
    return ok;
}
void sameModel() {
    Game g;
    auto &u=g.user[0];
    reset(u);
    u.done=jobMask;u.shelves=paidShelves;u.syncStash();
    u.gear.arms={kite,night,flash};
    CHECK(u.stash.add(LumenShard,24));
    CHECK(move(g,Lumen,sling,{P::Store,8}));
    CHECK(move(g,Lumen,back,{P::Store,12}));
    CHECK(move(g,Kite,holster,store));
    CHECK(!u.gear.hasAmmo(Sling) && u.stash[Lumen]==2 && u.stash.slots()==27);
    CHECK(!u.stash[Prism] && !u.stash[Torch] && u.stash[LumenShard]==24);
    CHECK(same(stored(u.stored,Lumen),night) && same(stored(u.stored,Lumen,1),flash));
    CHECK(same(stored(u.stored,Kite),kite));
    CHECK(move(g,Lumen,copy(1),{P::Store,213},true));
    CHECK(u.stash.turned(Lumen,1) && u.stash.copyAt(213+3*storeWidth+1)==1);
    reload(u);
    CHECK(g.command(0,{A::Sort,0,-1}));
    CHECK(move(g,Lumen,copy(0),sling));
    CHECK(same(u.gear.arms[Sling],night) && same(stored(u.stored,Lumen),flash));
    CHECK(!u.stored.kits.count(Pockets::storeKey(Lumen,1)));
    int anchor=u.stash.anchor(Lumen);
    CHECK(move(g,Lumen,copy(0),sling));
    CHECK(u.stash.anchor(Lumen)==anchor && same(stored(u.stored,Lumen),night));
    CHECK(same(u.gear.arms[Sling],flash) && u.stash[LumenShard]==24);
    CHECK(move(g,Lumen,copy(0),automatic));
    CHECK(same(u.gear.arms[Back],night) && !u.stash[Lumen] && u.stash[LumenShard]==24);
    CHECK(move(g,Kite,store,equip));
    CHECK(same(u.gear.arms[Holster],kite) && u.stored.empty());
    const float loaded=u.gear.weight();
    CHECK(move(g,Lumen,sling,cell(0)));
    CHECK(move(g,Lumen,back,cell(4),true));
    CHECK(close(u.gear.weight(),loaded) && u.gear.cargo()==16);
    CHECK(same(packed(u.packed,0),flash) && same(packed(u.packed,4),night));
    CHECK(!move(g,Lumen,cell(0),cell(4))); // horizontal replacement would overflow
    CHECK(move(g,Lumen,cell(0),cell(0),true));
    CHECK(move(g,Lumen,cell(0),cell(4),true));
    CHECK(same(packed(u.packed,0),night) && same(packed(u.packed,4),flash));
    CHECK(move(g,Lumen,cell(4),sling));
    CHECK(move(g,Lumen,cell(0),sling));
    CHECK(same(u.gear.arms[Sling],night) && same(packed(u.packed,0),flash));
    CHECK(close(u.gear.weight(),loaded));
    CHECK(move(g,Kite,holster,cell(4)));
    CHECK(!u.canIssue(Kite) && same(packed(u.packed,4),kite));
    CHECK(!move(g,Kite,cell(4),{P::Cell,0}));
    CHECK(g.command(0,{A::Unload}) && u.packed.empty());
    reload(u);
    CHECK(same(stored(u.stored,Lumen),flash) && same(stored(u.stored,Kite),kite));
}
void bagsAndResize() {
    Game g;
    auto &u=g.user[0];
    reset(u);
    u.gear.arms[Sling]=night;
    CHECK(u.stash.add(Survey) && u.stash.add(Courier));
    const auto survey=Pockets::storeKey(Survey);
    CHECK(move(g,Courier,store,{P::StoredBag,0,survey}));
    auto child=u.stored.get(survey)->children[0];
    CHECK(move(g,Lumen,sling,{P::StoredBag,2,child}));
    CHECK(same(u.stored.get(child)->kitAt(2),night));
    reload(u);
    CHECK(!move(g,Lumen,{P::StoredBag,2,child},{P::StoredBag,2,child},true));
    CHECK(move(g,Lumen,{P::StoredBag,2,child},{P::StoredBag,1,child}));
    CHECK(move(g,Survey,store,cell(0)));
    const auto kg=items[Hauler].kg+items[Survey].kg+items[Courier].kg+items[Lumen].kg+night.extraWeight();
    CHECK(close(u.gear.weight(),kg) && !u.gear.count(LumenShard));
    CHECK(move(g,Hauler,wearPack,store));
    CHECK(u.packed.empty() && u.stored.nodes.size()==3);
    reload(u);
    CHECK(move(g,Hauler,store,wearPack));
    auto carried=u.packed.get(Pockets::cellKey(readyCount));
    CHECK(carried && close(u.gear.weight(),kg));
    child=carried->children[0];
    CHECK(same(u.packed.get(child)->kitAt(1),night));
    CHECK(move(g,Lumen,{P::CarriedBag,1,child},sling));
    CHECK(close(u.gear.weight(),kg) && same(u.gear.arms[Sling],night));
    CHECK(move(g,Survey,cell(0),store));
    CHECK(move(g,Lumen,sling,cell(14)));
    CHECK(u.stash.add(Courier));
    CHECK(move(g,Courier,store,equip));
    CHECK(u.gear.capacity()==12 && same(packed(u.packed,0),night));
    CHECK(u.stash.add(Satchel));
    CHECK(!move(g,Satchel,store,equip) && g.problem==Problem::TooSmall);
    CHECK(move(g,Courier,wearPack,store));
    CHECK(u.stored.get(Pockets::storeKey(Courier)) && same(u.stored.get(Pockets::storeKey(Courier))->kitAt(0),night));
    reload(u);
    CHECK(move(g,Lumen,{P::StoredBag,0,Pockets::storeKey(Courier)},sling));
    CHECK(same(u.gear.arms[Sling],night) && u.valid());
}
void limits() {
    Game g;
    auto &u=g.user[0];
    reset(u);
    u.gear.arms[Sling]=night;
    u.done=jobMask;u.shelves=paidShelves;u.syncStash();
    CHECK(u.stash.add(Lumen,31));
    CHECK(move(g,Lumen,sling,store));
    CHECK(u.stash[Lumen]==32 && same(stored(u.stored,Lumen,31),night));
    u.gear.arms[Sling]=flash;
    CHECK(!move(g,Lumen,sling,store));
    CHECK(move(g,Lumen,copy(31),sling)); // no free cells, but the footprint is identical
    CHECK(same(u.gear.arms[Sling],night) && same(stored(u.stored,Lumen,31),flash));
    CHECK(move(g,Lumen,sling,cell(0)));
    CHECK(!g.command(0,{A::Unload}));
    CHECK(g.command(0,{A::Deploy}));
    g.settle(0,true);
    CHECK(same(packed(u.packed,0),night) && u.stash[Lumen]==32);
    reload(u);
    reset(u);
    u.gear.arms[Sling]=night;
    CHECK(move(g,Lumen,sling,store));
    equipHeavyTest(u.gear);
    const float equipped=u.gear.weight();
    for (int i:{0,2,4,12}) u.gear.set(readyCount+i,Motor);
    CHECK(u.gear.weight()+items[Lumen].kg<maxLoad);
    CHECK(!move(g,Lumen,store,cell(14)) && g.problem==Problem::Overweight);
    CHECK(!move(g,Lumen,store,equip) && g.problem==Problem::Overweight);
    CHECK(same(stored(u.stored,Lumen),night));
    u.gear.set(readyCount,None);
    CHECK(move(g,Lumen,store,cell(14)) && same(packed(u.packed,14),night));
    CHECK(close(u.gear.weight(),equipped+3*items[Motor].kg+items[Lumen].kg+night.extraWeight()));
}
void field() {
    Game g,replica;
    g.user[1].emptyStash(); // Keep the recovered Lumen at copy zero.
    auto &u=g.user[0];
    reset(u);
    u.gear.arms={kite,night,ember};
    CHECK(move(g,Vesper,back,cell(12)));
    u.gear.arms[Back]=flash;
    CHECK(g.command(0,{A::Deploy}));
    auto &b=g.p[0];
    const float kg=b.load();
    Replication tx;
    StorageSync rx;
    Snapshot motion;
    auto sync=[&] {
        CHECK(tx.refresh(g,0));
        auto packet=tx.motion(g,0);
        CHECK(packet.size<720 && rx.observe(packet,motion,replica,0));
        CHECK(rx.receive(tx.contents,replica,0) && rx.ready());
        CHECK(replica.carried[0].valid(replica.p[0].gear));
        // Compression depends on which sockets are occupied. Compare the
        // actual motion payload to ensure no kit trees travel with it.
        if(packet.data[0]==uint8_t(Type::PackedMotion)) {
            std::array<uint8_t,3072> raw;
            uLongf size=raw.size();
            CHECK(uncompress(raw.data(),&size,packet.data.data()+1,packet.size-1)==Z_OK);
            return size_t(size);
        }
        return packet.size;
    };
    auto motionBytes=sync();
    CHECK(same(packed(replica.carried[0],12),ember));
    CHECK(g.command(0,{A::Light}) && b.torch);
    CHECK(move(g,Lumen,sling,ground));
    CHECK(b.opened==-1 && g.command(0,{A::Inspect,int(g.loot.size())-1}));
    auto groundId=b.opened;
    CHECK(b.gear.active==Back && b.torch);
    CHECK(move(g,Lumen,back,ground) && b.torch);
    CHECK(g.loot[groundId].bag.slots()==2 && sync()==motionBytes);
    auto &remote=replica.loot.at(groundId);
    CHECK(same(stored(remote.packs,Lumen),night) && same(stored(remote.packs,Lumen,1),flash));
    CHECK(!g.loot[groundId].bag[LumenShard] && !g.loot[groundId].bag[Torch]);
    Snapshot snapshot;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snapshot) && same(stored(snapshot.inspectedPacks,Lumen,1),flash));
    CHECK(move(g,Lumen,copy(0),sling));
    CHECK(same(b.gear.arms[Sling],night) && same(stored(g.loot[groundId].packs,Lumen),flash));
    CHECK(move(g,Lumen,store,cell(0)) && same(packed(g.carried[0],0),flash));
    CHECK(close(kg,b.load()) && !b.reserve());
    CHECK(g.command(0,{A::Close}));
    CHECK(move(g,Vesper,cell(12),back) && same(b.gear.arms[Back],ember));
    CHECK(sync()==motionBytes && !replica.loot.at(groundId).bag.slots());
    const int site=1;
    g.a[0].pos=world(g.bits).sites[site];
    CHECK(g.command(0,{A::Inspect,site}));
    finishSearch(g,0);
    g.loot[site].bag={};
    g.loot[site].packs={};
    // This case is in a new street. NPCs within 64 m have higher
    // bearing precision, so compare both sides of the move from here.
    const auto siteBytes=sync();
    CHECK(move(g,Lumen,cell(0),store));
    CHECK(sync()==siteBytes && same(stored(replica.loot[site].packs,Lumen),flash));
    CHECK(g.command(0,{A::Take,Lumen})); // occupied sling and back, so it goes to cargo
    CHECK(same(packed(g.carried[0],0),flash) && close(kg,b.load()));
    CHECK(move(g,Vesper,back,cell(12)));
    g.settle(0,true);
    reload(u);
    CHECK(same(stored(u.stored,Lumen),flash) && same(stored(u.stored,Vesper),ember));
    CHECK(same(u.gear.arms[Sling],night) && same(u.gear.arms[Holster],kite));
    CHECK(!u.stash[LumenShard] && !u.stash[Torch] && u.packed.empty());
    CHECK(move(g,Lumen,store,cell(0)) && move(g,Vesper,store,back));
    CHECK(g.command(0,{A::Deploy}));
    CHECK(g.command(1,{A::Deploy}));
    g.a[1].pos=g.a[0].pos;
    CHECK(g.command(0,{A::Abandon}));
    auto &body=g.loot.back();
    CHECK(body.bag[Lumen]==1 && body.bag[Kite]==1 && body.bag[Vesper]==1 && !body.bag[Torch]);
    CHECK(!body.bag[LumenShard] && !body.bag[VesperRibbon] && !body.bag[KiteSpark]);
    const auto pack=Pockets::storeKey(Hauler);
    CHECK(body.packs.get(pack) && same(body.packs.get(pack)->kitAt(0),flash) && same(stored(body.packs,Lumen),night));
    CHECK(same(stored(body.packs,Kite),kite) && same(stored(body.packs,Vesper),ember));
    CHECK(g.command(1,{A::Inspect,int(g.loot.size()-1)}));
    finishSearch(g,1);
    CHECK(move(g,Lumen,store,back,false,1));
    CHECK(same(g.p[1].gear.arms[Back],night) && same(body.packs.get(pack)->kitAt(0),flash));
    CHECK(move(g,Lumen,{P::StoredBag,0,pack},cell(0),false,1));
    g.settle(1,true);
    reload(g.user[1]);
    CHECK(same(stored(g.user[1].stored,Lumen),flash) && !body.bag[Lumen]);
}
void exchange() {
    Game g,replica;
    auto &u=g.user[0];
    auto &buyer=g.user[1];
    reset(u);
    reset(buyer);
    u.gear.arms[Sling]=night;
    u.gear.arms[Back]=flash;
    CHECK(move(g,Lumen,sling,store) && move(g,Lumen,back,store));
    Replication tx;
    CHECK(tx.refreshMarket(g,0) && receiveMarket(tx.market,replica,0));
    CHECK(same(stored(replica.user[0].stored,Lumen,1),flash));
    CHECK(g.command(0,{A::List,Lumen,120,copy(0)}));
    CHECK(same(stored(u.stored,Lumen),flash) && same(g.orders.at(0).kit,night));
    CHECK(tx.refreshMarket(g,1) && receiveMarket(tx.market,replica,1));
    CHECK(same(replica.orders.at(0).kit,night));
    auto broken=tx.market;
    broken.data.back()=KiteWisp; // invalid for Lumen. None (255) is the standard charge.
    CHECK(!receiveMarket(broken,replica,1) && same(replica.orders.at(0).kit,night));
    broken=tx.market;
    broken.data[broken.size-sizeof(Kit)]=Kite;
    CHECK(!receiveMarket(broken,replica,1));
    CHECK(g.command(0,{A::Cancel,1}));
    CHECK(same(stored(u.stored,Lumen,1),night));
    CHECK(g.command(0,{A::List,Lumen,129,copy(0)}));
    buyer.done=jobMask;buyer.shelves=paidShelves;buyer.syncStash();
    CHECK(buyer.stash.add(Lumen,31) && buyer.stash.add(Credits,200));
    CHECK(!g.command(1,{A::Purchase,2}) && g.orders.size()==1 && same(g.orders[0].kit,flash));
    CHECK(move(g,Lumen,store,sling,false,1));
    CHECK(g.command(1,{A::Purchase,2}) && g.orders.empty());
    CHECK(same(stored(buyer.stored,Lumen,30),flash) && same(stored(u.stored,Lumen),night));
    CHECK(tx.refreshMarket(g,1) && receiveMarket(tx.market,replica,1));
    CHECK(same(stored(replica.user[1].stored,Lumen,30),flash) && replica.orders.empty());
    int expected=u.stash[Credits]+g.traderOffer(1,Lumen)+g.traderOffer(1,LumenShard,0,night.recoverable());
    for (auto part:night.parts) if (part!=None) expected+=g.traderOffer(1,part);
    CHECK(!g.command(0,{A::Sell,Lumen,0,copy(0)}) && g.problem==Problem::QuoteChanged);
    CHECK(g.command(0,{A::Sell,Lumen,expected-u.stash[Credits],copy(0),{},0,0,None,1}) && u.stash[Credits]==expected);
    CHECK(u.stored.empty() && u.stash.slots()==expected && u.valid() && buyer.valid());
}
void magazines() {
    Game g;
    auto &u=g.user[0];
    Kit rifle{Lumen,{},12,Aurora};
    rifle.parts[coilSlot]=RedlineCoil;
    constexpr Slot mag{P::Mount,mount(Sling,9)};
    for (P source:{P::Store,P::Table}) {
        reset(u);
        CHECK(u.stash.add(Lumen) && (source==P::Store ? u.stash : u.table).add(QuickMag));
        u.stored.setKit(Pockets::storeKey(Lumen),rifle);
        Command c{A::Move,QuickMag,-1,{source,QuickMag},copy(0),0,0,Lumen};
        auto before=save(u);
        CHECK(g.transfer(0,c,true) && save(u)==before);
        CHECK(g.command(0,c));
        reload(u);
        auto fitted=stored(u.stored,Lumen);
        CHECK(fitted.has(QuickMag) && fitted.charge==10 && fitted.has(RedlineCoil));
        CHECK(u.stash[Aurora]==2 && !u.stash[LumenShard] && !u.table.slots());
        CHECK(move(g,Lumen,copy(0),sling) && same(u.gear.arms[Sling],fitted));
        CHECK(u.stash.add(WellMag) && move(g,WellMag,store,mag));
        const auto &arm=u.gear.arms[Sling];
        CHECK(arm.capacity()==18 && arm.charge==10 && arm.has(RedlineCoil) && u.stash[QuickMag]==1);
        CHECK(u.stash[Aurora]==2 && arm.ammo()==Aurora);
    }
    // Space for the detached magazine alone must not discard its extra rounds.
    reset(u);
    auto &arm=u.gear.arms[Sling];
    arm=rifle;
    arm.parts[9]=WellMag;
    arm.charge=uint8_t(arm.capacity());
    CHECK(u.stash.add(RailSlip,u.stash.capacity()-footprint(WellMag).area()));
    CHECK(!move(g,WellMag,mag,store) && arm.charge==18 && arm.has(WellMag));
    CHECK(!u.stash[Aurora] && !u.stash[WellMag]);
    CHECK(move(g,RailSlip,store,cell(0)));
    CHECK(move(g,WellMag,mag,store) && arm.charge==12 && !arm.has(WellMag));
    CHECK(u.stash[Aurora]==6 && u.stash[WellMag]==1);
    // An explicit empty frame cannot refill from those returns on equip.
    reset(u);
    arm=rifle;
    arm.charge=0;
    CHECK(u.stash.add(Aurora,12));
    CHECK(move(g,Lumen,sling,store));
    reload(u);
    CHECK(move(g,Lumen,copy(0),sling));
    CHECK(!arm.charge && arm.has(RedlineCoil) && arm.ammo()==Aurora && u.stash[Aurora]==12);
}
void workshop() {
    const std::array<Item,20> wired{DuskCoil,RedlineCoil,Flux,Reservoir,Drum,Flywheel,
        Echo,Gyro,Cascade,Glass,Lance,Stub,Spur,Walnut,Cradle,Strut,QuickMag,WellMag,SpineMag,HeelMag};
    const auto needs=[&](int id){return std::find(wired.begin(),wired.end(),id)!=wired.end();};
    for(int i=0;i<Count;++i)CHECK(requiresBench(i)==needs(i));
    Game g(1957);
    auto &u=g.user[0];
    reset(u);
    u.gear.arms[Sling]=night;
    u.gear.arms[Back]=Kit{Lumen,{},12};
    CHECK(u.stash.add(RedlineCoil,2) && u.table.add(DuskCoil) && u.table.add(Cable));
    const auto old=save(u);
    CHECK(old.find("CL01")<old.find("SORT"));
    reload(u);
    CHECK(u.stash[RedlineCoil]==2 && u.table[DuskCoil]==1 && same(u.gear.arms[Sling],night));
    CHECK(move(g,DuskCoil,{P::Table,DuskCoil},store));
    CHECK(move(g,Cable,{P::Table,Cable},store));
    CHECK(move(g,RedlineCoil,store,cell(0)));
    CHECK(u.stash.add(Lumen) && move(g,Lumen,store,cell(12)));
    CHECK(u.stash.add(Laser) && move(g,Laser,store,cell(3)));
    CHECK(g.command(0,{A::Deploy}));
    auto &gear=g.p[0].gear;
    const Slot active{P::Mount,mount(Sling,coilSlot)},other{P::Mount,mount(Back,coilSlot)};
    for(Slot dest:{cell(8),ground,other,back}) {
        CHECK(!move(g,DuskCoil,active,dest) && g.problem==Problem::Workbench);
    }
    for(Slot dest:{sling,back,active,other,equip}) {
        CHECK(!move(g,RedlineCoil,cell(0),dest) && g.problem==Problem::Workbench);
    }
    for(Slot dest:{back,cell(12)}) {
        Command fit{A::Move,RedlineCoil,-1,cell(0),dest,0,0,Lumen};
        const auto before=state(g,0);
        CHECK(!g.transfer(0,fit,true) && !g.command(0,fit) && g.problem==Problem::Workbench);
        CHECK(before==state(g,0));
    }
    CHECK(!move(g,Oracle,{P::Mount,mount(Sling,0)},ground) && g.problem==Problem::Workbench);
    CHECK(move(g,Laser,cell(3),{P::Mount,mount(Back,4)}) && gear.arms[Back].has(Laser));
    CHECK(move(g,RedlineCoil,cell(0),cell(6)) && move(g,RedlineCoil,cell(6),ground));
    CHECK(g.command(0,{A::Inspect,int(g.loot.size())-1}));
    CHECK(move(g,RedlineCoil,store,cell(6)) && same(gear.arms[Sling],night));
    CHECK(move(g,Lumen,sling,back) && same(gear.arms[Back],night));
}
void savedBuilds() {
    Game g;
    auto &u=g.user[0];
    reset(u);
    u.gear.arms[Sling]=flash;
    u.gear.arms[Back]=night;
    auto cmd=[&](Action op,Slot s,int slot=0) {
        Command c{op,slot};
        c.from=s;
        c.original=u.weapon(s);
        c.build.frame=c.original.frame;
        c.build.parts=c.original.parts;
        return c;
    };
    auto record=cmd(A::SaveBuild,sling);
    record.build.name={'H','O','T',' ','1'};
    const auto before=save(u);
    CHECK(g.workshopCommand(0,record,true) && save(u)==before);
    CHECK(g.command(0,record) && u.builds[0]==record.build);
    auto bad=record;
    bad.k=1;
    CHECK(!g.command(0,bad)); // duplicate name and frame
    bad.build.name[2]='\n';
    CHECK(!g.command(0,bad));
    bad.build.name.fill('x');
    CHECK(!g.command(0,bad));
    bad=record;
    bad.build.parts=night.parts;
    CHECK(!g.command(0,bad)); // cannot save a fabricated build
    CHECK(u.stash.add(Courier) && u.stash.add(Lumen,2));
    const auto bag=Pockets::storeKey(Courier);
    const Slot nested{P::StoredBag,1,bag};
    CHECK(move(g,Lumen,back,nested));
    CHECK(same(u.weapon(nested),night));
    auto apply=cmd(A::Refit,nested);
    apply.build=u.builds[0];
    CHECK(!g.command(0,apply) && g.problem==Problem::Missing);
    // Never strip the sling. Source loose parts from all three inventories.
    CHECK(u.stash.add(Prism) && u.table.add(Flux) && u.stash.add(Echo));
    u.gear.set(readyCount,Surge);
    CHECK(u.spares()[Surge]==1 && u.spares()[RedlineCoil]==0);
    const auto shortOne=save(u);
    CHECK(!g.command(0,apply) && g.problem==Problem::Missing && save(u)==shortOne);
    CHECK(u.table.add(RedlineCoil) && u.stash.add(DuskCoil));
    const auto serialized=save(u);
    CHECK(serialized.find("WB01")<serialized.find("CL01") && serialized.find("CL01")<serialized.find("SORT"));
    reload(u);
    CHECK(g.workshopCommand(0,apply,true) && save(u)==serialized);
    CHECK(g.command(0,apply));
    const auto built=u.weapon(nested);
    CHECK(built.parts==flash.parts && built.charge==12 && built.spent==4 && u.stash[LumenShard]==1);
    CHECK(same(u.weapon(sling),flash) && same(u.weapon(copy(0)),Kit{Lumen}));
    CHECK(!u.spares()[Prism] && !u.spares()[Flux] && !u.spares()[Surge] && !u.spares()[RedlineCoil]);
    CHECK(u.stash[DuskCoil]==2 && u.stash[Glass]==1 && u.stash[Oracle]==1 && u.stash[Hush]==1);
    CHECK(!g.command(0,apply) && g.problem==Problem::Missing); // stale snapshot
    reload(u);
    CHECK(same(u.weapon(nested),built) && u.builds[0]==record.build);
    CHECK(u.stash.add(Aurora,3));
    auto load=cmd(A::BenchLoad,nested,Aurora);
    CHECK(g.command(0,load) && u.weapon(nested).charge==3 && u.weapon(nested).ammo()==Aurora);
    CHECK(!u.stash[Aurora] && u.stash[LumenShard]==12 && !u.weapon(nested).spent);
    auto swap=cmd(A::Refit,copy(1));
    swap.build.parts[coilSlot]=DuskCoil;
    CHECK(g.command(0,swap) && u.weapon(copy(1)).has(DuskCoil) && !u.weapon(copy(0)).has(DuskCoil));
    CHECK(!g.command(0,swap));
    // A preset persists beyond loss of the original. Its removal is a
    // distinct operation and may never delete a physical fitting.
    Command erase{A::ForgetBuild,0};
    erase.build=u.builds[0];
    CHECK(g.command(0,{A::Deploy}));
    for(auto c:{apply,load,record,erase})CHECK(!g.command(0,c) && g.problem==Problem::Workbench);
    g.settle(0,false);
    reload(u);
    CHECK(u.builds[0]==record.build && same(u.weapon(copy(1)),Kit{Lumen,swap.build.parts}));
    CHECK(g.command(0,erase) && !g.command(0,erase));
    CHECK(u.builds==BuildBook{} && save(u).find("WB01")==string::npos && u.weapon(copy(1)).has(DuskCoil));
    // No space to return the old parts. Roll back the *whole* strip.
    reset(u);
    u.gear.arms[Sling]=night;
    CHECK(u.stash.add(Lumen,u.stash.capacity()/footprint(Lumen).area()));
    auto strip=cmd(A::Refit,sling);
    strip.build.parts={};
    const auto full=save(u);
    CHECK(!g.command(0,strip) && g.problem==Problem::NoRoom && save(u)==full);
    for(auto where:{Slot{P::Wear,9999},Slot{P::Ground,0},Slot{P::StoredBag,99,bag},copy(400)})
        CHECK(u.weapon(where).frame==None);
}
void legacyWindings() {
    // Exercise a pre-mod save, with the former settings on both long guns.
    Profile u;
    reset(u);
    u.gear.arms[Sling]=Kit{Lumen,{},9};
    u.gear.arms[Back]=Kit{Keel,{},3};
    auto plain=save(u);
    CHECK(plain.find("CL01")==string::npos);
    u.gear.arms[Sling].parts[coilSlot]=DuskCoil;
    u.gear.arms[Back].parts[coilSlot]=RedlineCoil;
    auto bytes=save(u);
    CHECK(bytes.size()==plain.size());
    int changed=0;
    uint32_t h=2166136261u;
    for(size_t i=0;i<bytes.size()-4;++i) {
        if(bytes[i]!=plain[i]) {
            ++changed;
            CHECK(!plain[i] && uint8_t(bytes[i])==128+changed);
            bytes[i]=char(changed);
        }
        h=(h^uint8_t(bytes[i]))*16777619u;
    }
    CHECK(changed==2);
    bytes.replace(bytes.size()-4,4,reinterpret_cast<const char*>(&h),4);
    std::istringstream stream(bytes,std::ios::binary);
    Profile v;
    CHECK(readProfile(stream,v) && save(v)==plain && !v.stash[DuskCoil] && !v.stash[RedlineCoil]);
}
void badRecords() {
    Pockets data;
    Bag bag{};
    CHECK(bag.add(Lumen,2));
    data.setKit(Pockets::storeKey(Lumen),night);
    data.setKit(Pockets::storeKey(Lumen,1),flash);
    CHECK(data.valid(bag));
    vector<uint8_t> bytes;
    data.encode(bytes);
    auto reject=[&](const vector<uint8_t> &v,size_t n) {
        size_t at=0;
        Pockets old;
        old.setKit(Pockets::storeKey(Lumen),night);
        old.setKit(Pockets::storeKey(Lumen,1),flash);
        CHECK(!old.decode(v.data(),n,at) && !at && old.kits.size()==2 && same(stored(old,Lumen),night));
    };
    for (size_t n=0;n<bytes.size();n++) reject(bytes,n);
    auto bad=bytes;
    for(int val:{3,127,131,152,156,255}) {
        bad.back()=uint8_t(val); // Invalid legacy mode, tag, coil index or fraction.
        reject(bad,bad.size());
    }
    bad=bytes;
    bad[bad.size()-2]=KiteWisp;
    reject(bad,bad.size());
    bad=bytes;
    bad[bad.size()-3]=255; // Overfilled magazine
    reject(bad,bad.size());
    bad=bytes;
    bad[13]=Liner;
    reject(bad,bad.size());
    bad=bytes;
    bad[12]=Vesper;
    reject(bad,bad.size());
    bad=bytes;
    std::copy_n(bytes.begin()+8,4,bad.begin()+12+coilSlot+4);
    reject(bad,bad.size());
    data.kits.emplace(Pockets::storeKey(Lumen,2),night);
    CHECK(!data.valid(bag));
    data.kits.clear();
    data.setKit(Pockets::storeKey(Lumen),ember);
    CHECK(!data.valid(bag));
    data.kits.clear();
    data.setKit(Pockets::cellKey(0),night);
    CHECK(!data.valid(Loadout{}));
    data.kits.clear();
    CHECK(bag.add(Courier));
    auto &inner=data.nodes.try_emplace(Pockets::storeKey(Courier),Courier).first->second;
    inner.set(0,Lumen,false,0,0,1,night);
    CHECK(data.valid(bag));
    inner.kits[0]=ember;
    CHECK(!data.valid(bag));
    bytes.clear();
    data.encode(bytes);
    reject(bytes,bytes.size());
}
void allBuilds() {
    Game g;
    auto &u=g.user[0];
    int count=0;
    for (Item f:{Lumen,Vesper,Kite})
    for (Item payload:{None,rareAmmo(f)})
    for (Item a:{None,Prism,Oracle})
    for (Item b:{None,Reservoir,Flux})
    for (Item c:{None,Hush,Surge})
    for (Item d:{None,Glass,Echo})
    for (Item e:{None,Torch}) {
        Kit kit{f,{a,b,c,d,e},0,payload};
        if (!kit.valid()) continue;
        reset(u);
        kit.charge=uint8_t(count%3==0 ? 0 : count%3==1 ? 3 : kit.capacity());
        const int i=fits(f);
        u.gear.arms[i]=kit;
        u.gear.active=i;
        CHECK(u.stash.add(ammoFor(f),24));
        CHECK(move(g,f,{P::Wear,i},store));
        reload(u);
        CHECK(move(g,f,store,cell(0),true));
        CHECK(close(u.gear.weight(),items[Hauler].kg+items[f].kg+kit.extraWeight()));
        CHECK(move(g,f,cell(0),{P::Wear,i}));
        CHECK(same(u.gear.arms[i],kit));
        CHECK(move(g,f,{P::Wear,i},store) && move(g,f,store,equip));
        CHECK(same(u.gear.arms[i],kit) && u.stash[ammoFor(f)]==24);
        ++count;
    }
    CHECK(count==308);
    std::cout<<count<<" fitted builds survived storage, rotation, equipping and save/load\n";
}
}
int main() {
    try {
        sameModel();
        bagsAndResize();
        limits();
        field();
        exchange();
        magazines();
        workshop();
        savedBuilds();
        legacyWindings();
        badRecords();
        allBuilds();
    } catch (const std::exception &e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
