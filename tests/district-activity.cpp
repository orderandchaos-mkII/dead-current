#include "district-activity.hpp"
#include "navigation.hpp"
#include "net.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace {
#define CHECK(e) do { if (!(e)) throw std::runtime_error(std::to_string(area)+" / "+std::to_string(__LINE__)+" " #e); } while(false)

void distribution(int area) {
    const auto &plan=activity::plan(area);
    CHECK(plan.beats.size()<=routePosts && plan.guards()-firstShift<=roamingStart-patrolStart);
    CHECK(plan.nests.size()<=particleSlot-roamingStart);
    CHECK(!plan.zones.empty());
    WorldState bits{};
    bits.district=uint8_t(area);
    const auto &sites=world(bits).sites;
    struct Sample { int tries=0,stocked=0,high=0; };
    array<Sample,3> observed{};
    vector<int> covered(plan.zones.size());
    for (int i=0;i<int(sites.size());++i) {
        const Site &s=sites[i];
        if (s.hidden() || s.pool==Pool::Body || s.pool==Pool::Field) continue;
        for (size_t j=0;j<covered.size();++j)
            if (plan.zones[j].contains(s.display())) ++covered[j];
        for (int k=0;k<192;++k) {
            const auto seed=uint32_t(k)*52349673u+31;
            const int shift=(k&1)?1:3;
            auto &sample=observed[plan.exposure(s.display(),shift).risk];
            bool high=false,stocked=false;
            auto check=[&](Item item,int count) {
                if(!count) return;
                CHECK(isItem(item) && item!=Recording && item!=dc::Sample && item!=BlackBox);
                if(s.pool==Pool::AmmoBox) CHECK(isAmmo(item));
                if(s.pool==Pool::Produce || s.pool==Pool::Cooler || s.pool==Pool::Medic)
                    CHECK(!isFrame(item) && item!=Carapace && item!=NightGlass);
                stocked=true;
                high|=items[item].value>=150 || item==Aurora || item==Razor || item==Needle || item==Furnace;
            };
            if (s.loose()) {
                const auto find=rollFind(seed,bits,i,shift);
                check(find.item,find.units);
                if (s.pool==Pool::BenchGun) {
                    CHECK(i+1<int(sites.size()) && sites[i+1].pool==Pool::Rounds);
                    const auto rounds=rollFind(seed,bits,i+1,shift);
                    CHECK(bool(rounds.units)==bool(find.units));
                    if(find.units) CHECK(ammoFor(find.item)==rounds.item);
                }
            } else {
                Loot box{s};
                stockContainer(box,seed,bits,i,shift);
                for(int j=0;j<Count;++j) check(Item(j),box.bag[j]);
                if(s.level && s.pool==Pool::Medic) CHECK(box.bag[Trauma] || box.bag[Bandage]>=2);
            }
            ++sample.tries;
            sample.stocked+=stocked;
            sample.high+=high;
        }
    }
    for(int n:covered) CHECK(n>=2);
    auto rate=[&](int i) {return double(observed[i].high)/observed[i].tries;};
    for (const auto &s:observed) CHECK(s.tries && s.stocked>0 && s.stocked<s.tries);
    // Preserve the gradient and leave quiet approaches worth searching.
    CHECK(rate(0)>.003 && rate(1)>rate(0)*1.7 && rate(2)>rate(1)*1.3);
    CHECK(rate(2)>.04 && rate(2)<.11);
    std::cout<<mapSize::slug(area)<<" / "<<sites.size()<<" sites, "<<plan.zones.size()
             <<" compounds, high tier per 100: "<<rate(0)*100<<" / "<<rate(1)*100<<" / "<<rate(2)*100<<"\n";
}

// Isolate scheduling from combat. A player and a Hollow reach different
// entrances after the first tick, while the other posts are still queued.
void openingQueue(int area) {
    auto host=std::make_unique<Game>(89);
    auto &g=*host;
    CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));
    vector<int> posts,circuits;
    int beast=-1;
    for(int j=0;j<actors;++j) {
        g.a[j].hp=0;
        if(j>=clients && j<firstVisitor) {
            if(g.relief.opening[j]) (j<patrolStart ? posts : circuits).push_back(j);
            if(g.a[j].faction==2) beast=j;
        }
    }
    CHECK(posts.size()==firstShift && circuits.size()>1 && circuits.size()<=posts.size());
    CHECK(beast>=clients);
    const auto waiting=g.relief.opening.count();
    g.time=militiaStart;
    g.musterWatch();
    CHECK(g.a[posts[0]].hp && g.a[circuits[0]].hp);
    CHECK(g.relief.opening.count()==waiting-2 && g.relief.musterAt==militiaStart+1);
    // A repeated call in the same tick may not drain another pair.
    g.musterWatch();
    CHECK(g.relief.opening.count()==waiting-2);
    for(const auto *roster:{&posts,&circuits}) {
        for(size_t n=1;n<roster->size();++n) {
            const int id=(*roster)[n];
            CHECK(g.relief.opening[id] && !g.a[id].hp && g.bots[id].dutyAt==militiaStart+int(n));
        }
    }
    const int heldPost=posts[1],heldCircuit=circuits[1];
    g.a[clients-1].pos=g.bots[heldPost].home;
    g.a[beast].pos=g.bots[heldCircuit].home;
    g.a[clients-1].hp=g.a[beast].hp=100;
    ++g.time;
    g.musterWatch();
    CHECK(g.relief.opening.count()==waiting-2);
    const int retry=g.time+2*60;
    CHECK(g.bots[heldPost].dutyAt==retry && g.bots[heldCircuit].dutyAt==retry);
    g.a[clients-1].hp=g.a[beast].hp=0;
    for(int n=2;n<firstShift;++n) {
        CHECK(g.relief.musterAt==militiaStart+n);
        ++g.time;
        g.musterWatch();
        CHECK(g.a[posts[n]].hp==65);
        if(n<int(circuits.size())) CHECK(g.a[circuits[n]].hp==65);
    }
    CHECK(g.relief.opening.count()==2 && g.relief.musterAt==retry);
    g.time=retry;
    g.musterWatch();
    CHECK(g.relief.opening.none() && !g.relief.arrived);
    CHECK(g.a[heldPost].hp==65 && g.a[heldCircuit].hp==65);
    CHECK(g.relief.musterAt>=65*60);
}

void shifts(int area) {
    auto host=std::make_unique<Game>(89);
    auto &g=*host;
    CHECK(g.selectDistrict(area));
    for(int p=0;p<clients;++p) CHECK(g.command(p,{Action::Deploy}));
    g.time=militiaStart;
    g.musterWatch();
    int id=patrolStart;
    while(id<roamingStart && !g.a[id].hp) ++id;
    CHECK(id<roamingStart);
    auto remote=std::make_unique<Game>();
    Replication tx;
    StorageSync rx;
    Snapshot snap;
    CHECK(tx.refresh(g,0));
    auto motion=tx.motion(g,0);
    CHECK(motion.size<1350 && rx.observe(motion,snap,*remote,0));
    for (int j=clients;j<actors;++j) {
        CHECK(g.a[j].hp==remote->a[j].hp && g.a[j].faction==remote->a[j].faction);
        if (g.bots[j].dutyAt) CHECK(remote->a[j].pos.len()==0);
        else CHECK(dist(g.a[j].pos,remote->a[j].pos)<.012f);
    }
    // The promised casualty must survive a normal wave and arrive with
    // the same complete circuit, without its predecessor's target.
    const auto before=g.bots[id];
    g.damage(id,1000,roamingStart,Zone::Head);
    CHECK(!g.a[id].hp);
    const int due=g.relief.replacementAt[id];
    CHECK(due>=g.time+60*60 && due<=g.time+120*60);
    g.time=due-1;
    g.relief.waveAt=g.time;
    g.relieveWatch();
    g.relieveCasualties();
    CHECK(!g.a[id].hp && g.relief.replacementAt[id]==due);
    for (int p=0;p<clients;++p) g.a[p].hp=0;
    for (int retry=0;retry<10 && !g.a[id].hp;++retry) {
        g.time=g.relief.replacementAt[id];
        g.relieveCasualties();
    }
    CHECK(g.a[id].hp>0 && !g.relief.replacementAt[id]);
    CHECK(g.bots[id].target<0 && g.bots[id].post==before.post && g.bots[id].joining);
    CHECK(dist(before.patrol,g.bots[id].patrol)<.01f && dist(before.via,g.bots[id].via)<.01f);
    CHECK(dist(g.a[id].pos,before.home)>30);
    // Recycle a departed crew only after its cooldown. A fresh crew cannot
    // inherit the extracted haul or a visited-site mask.
    for (int i=0;i<scavCount;++i) {
        g.a[firstScav+i].hp=0;
        auto &s=g.scavs[i];
        s.escaped=true;
        s.lostAt=g.time;
        s.visited.set(3);
        s.gear.set(0,Pearl);
    }
    g.time+=85*60;
    g.nextRival=g.time;
    g.lateScavs();
    CHECK(!g.arrivals);
    g.time=g.nextRival;
    g.lateScavs();
    CHECK(g.arrivals==1);
    for (int i=0;i<scavCount;++i) if (g.a[firstScav+i].hp>0) {
        const auto &s=g.scavs[i];
        CHECK(!s.escaped && !s.visited.any() && !s.gear.count(Pearl) && s.gear.count(Bandage)==1);
    }
}
}

int main() try {
    for(int i=0;i<districtCount;++i) {
        distribution(i);
        openingQueue(i);
        shifts(i);
    }
} catch (const std::exception &e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
