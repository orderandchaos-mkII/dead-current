// Measure the shipped generator using actual resets, inventory, assignment,
// alertness and settlement code. No external network or player profile.
#include "return-fixture.hpp"
#include "game.hpp"
#include "search-fixture.hpp"
#include <iostream>
#include <algorithm>
#include <set>
#include <iomanip>
#include <stdexcept>
using namespace dc;
namespace {
#define VERIFY(x) do{if(!(x))throw std::runtime_error(std::to_string(__LINE__)+" " #x);}while(0)
void contracts(int area) {
    auto game=std::make_unique<Game>(561);auto &g=*game;
    VERIFY(g.selectDistrict(area));
    int mask=0,credit=g.user[0].stash[Credits],contracts=0;
    for(int j=0;j<jobCount;j++)if(jobs[j].district==area && jobOpen(j,0)){
        const auto &m=jobs[j];mask|=1<<j;
        VERIFY(g.command(0,{Action::Accept,j,m.vendor}));
        ++contracts;credit+=m.reward;
    }
    VERIFY(contracts==(area==mapSize::highcross?2:1) && g.command(0,{Action::Deploy}));
    for(int id=clients;id<actors;id++)g.a[id].hp=0;
    const auto &d=world(g.bits);
    for(const auto &m:jobs)if(m.district==area && !m.needs){
        VERIFY(size_t(m.site)<d.sites.size() && size_t(m.building)<d.rooms.size());
        const auto &spot=d.sites[m.site];
        VERIFY(!spot.loose() && !spot.hidden() && g.loot[m.site].bag[m.item]>0);
        VERIFY(inside(spot.display(),d.rooms[m.building],.05f));
        g.a[0].pos=spot;
        g.a[0].deck=0;
        if(spot.level) {
            VERIFY(!g.command(0,{Action::Inspect,m.site}));
            g.a[0].deck=spot.standY()-elevation(spot,g.bits);
        }
        VERIFY(g.command(0,{Action::Inspect,m.site}));
        finishSearch(g);
        VERIFY(g.command(0,{Action::Take,m.item}));
        g.command(0,{Action::Close});
    }
    g.a[0].deck=0;
    VERIFY(g.p[0].found==mask);
    // A spare part may stack in the same slot as the contract copy.
    if(area==mapSize::highcross)VERIFY(g.p[0].gear.addStack(Circuit,1)==1);
    const int parts=g.p[0].gear.count(Circuit)+g.user[0].stash[Circuit];
    int exit=0;
    while(exit<4 && !(g.p[0].exits&(1<<exit)))exit++;
    VERIFY(exit<4);
    g.a[0].pos=returnTest::approach(d.exits[exit],g.bits);
    for(int tick=0;tick<119;tick++)g.step();
    VERIFY(!g.user[0].secured && g.p[0].portal.ticks>0);
    g.a[0].pos=d.spawns[g.p[0].spawn];g.step();
    VERIFY(g.p[0].portal.ticks==0);
    g.a[0].pos=returnTest::approach(d.exits[exit],g.bits);
    for(int tick=0;tick<245;tick++)g.step();
    returnTest::cross(g);
    VERIFY(g.p[0].result==1 && (g.user[0].secured&mask)==mask);
    for(int j=0;j<jobCount;j++)if(mask&(1<<j)){
        VERIFY(g.command(0,{Action::Deliver,j,jobs[j].vendor}));
        VERIFY(!g.command(0,{Action::Deliver,j,jobs[j].vendor}));
    }
    VERIFY(g.user[0].stash[Credits]==credit && g.user[0].done==mask);
    if(area==mapSize::highcross)VERIFY(g.user[0].gear.count(Circuit)+g.user[0].stash[Circuit]==parts-1);
}

void deployment(int area) {
    auto game=std::make_unique<Game>(954); auto &g=*game;
    VERIFY(g.selectDistrict(area));
    const auto &d=world(g.bits);
    for(const auto &exit:d.exits) {
        for(int step=0;step<=26;step++) {
            const Vec from=exit+Vec{0,(exit.z>0?-.25f:.25f)*step};
            VERIFY(!blocked(from,g.bits,1.06f));
        }
        for(int j=0;j<24;j++)
            VERIFY(!blocked(exit+front(j*pi/12.f)*1.7f,g.bits,.36f));
    }
    std::set<int> used;
    for(int j=0;j<clients;++j){
        VERIFY(g.command(j,{Action::Deploy}));
        const auto &player=g.p[j];
        VERIFY(used.insert(player.spawn).second);
        const Vec start=g.a[j].pos;
        VERIFY(player.exits==(start.z<0 ? 12 : 3));
        for(int i=0;i<4;i++)if(player.exits&(1<<i)) {
            VERIFY(dist(start,d.exits[i])>248);
            VERIFY(d.exits[i].name && *d.exits[i].name);
        }
        const Vec walk=d.approaches[player.spawn]-start;
        VERIFY(walk.len()>6.4f);
        for(int step=0;step<=16;step++)
            VERIFY(!blocked(start+walk*(step/16.f),g.bits,.51f));
    }
    // The remaining five clients no longer occupy every other start.
    // Guard the safe approaches one by one until even the last one is
    // denied. Free only that last lane for the returning client's retry.
    g.a[0]={};g.user[0].gear=g.p[0].gear;g.p[0]={};
    const int runs=g.user[0].runs;
    g.time=1;
    for(int j=clients;j<actors;++j)g.a[j]={};
    int next=clients,slot=-1;
    for(int lane=g.raidEntry(0);lane>=0;lane=g.raidEntry(0)){
        VERIFY(next<firstScav && size_t(next-clients)<d.spawns.size());
        slot=lane;
        auto &guard=g.a[next++];
        guard.hp=100;guard.faction=1;guard.pos=d.approaches[lane];
    }
    VERIFY(slot>=0);
    VERIFY(!g.command(0,{Action::Deploy}));
    VERIFY(g.user[0].runs==runs && !g.a[0].hp);
    g.a[next-1].hp=0;
    VERIFY(g.command(0,{Action::Deploy}) && g.p[0].spawn==slot);
}
struct Average {
    vector<int> totals;
    int add=0;
    void tick(){totals.push_back(add);add=0;}
    void print(){
        int sum=0;for(int a:totals)sum+=a;
        std::sort(totals.begin(),totals.end());
        std::cout<<sum/double(totals.size())<<" ["<<totals[totals.size()/10]<<","<<totals[totals.size()*9/10]<<"]";
    }
};
void distribution(int area,int rounds){
    auto game=std::make_unique<Game>(24360);auto &g=*game;
    VERIFY(g.selectDistrict(area));
    const auto &d=world(g.bits);
    const auto &sites=d.sites;
    std::cout<<d.name<<"   "<<sites.size()<<" sites, "<<rounds<<" raids\n";
    Average full,boxes,surface,racks,ammo,roundsTin,tins,frames,caches,openArms;
    int dangerous=0,nearby=0,seen=0,unsafePairs=0,blockedStart=0,tests=0;
    float minGuard=1e5f,minRival=1e5f,minPair=1e5f;
    int skipped=0;
    for(int run=0;run<rounds;run++){
        if(run)g.reset();
        g.night=run%2==1;
        VERIFY(g.loot.size()==sites.size());
        for(int k=0;k<int(sites.size());k++){
            const auto &s=sites[k];const auto &bag=g.loot[k].bag;
            if(s.level) {
                VERIFY(!s.luggage() && s.level>=1 && s.standY()>elevation(s,g.bits)+2.f);
                if(s.pool==Pool::Medic)VERIFY(bag[Bandage]>=2 || bag[Trauma]);
            }
            if(!bag.slots()){VERIFY(s.pool!=Pool::AmmoBox);continue;}
            bool hasAmmo=false;
            for(int i=0;i<Count;i++)if(bag[i]){
                bool round=isAmmo(i);
                hasAmmo|=round;
                if(s.pool==Pool::AmmoBox){VERIFY(round);roundsTin.add+=bag[i];}
                if(s.pool==Pool::LooseAmmo){VERIFY(round && bag[i]>=2 && bag[i]<=6);}
            }
            full.add++;
            if(s.rack) {
                VERIFY(s.loose() && s.shelf());
                ++racks.add;
            }
            if(s.loose())surface.add++;
            else if(s.hidden())caches.add++;
            else boxes.add++;
            if(s.displayFrame())frames.add++;
            if(s.pool==Pool::AmmoBox)tins.add++;
            if(hasAmmo)ammo.add++;
            if(s.loose() && hasAmmo)openArms.add++;
            if(s.pool==Pool::BenchGun){
                VERIFY(k+1<int(sites.size()) && sites[k+1].pool==Pool::Rounds);
                VERIFY(g.loot[k+1].bag.slots());
                for(int i=0;i<Count;i++)if(bag[i])VERIFY(g.loot[k+1].bag[ammoFor(Item(i))]>0);
            }
        }
        for(auto v:{&full,&boxes,&surface,&racks,&ammo,&roundsTin,&tins,&frames,&caches,&openArms})v->tick();
        if(run>=128){skipped++;continue;}
        // Use the real shared draw. An unselected candidate may already
        // belong to a rival, so teleporting the player there tests a
        // fight the deployed game cannot start.
        auto sample=std::make_unique<Game>(g);
        for(int i=0;i<clients;i++){
            VERIFY(sample->command(i,{Action::Deploy}));
            const auto &p=sample->a[i];
            if(blocked(p.pos,g.bits,.47f))blockedStart++;
            tests++;
            for(int j=0;j<i;++j){
                minPair=std::min(minPair,dist(p.pos,sample->a[j].pos));
                if(!Ray{p.view(),sample->a[j].pos,p.eye(g.bits),sample->a[j].eye(g.bits)}.loss(g.bits))unsafePairs++;
            }
            for(int id=clients;id<actors;id++){
                auto &v=g.a[id];
                if (v.faction==1) {
                    VERIFY(v.hp==0 && g.bots[id].dutyAt>=militiaStart);
                    if(g.relief.opening[id])minGuard=std::min(minGuard,dist(p.pos,v.pos));
                    continue;
                }
                if(v.hp<=0 || v.faction!=scavFaction)continue;
                float range=dist(p.pos,v.pos);
                minRival=std::min(minRival,range);
                bool exposed=sample->sight(id,i);
                bool close=range<25 && clear(p.pos,v.pos,g.bits);
                if((exposed || close) && dangerous++<3)
                    std::cout<<"Alert "<<i<<" "<<id<<" ("<<v.pos.x<<","<<v.pos.z<<") d "<<range<<"\n";
                seen+=exposed;nearby+=close;
            }
        }
    }
    for(auto value:{std::pair<const char*,Average*>{"stocked",&full},{"containers",&boxes},
                    {"loose",&surface},{"on racks",&racks},{"loose guns",&frames},{"loose ammo",&openArms},
                    {"any ammo",&ammo},{"tins",&tins},{"rounds in tins",&roundsTin},{"caches",&caches}}){
        std::cout<<value.first<<" ";value.second->print();std::cout<<"   ";
    }
    std::cout<<"\n"<<tests<<" start probes, nearest scheduled post "<<minGuard<<" rival "<<minRival
             <<" player "<<minPair<<", pair sight "<<unsafePairs<<", NPC sight "<<seen
             <<", close "<<nearby<<", blocked "<<blockedStart<<"\n"<<std::flush;
    VERIFY(tests==clients*(rounds-skipped));
    VERIFY(minGuard>=25 && minGuard<1e5f && minRival>=105 && minPair>=105 && !unsafePairs && !dangerous && !blockedStart);
}
}
int main(int argc,char **argv){
    int n=argc>1?std::clamp(std::atoi(argv[1]),1,10000):24;
    std::cout<<std::fixed<<std::setprecision(2);
    int failures=0;
    for(int i:mapSize::rotation){
        try{contracts(i);std::cout<<"Completed opening contracts on "<<districts[i].name<<"\n";}
        catch(const std::exception &e){std::cerr<<districts[i].name<<" contract "<<e.what()<<"\n";failures++;}
        try{deployment(i);distribution(i,n);}
        catch(const std::exception &e){std::cerr<<districts[i].name<<" raids "<<e.what()<<"\n";failures++;}
    }
    return failures;
}
