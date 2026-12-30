#include "contract-view.hpp"
#include "locks.hpp"
#include "navigation.hpp"
#include "net.hpp"
#include "search-fixture.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace {
using A=Action;
string context;
#define CHECK(c) do{if(!(c))throw std::runtime_error(context+" / "+std::to_string(__LINE__)+" " #c);}while(0)

void drops(Game &g,int district) {
    CHECK(g.selectDistrict(district));
    const auto &map=world(g.bits);
    constexpr int runs=96;
    struct Counts {
        int missed=0,guard=0;
        std::bitset<6> places;
    };
    array<Counts,6> counts{};
    const auto &doors=map.barriers();
    CHECK(doors.size()==WorldState::gates+2*WorldState::locks);
    for(int run=0;run<runs;++run) {
        g.reset();
        context=string(map.name)+" / shift "+std::to_string(run);
        CHECK(!g.bits.unlatched && !g.bits.moving());
        for(auto start:map.spawns)CHECK(!locks::restricted(start,g.bits));
        for(int i=clients;i<actors;++i) {
            if(g.a[i].hp>0)CHECK(!locks::restricted(g.a[i].pos,g.bits));
            if(g.relief.opening[i])CHECK(!locks::restricted(g.bots[i].home,g.bits));
        }
        for(const auto &r:locks::plans) {
            context=string(map.name)+" / "+items[r.key].name+" / "+std::to_string(run);
            auto &test=counts[r.key-RadioKey];
            int total=0;
            if(r.district==district) {
                const auto &h=trial::layout(district).interiors.at(r.interior);
                CHECK(h.doors==2 && h.contains(map.sites.at(r.cache)));
                CHECK(locks::restricted(map.sites[r.cache],g.bits));
                CHECK(!map.sites.at(r.cache).loose());
                const auto &box=g.loot[r.cache];
                CHECK(box.bag.slots() && box.bag.validLayout() && box.packs.valid(box.bag));
                CHECK((r.job>=0)==questKey(r.key));
                if(r.job>=0){
                    CHECK(r.district!=r.source && jobs[r.job].site==r.cache && jobs[r.job].district==district);
                    CHECK(string(jobs[r.job].address)==r.address);
                }
            }
            for(size_t n=0;n<g.loot.size();++n)if(int num=g.loot[n].bag[r.key]) {
                total+=num;
                CHECK(r.source==district && !map.sites[n].loose() && !locks::restricted(map.sites[n],g.bits));
                const auto where=std::find(r.search.begin(),r.search.end(),int(n));
                CHECK(where!=r.search.end() && g.loot[n].bag.validLayout());
                test.places.set(size_t(where-r.search.begin()));
            }
            for(int i=clients;i<actors;++i)if(g.bots[i].passKey==r.key) {
                CHECK(r.source==district && g.relief.opening[i] && g.a[i].faction==1);
                CHECK(std::any_of(r.search.begin(),r.search.end(),[&](int n){
                    return n && dist(g.bots[i].home,map.sites[n])<45;
                }));
                ++total;
                if(!test.guard) {
                    auto &v=g.a[i];
                    v.hp=65;g.bots[i].dutyAt=0;
                    const auto before=g.loot.size();
                    g.damage(i,1000,0,Zone::LeftArm);
                    CHECK(g.loot.size()==before+1 && g.loot.back().bag[r.key]==1 && g.bots[i].passKey==None);
                    CHECK(g.loot.back().bag.validLayout());
                }
                ++test.guard;
            }
            CHECK(total<=1);
            if(!total && r.source==district)++test.missed;
        }
    }
    for(const auto &r:locks::plans)if(r.source==district) {
        auto &c=counts[r.key-RadioKey];
        context=string(map.name)+" / "+items[r.key].name;
        std::cout<<context<<"     "<<runs-c.missed-c.guard<<" boxes, "<<c.guard<<" guards, "<<c.missed<<" misses\n";
        CHECK(c.missed>0 && c.missed<runs*3/4 && c.places.count()>=3);
    }
}

void tryEntrances(Game &g,const locks::Room &r) {
    CHECK(g.selectDistrict(r.district));
    const auto &map=world(g.bits);
    const int first=WorldState::gates+2*locks::circuit(r);
    const auto &site=map.sites[r.cache];
    const auto &h=trial::layout(r.district).interiors[r.interior];
    context=string(map.name)+" / "+r.address;
    for(int n=first;n<first+2;++n) {
        g.reset();
        g.user[0]=g.user[1]=Profile{};
        auto &u=g.user[0];
        if(r.job>=0){
            g.user[1].done=u.done=jobs[r.job].needs;
            u.syncStash();g.user[1].syncStash();
            for(int i:{0,1})CHECK(g.command(i,{A::Accept,r.job,jobs[r.job].vendor}));
        }
        CHECK(g.user[1].stash.add(r.key));
        u.gear.set(readyCount,r.key);
        CHECK(g.command(0,{A::Deploy}) && g.command(1,{A::Deploy}));
        CHECK(g.p[0].entryKeys==(1<<locks::circuit(r)) && !g.p[1].entryKeys);
        const auto &d=map.barriers().at(n);
        const auto &t=trial::layout(r.district).thresholds[h.first+n-first];
        CHECK(t.gate==n && dist(t.at,d)<.001f && locks::forDoor(g.bits,n)==&r);
        const Vec outside=d+d.normal*1.1f,inside=d-d.normal*1.1f;
        CHECK(!blocked(outside,g.bits) && !blocked(inside,g.bits));
        CHECK(blocked(d,g.bits) && !nav::walkable(outside,inside,g.bits) && !clear(outside,inside,g.bits));
        vector<Vec> path;
        CHECK(!nav::path(outside,site,g.bits,path));
        g.a[0].pos=site;
        CHECK(!g.reachable(0,r.cache) && !g.command(0,{A::Inspect,r.cache}));
        const Command unlock{A::UnlockRoom,n,g.round};
        CHECK(!g.command(0,unlock));
        g.a[0].pos=g.a[1].pos=outside;
        const float yaw=std::atan2(-d.normal.x,d.normal.z);
        g.a[0].yaw=yaw+pi;
        CHECK(!g.command(0,unlock));
        g.a[0].yaw=g.a[1].yaw=yaw;
        CHECK(!g.command(1,unlock) && g.problem==Problem::NeedKey);
        g.p[1].gear.set(readyCount,r.key==LabKey?TestKey:LabKey);
        CHECK(!g.command(1,unlock) && !g.command(0,{A::Door,n}));
        CHECK(!g.command(0,{A::UnlockRoom,-1,g.round}) && !g.command(0,{A::UnlockRoom,25,g.round}));
        CHECK(!g.command(0,{A::UnlockRoom,n,g.round-1}) && g.command(0,unlock));
        CHECK(!g.command(0,unlock) && g.bits.unlatched==g.p[0].entryKeys && g.carries(0,r.key));
        for(int i=0;i<WorldState::travel;++i) {
            CHECK(g.bits.remaining(n)==WorldState::travel-i);
            CHECK(g.bits.aperture(n)==g.bits.aperture(n^1));
            if(i==11) {
                Snapshot snap;
                CHECK(decodeSnapshot(encodeSnapshot(g,1),snap));
                CHECK(snap.bits.unlatched==g.bits.unlatched && snap.bits.aperture(n)==g.bits.aperture(n));
            }
            g.slideDoors();
        }
        CHECK(!blocked(d,g.bits) && !blocked(map.barriers()[n^1],g.bits));
        CHECK(clear(outside,inside,g.bits) && nav::walkable(outside,inside,g.bits));
        CHECK(nav::path(outside,site,g.bits,path));
        CHECK(!locks::restricted(site,g.bits));
        if(r.job>=0) {
            // A teammate can enter an open room and loot it but cannot
            // complete the cross-map job without their own deployed key.
            g.a[1].pos=site;
            CHECK(g.command(1,{A::Inspect,r.cache}));
            finishSearch(g,1);
            if(jobs[r.job].objective==Objective::Supply)
                CHECK(!g.command(1,{A::Supply,r.job}) && g.problem==Problem::BringKey);
            CHECK(!g.p[1].found);
            CHECK(g.command(1,{A::Close}));
        }
        g.settle(1,true);g.settle(0,false);
        CHECK(!u.stash[r.key] && !u.gear.count(r.key));
        g.reset();
        CHECK(locks::restricted(site,g.bits) && blocked(d,g.bits));
    }
}
}

int main() {
    try {
        auto g=std::make_unique<Game>(5172);
        for(int district:mapSize::rotation)drops(*g,district);
        for(const auto &r:locks::plans)tryEntrances(*g,r);
        std::cout<<"All 12 entrances, key limits, personal mission credit and door snapshots passed.\n";
    } catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
}
