#include "equipped.hpp"
#include "search-fixture.hpp"
#include "net.hpp"
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>

using namespace dc;
using P=Place;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#expr); } while(false)

namespace {
constexpr Slot stock{P::Store},equip{P::Equip},body{P::Wear,Body},pack{P::Wear,Backpack};
constexpr Slot cell(int i) { return {P::Cell,readyCount+i}; }
constexpr auto key=Pockets::storeKey;
string bytes(const Profile &u) {
    std::ostringstream out;
    CHECK(writeProfile(out,u));
    return out.str();
}
void roundTrip(Profile &u) {
    string before=bytes(u);
    CHECK(before.substr(0,4)=="DC17");
    std::istringstream in(before);
    Profile restored;
    CHECK(readProfile(in,restored) && bytes(restored)==before);
    u=std::move(restored);
}
bool move(Game &g,Item k,Slot from,Slot to,bool rotate=false,int id=0) {
    int site=g.a[id].hp>0 ? g.p[id].opened : -1;
    Command c{Action::Move,k,site,from,to,uint8_t(rotate)};
    auto before=bytes(g.user[id]);
    bool preview=g.transfer(id,c,true);
    CHECK(bytes(g.user[id])==before);
    bool committed=g.command(id,c);
    CHECK(committed==preview && g.user[id].valid() && g.carried[id].valid(g.p[id].gear));
    if (!committed) CHECK(bytes(g.user[id])==before);
    return committed;
}
void swapAndNest() {
    Game g;
    equipWorkshopTest(g.user[0]);
    auto &u=g.user[0];
    auto &l=u.gear;
    CHECK(u.stash.add(Weave,2));
    u.stored.setLoss(key(Weave,0),9);
    u.stored.setLoss(key(Weave,1),46);
    u.stored.setLoss(key(Weave,2),92);
    CHECK(!move(g,Weave,{P::Store,Weave,3},equip));
    CHECK(move(g,Weave,{P::Store,Weave,1},equip));
    CHECK(l.condition(Body)==54 && u.stored.lossAt(key(Weave,1))==92);
    CHECK(move(g,Weave,stock,body));
    CHECK(l.condition(Body)==91 && u.stored.lossAt(key(Weave,0))==46 && u.stored.lossAt(key(Weave,1))==92);
    CHECK(move(g,Weave,{P::Store,Weave,1},cell(0),true));
    CHECK(move(g,Weave,cell(0),body));
    CHECK(l.loss[readyCount]==9 && l.turned(readyCount) && l.condition(Body)==8);
    CHECK(!move(g,Weave,cell(0),cell(0))); // Too tall for the two-row Courier.
    CHECK(move(g,Survey,stock,equip));
    CHECK(move(g,Weave,cell(0),cell(0)));
    CHECK(move(g,Weave,stock,cell(2)));
    CHECK(move(g,Weave,cell(0),cell(2)));
    CHECK(l.loss[readyCount]==46 && l.loss[readyCount+2]==9);
    const Slot inner{P::StoredBag,0,key(Courier,0)};
    CHECK(move(g,Weave,cell(0),inner,true));
    CHECK(move(g,Courier,stock,pack));
    CHECK(l.loss[readyCount]==46 && u.stored.get(key(Survey,0))->loss[2]==9);
    roundTrip(u);
    CHECK(move(g,Survey,stock,pack));
    CHECK(move(g,Courier,stock,cell(0)));
    const Slot nested{P::CarriedBag,0,Pockets::cellKey(readyCount)};
    CHECK(move(g,Weave,nested,body));
    CHECK(l.condition(Body)==54 && u.packed.get(nested.bag)->loss[0]==92);
    roundTrip(u);
    CHECK(g.command(0,{Action::Unload}));
    CHECK(u.stored.get(inner.bag)->loss[0]==92 && u.stored.lossAt(key(Weave,0))==9);
    CHECK(move(g,Weave,body,stock));
    CHECK(u.stored.lossAt(key(Weave,1))==46 && l.wornLoss[1]==0);
    roundTrip(u);

    // Shrinking a bag relocates anchors, never their identity.
    Loadout compact;
    compact.worn[Backpack-Head]=Hauler;
    compact.set(readyCount+14,Shell,false,73);
    CHECK(compact.valid());
    compact.worn[Backpack-Head]=Courier;
    std::array<int,cellCount> moved;
    CHECK(compact.compact(&moved) && compact.valid());
    CHECK(compact.loss[moved[readyCount+14]]==73 && !compact.loss[readyCount+14]);
}
void corpseAndMarket() {
    Game g;
    equipWorkshopTest(g.user[0]);
    equipWorkshopTest(g.user[1]);
    auto &l=g.user[0].gear;
    l.worn[Head-Head]=Shell;
    l.wornLoss[0]=58;
    l.set(readyCount,Shell,false,14);
    l.set(readyCount+2,Shell,false,100);
    CHECK(g.command(0,{Action::Deploy}) && g.command(1,{Action::Deploy}));
    g.a[1].pos=g.a[0].pos;
    CHECK(g.command(0,{Action::Abandon}));
    int site=int(g.loot.size())-1;
    auto &pile=g.loot[site];
    CHECK(pile.bag[Shell]==1 && pile.packs.valid(pile.bag));
    const auto cargo=key(Courier,0);
    const auto *bag=pile.packs.get(cargo);
    CHECK(bag && bag->cells[0]==Shell && bag->loss[0]==14 && bag->cells[2]==Shell && bag->loss[2]==100);
    CHECK(pile.packs.lossAt(key(Shell,0))==58);
    CHECK(g.command(1,{Action::Inspect,site}));
    finishSearch(g,1);
    Snapshot snap;
    CHECK(decodeSnapshot(encodeSnapshot(g,1),snap));
    CHECK(snap.inspectedPacks.damage==pile.packs.damage);
    CHECK(move(g,Shell,{P::StoredBag,2,cargo},equip,false,1));
    CHECK(g.p[1].gear.condition(Head)==0 && pile.packs.lossAt(key(Shell,0))==58);
    CHECK(move(g,Shell,{P::StoredBag,0,cargo},cell(0),false,1));
    CHECK(decodeSnapshot(encodeSnapshot(g,1),snap));
    CHECK(snap.player.gear.wornLoss[0]==100 && snap.player.gear.loss[readyCount]==14);
    CHECK(move(g,Shell,cell(0),{P::Ground},false,1));
    CHECK(g.loot.back().packs.lossAt(key(Shell,0))==14);
    CHECK(g.command(1,{Action::Inspect,int(g.loot.size())-1}));
    finishSearch(g,1);
    CHECK(move(g,Shell,stock,cell(0),false,1));
    g.settle(1,true);
    auto &u=g.user[1];
    CHECK(u.gear.condition(Head)==0 && u.stored.lossAt(key(Shell,1))==14);
    roundTrip(u);
    CHECK(g.command(1,{Action::List,Shell,45,{P::Store,Shell,1}}));
    CHECK(g.orders.back().loss==14 && u.stored.damage.empty());
    CHECK(g.command(0,{Action::Purchase,g.orders.back().id}));
    CHECK(g.user[0].stored.lossAt(key(Shell,1))==14);
    CHECK(g.command(0,{Action::List,Shell,45,{P::Store,Shell,1}}));
    CHECK(g.command(0,{Action::Cancel,g.orders.back().id}));
    CHECK(g.user[0].stored.lossAt(key(Shell,1))==14 && g.user[0].valid());
}
void codec() {
    Bag stock{};
    stock.add(Survey);
    stock.add(Visor,3);
    Pockets p;
    auto &grid=p.nodes.try_emplace(key(Survey,0),Survey).first->second;
    grid.set(0,Carapace,true,0,71);
    p.setLoss(key(Visor,0),100);
    p.setLoss(key(Visor,2),41);
    CHECK(p.valid(stock));
    vector<uint8_t> data;
    p.encode(data);
    CHECK(data.size()==27);
    Pockets out;
    size_t at=0;
    CHECK(out.decode(data.data(),data.size(),at) && at==data.size() && out.valid(stock));
    CHECK(out.damage==p.damage && out.get(key(Survey,0))->loss[0]==71);
    auto reject=[&](vector<uint8_t> bytes) {
        size_t offset=0;
        CHECK(!out.decode(bytes.data(),bytes.size(),offset) && offset==0);
        CHECK(out.damage==p.damage && out.get(key(Survey,0))->loss[0]==71);
    };
    for (size_t n=0;n<data.size();++n) reject(vector<uint8_t>(data.begin(),data.begin()+n));
    for (int bad : {0,101,255}) {
        auto d=data;
        d[12]=uint8_t(bad); reject(d);
        d=data; d.back()=uint8_t(bad); reject(d);
    }
    auto bad=data;
    bad[11]=Cable; reject(bad);
    bad=data; bad[22]=0; reject(bad); // Duplicate ordinal.
    bad=data; bad[25]=0xff; reject(bad);
    CHECK(!p.removeEmpty(stock,Visor,3));
    CHECK(p.removeEmpty(stock,Visor,0) && p.lossAt(key(Visor,0))==41 && p.damage.size()==1);
    p.setLoss(key(Visor,2),15); CHECK(!p.valid(stock)); p.setLoss(key(Visor,2),0);
    p.setLoss(key(Survey,0),1); CHECK(!p.valid(stock)); p.setLoss(key(Survey,0),0);
    grid.loss[2]=10; CHECK(!p.valid(stock)); grid.loss[2]=0;
    Profile u;
    u.gear.loss[0]=1; CHECK(!u.valid()); u.gear.loss[0]=0;
    u.gear.worn[Body-Head]=None;
    u.gear.wornLoss[1]=1; CHECK(!u.valid());
    u.gear.worn[Body-Head]=Weave;
    u.gear.wornLoss[1]=101; CHECK(!u.valid());
}
void conservation() {
    Game g;
    auto &u=g.user[0];
    u.gear.clearGear();
    u.done=jobMask;
    u.shelves=paidShelves;
    u.emptyStash();
    for (int k=Satchel;k<=Hauler;++k) u.stash[k]=3;
    for (int k=Shell;k<=Carapace;++k) {
        u.stash[k]=5;
        for (int i=0;i<5;++i) u.stored.setLoss(key(Item(k),i),i*25);
    }
    CHECK(u.stash.arrange());
    std::mt19937 random(471);
    int accepted=0;
    for (int trial=0;trial<=2048;++trial) {
        // Count each physical copy once, wherever the last move left it.
        // Iteration over the flat bag forest also catches detached children.
        vector<std::pair<Item,Slot>> sources;
        vector<Slot> grids;
        int packs[4]{}, armour[4][5]{};
        auto add=[&](Item k,Slot s,int wear) {
            if (k==None) return;
            sources.emplace_back(k,s);
            if (isPack(k)) ++packs[k-Satchel];
            else {
                CHECK(isArmour(k) && wear>=0 && wear<=100 && wear%25==0);
                ++armour[k-Shell][wear/25];
            }
        };
        for (int k=0;k<Count;++k) for (unsigned i=0;i<u.stash[k];++i) {
            auto id=key(Item(k),i);
            add(Item(k),{P::Store,k,i},u.stored.lossAt(id));
            if (isPack(k)) grids.push_back({P::StoredBag,-1,id});
        }
        for (int i=Head;i<WearCount;++i)
            add(u.gear.wear(i),{P::Wear,i},i<=Body ? u.gear.wornLoss[i-Head] : 0);
        for (int i=readyCount;i<cellCount;++i) {
            add(u.gear.cells[i],{P::Cell,i},u.gear.loss[i]);
            if (isPack(u.gear.cells[i])) grids.push_back({P::CarriedBag,-1,Pockets::cellKey(i)});
        }
        for (P where:{P::StoredBag,P::CarriedBag})
            for (auto &[id,grid]:(where==P::StoredBag ? u.stored : u.packed).nodes) {
                grids.push_back({where,-1,id});
                for (int i=0;i<grid.capacity();++i) add(grid.cells[i],{where,i,id},grid.loss[i]);
            }
        for (int n:packs) CHECK(n==3);
        for (auto &series:armour) for (int n:series) CHECK(n==1);
        if (trial==2048) break;
        auto [k,from]=sources[random()%sources.size()];
        Slot to=equip;
        switch (random()%10) {
        case 0: to={P::Auto}; break;
        case 1: case 2: to=stock; break;
        case 3: to={P::Wear,fits(k)}; break;
        case 4: to=cell(int(random()%maxCargo)); break;
        case 5: to=from; break;
        case 6: case 7: case 8: if (!grids.empty()) to=grids[random()%grids.size()]; break;
        }
        accepted+=move(g,k,from,to,(random()&1)!=0);
        if (trial%73==3) roundTrip(u);
    }
    CHECK(accepted>500 && accepted<1800);
}
}
int main() {
    try {
        swapAndNest();
        corpseAndMarket();
        codec();
        conservation();
        std::cout<<"Armour condition follows individual copies through storage, raids and trade.\n";
    } catch (const std::exception &e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
