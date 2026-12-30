#include "facilities.hpp"
#include "locks.hpp"
#include "net.hpp"
#include <sstream>
#include <iostream>
#include <stdexcept>
using namespace dc;
namespace f=dc::facility;
namespace {
int current=-1;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string(__func__)+" line "+std::to_string(__LINE__)+" order "+std::to_string(current)+" " #x);}while(0)
constexpr uint32_t start=1700000000;
std::string save(const Profile &u) {
    std::ostringstream out;
    CHECK(u.valid() && writeProfile(out,u));
    return out.str();
}
Profile load(const Profile &u) {
    std::string bytes=save(u);
    std::istringstream in(bytes);
    Profile restored;
    CHECK(readProfile(in,restored) && save(restored)==bytes);
    return restored;
}
bool process(Profile &u,Command c,uint32_t stamp=start) {
    Problem error=Problem::Generic;
    const auto before=save(u);
    bool success=f::transact(u,c,stamp,error);
    CHECK(success || before==save(u));
    return success;
}
Profile prepared() {
    Profile u;
    u.emptyStash();
    u.done=jobMask;
    u.syncStash();
    u.xp[3]=searchMastery;
    u.facilities.tiers.fill(3);
    u.facilities.power=48;
    return u;
}
void furnish(Profile &u,const f::Plan &p,int choice=0) {
    if(p.fee)CHECK(u.stash.add(Credits,p.fee));
    for(auto cost:p.input)if(cost.units) {
        const Item k=cost.item==None?f::organs[choice]:cost.item;
        CHECK(u.stash.add(k,cost.units));
        if(cost.recovered) {
            for(unsigned i=0;i<std::size(f::salvage);++i)
                if(f::salvage[i]==k)u.facilities.recovered[i]+=cost.recovered;
            CHECK(f::salvaged(u.facilities,k)>=cost.recovered);
        }
    }
    if(p.restore) {
        CHECK(u.stash.add(p.out));
        u.stored.setLoss(Pockets::storeKey(p.out),72);
    }
}
void tree() {
    auto u=prepared();
    u.facilities={};
    for(int i=0;i<f::orders;++i) {
        current=i;
        const auto &p=f::plans[i];
        CHECK((i<f::upgrades)==p.build() && p.minutes>0 && p.station<f::Stations);
        CHECK(p.build() || (p.count>0 && isItem(p.out) && !roomKey(p.out)));
        u.emptyStash();u.stored={};
        furnish(u,p);
        while(u.facilities.power<p.power) {
            CHECK(u.stash.add(MatMarrow));
            CHECK(process(u,{Action::Refuel}));
        }
        const int energy=u.facilities.power;
        CHECK(f::check(u,i,0,start)==f::Block::Clear);
        CHECK(process(u,{Action::StartBatch,i}));
        u=load(u);
        CHECK(!u.stash.slots());
        CHECK(!process(u,{Action::StartBatch,i}));
        CHECK(u.facilities.power==energy-p.power);
        CHECK(!process(u,{Action::CollectBatch,i},start+p.minutes*60-1));
        CHECK(process(u,{Action::CollectBatch,i},start+p.minutes*60));
        u=load(u);
        CHECK(!process(u,{Action::CollectBatch,i},start+p.minutes*60));
        if(p.build())CHECK(u.facilities.tiers[p.station]==p.tier);
        else CHECK(u.stash[p.out]==p.count);
        if(p.restore)CHECK(u.stored.lossAt(Pockets::storeKey(p.out))==72-p.restore);
    }
    CHECK(u.facilities.room()==96 && u.facilities.capacity()==48);
}
// No station may be the only source of its own prerequisites. Seed the
// dependency check with actual unlocked searches, without trader loans or
// key-room bonuses. Check quantities, timing and job gates separately in tree().
void sources() {
    auto g=std::make_unique<Game>(5027);
    std::bitset<Count> found;
    for(int district:mapSize::rotation) {
        CHECK(g->selectDistrict(district));
        for(int run=0;run<24;++run) {
            g->reset();
            const auto &sites=world(g->bits).sites;
            for(size_t j=0;j<sites.size();++j) {
                if(locks::restricted(sites[j],g->bits))continue;
                const auto &bag=g->loot[j].bag;
                for(int k=0;k<Count;++k)if(bag[k])found.set(k);
            }
            for(HorrorKind kind:{HorrorKind::Rasp,HorrorKind::Venin,HorrorKind::Halo,HorrorKind::Canker}) {
                Bag bag;
                g->rollRemains(bag,kind);
                for(int k=0;k<Count;++k)if(bag[k])found.set(k);
            }
        }
    }
    for(Item k:f::salvage)CHECK(found[k]);
    for(Item k:f::organs)CHECK(found[k]);
    for(int k=MatLoom;k<=MatVice;++k) {
        CHECK(std::string(f::source(Item(k)))!="Unpack into the stash");
        if(reusableTool(k))CHECK(found[k]);
    }
    f::State state;
    std::bitset<f::orders> possible;
    for(;;) {
        const auto before=possible;
        for(int n=0;n<f::orders;++n) {
            const auto &p=f::plans[n];
            if(possible[n])continue;
            bool ok=p.build()?state.tiers[p.station]+1==p.tier:state.tiers[p.station]>=p.tier;
            for(auto dep:p.before)if(dep.tier)ok&=state.tiers[dep.at]>=dep.tier;
            if(p.power)ok&=state.capacity()>=p.power && found[MatMarrow];
            for(auto cost:p.input)if(cost.units && cost.item!=None)ok&=found[cost.item];
            for(auto tool:p.tool)if(tool!=None)ok&=found[tool];
            if(p.restore)ok&=found[p.out];
            if(!ok)continue;
            if(p.build())++state.tiers[p.station];
            else found.set(p.out);
            possible.set(n);
        }
        if(before==possible)break;
    }
    for(int n=0;n<f::orders;++n) {
        current=n;
        CHECK(possible[n]);
    }
    for(int k=MatLoom;k<=MatVice;++k)CHECK(found[k]);
}
void storage() {
    auto u=prepared();
    for(int k=MatLoom;k<=GuardKey;++k) {
        CHECK(u.stash.add(k,maxStack(k)));
        CHECK(u.table.add(k,maxStack(k)));
    }
    u=load(u);
    CHECK(process(u,{Action::StoreParts}));
    CHECK(u.facilities.used() && u.stash[RescueKey]==1 && !u.stash[MatLoom]);
    u=load(u);
    CHECK(u.stash.add(KilnLung,2));
    CHECK(u.table.add(KilnLung,3));
    u=load(u);
    for(int k=MatLoom;k<=MatVice;++k) {
        CHECK(process(u,{Action::WithdrawParts,k}));
        CHECK(u.stash[k]==maxStack(k));
    }
    CHECK(!u.facilities.used());
    u=prepared();
    CHECK(u.stash.add(MatFilter,500));
    CHECK(process(u,{Action::StoreParts}));
    CHECK(u.facilities.used()==96 && u.stash[MatFilter]==20);
    CHECK(!process(u,{Action::StoreParts}));
    u=load(u);
    CHECK(u.facilities.locker[MatFilter-MatLoom]==480);
    u=prepared();
    CHECK(u.stash.add(MatCloth) && process(u,{Action::StoreParts}));
    CHECK(process(u,{Action::StartBatch,f::upgrades}));
    CHECK(u.stash.add(Tape,u.stash.capacity()*maxStack(Tape)));
    CHECK(!process(u,{Action::CollectBatch,f::upgrades},start+200));
    u=load(u);
    CHECK(u.stash.pullStack(Tape,4) && process(u,{Action::CollectBatch,f::upgrades},start+201));
    CHECK(u.stash[Bandage]==2);
}
int recipe(Item k,Item ingredient=None) {
    for(int n=f::upgrades;n<f::orders;++n) {
        const auto &p=f::plans[n];
        if(p.out!=k)continue;
        if(ingredient==None)return n;
        for(auto cost:p.input)if(cost.item==ingredient)return n;
    }
    throw std::runtime_error("Recipe missing");
}
void guardrails() {
    Profile u;
    CHECK(!process(u,{Action::StartBatch,-1}) && !process(u,{Action::CollectBatch,300}));
    CHECK(!process(u,{Action::Refuel}));
    CHECK(!process(u,{Action::StartBatch,2}));
    CHECK(!process(u,{Action::StartBatch,0}));
    u=prepared();
    // Loaded, tapped or fitted weapons and full bags are never implicit donors.
    auto n=recipe(Vesper,Lumen);
    furnish(u,f::plans[n]);
    for(Kit k:{Kit{Lumen,{},1},Kit{Lumen,{Prism}},Kit{Lumen,{},1,None,3}}) {
        u.stored.setKit(Pockets::storeKey(Lumen),k);
        CHECK(!process(u,{Action::StartBatch,n}));
    }
    CHECK(u.stash.add(Lumen) && process(u,{Action::StartBatch,n}));
    CHECK(u.stored.kitAt(Pockets::storeKey(Lumen)).spent==3);
    u=prepared();
    n=recipe(MatCloth,Courier);
    furnish(u,f::plans[n]);
    auto &inside=u.stored.nodes.emplace(Pockets::storeKey(Courier),Pocket{Courier}).first->second;
    inside.set(0,Water);
    CHECK(!process(u,{Action::StartBatch,n}));
    CHECK(u.stash.add(Courier) && process(u,{Action::StartBatch,n}));
    CHECK(u.stored.contains(Water));
    u=prepared();
    const int crank=recipe(MatMarrow);
    furnish(u,f::plans[crank],3);
    CHECK(!process(u,{Action::StartBatch,crank,0}));
    CHECK(!process(u,{Action::StartBatch,crank,4}));
    CHECK(process(u,{Action::StartBatch,crank,3}));
    CHECK(!u.stash[SumpMucus]);
    u=prepared();
    u.facilities.power=0;
    const int n1=recipe(MatBush);
    furnish(u,f::plans[n1]);
    CHECK(!process(u,{Action::StartBatch,n1}));
    CHECK(u.stash.add(MatMarrow) && process(u,{Action::Refuel}));
    CHECK(process(u,{Action::StartBatch,n1}) && u.facilities.power==5);
    u.facilities.batches[0].order=255;
    CHECK(!u.valid());
}
void loans() {
    auto u=prepared();
    const int gun=recipe(Kite),sight=recipe(Prism);
    furnish(u,f::plans[gun]);
    furnish(u,f::plans[sight]);
    CHECK(process(u,{Action::StartBatch,gun}));
    CHECK(f::check(u,sight,0,start)==f::Block::Tool);
    CHECK(!process(u,{Action::StartBatch,sight}));
    CHECK(u.stash.add(MatGauge));
    CHECK(process(u,{Action::StartBatch,sight}) && !u.stash[MatGauge]);
    CHECK(f::powered(u.facilities,start)==2);
    u=load(u);
    CHECK(process(u,{Action::CollectBatch,sight},start+9999));
    CHECK(u.stash[Prism] && u.stash[MatGauge] && f::powered(u.facilities,start+9999)==0);
    CHECK(process(u,{Action::CollectBatch,gun},start+9999));
    CHECK(u.stash[MatGauge]==1 && u.stash[Kite]);
}
void gameLoop() {
    Game g;
    auto &u=g.user[0];
    const int n=recipe(Bandage);
    CHECK(g.command(0,{Action::StartBatch,n}));
    CHECK(g.command(0,{Action::Deploy}));
    CHECK(!g.command(0,{Action::CollectBatch,n}));
    CHECK(g.p[0].gear.capacity()>0);
    g.p[0].gear.set(readyCount,MatPlate,false,0,3);
    g.settle(0,true);
    CHECK(f::salvaged(u.facilities,MatPlate)==3);
    u=load(u);
    const int bandages=u.stash[Bandage];
    u.facilities.batches[f::hand].due=f::now()-1;
    CHECK(g.command(0,{Action::CollectBatch,n}) && u.stash[Bandage]==bandages+2);
    CHECK(!g.command(0,{Action::CollectBatch,n}));
    Replication tx;
    CHECK(tx.refreshMarket(g,0));
    Game client;
    CHECK(receiveMarket(tx.market,client,0));
    CHECK(save(client.user[0])==save(u));
}
}
int main() {
    try {
        tree();sources();storage();guardrails();loans();gameLoop();
        std::cout<<"All 26 upgrades, 66 recipes, loans, storage, recovery, save and replication passed\n";
        return 0;
    }catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
}
