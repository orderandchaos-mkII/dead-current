#include "audio.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #x); } while (false)
namespace {
constexpr int watch=clients, wild=clients+1;
void pair(Game &g,Vec guard={0,76},Vec beast={0,66}) {
    CHECK(g.command(0,{Action::Deploy}));
    g.events.clear();
    g.a[0].pos={-125,125};
    for(int j=clients;j<actors;j++) { g.a[j]={};g.bots[j]={}; }
    auto spawn=[&](int id, Vec p, int faction,float yaw) {
        auto &v=g.a[id];
        v.hp=100;v.pos=p;v.faction=faction;v.yaw=yaw;
        g.bots[id].home=g.bots[id].goal=p;
        CHECK(!blocked(p,g.bits));
    };
    spawn(watch,guard,1,0);
    spawn(wild,beast,2,pi);
}
bool heard(const Game &g,Sound sound) {
    return std::any_of(g.events.begin(),g.events.end(),[&](auto &e) {return e.kind==sound;});
}
void encounter() {
    Game g;pair(g);
    CHECK(g.sight(watch,wild) && g.sight(wild,watch));
    bool trading=false,shot=false;
    for(int t=0;t<540;++t) {
        g.step();
        trading|=g.bots[watch].target==wild && g.bots[wild].target==watch;
        shot|=heard(g,Sound::Pulse);
    }
    CHECK(trading && shot);
    CHECK(g.a[watch].hp<100 || g.a[wild].hp<100);
}
void listening() {
    for(bool accessible:{false,true}) {
        Game g;pair(g,{-8,45},{-7,60});
        if (accessible) g.bits|=2;
        CHECK(!g.sight(watch,wild) && !clear(g.a[watch].pos,g.a[wild].pos,g.bits));
        g.bots[wild].nextCall=1;
        g.step();
        CHECK(heard(g,Sound::BreathRasp));
        auto &b=g.bots[watch];
        CHECK(b.target<0 && g.bots[wild].target<0);
        CHECK((b.evadeUntil>g.time || b.investigating())==accessible);
        if (accessible) {
            const Vec point=b.investigating()?b.goal:b.danger;
            CHECK(dist(point,doors[1])<.01f && dist(point,g.a[wild].pos)>3);
        }
    }
    for(auto sound:{Sound::Scrape, Sound::DoorBatter, Sound::ArcTell}) {
        Game g;pair(g,{0,71},{0,76});
        CHECK(!g.sight(watch,wild));
        g.emit(sound,wild,g.a[wild].pos,1);
        CHECK(g.bots[watch].target<0 && g.bots[watch].response==Bot::Response::Watch);
        CHECK(g.investigate(watch) && g.a[watch].speed==0);
    }
}
void post() {
    Game g; pair(g,{-8,45},{-7,60});
    auto &v=g.a[watch];
    auto &b=g.bots[watch];
    b.post=2;b.station=v.pos;
    CHECK(g.guarded(g.a[wild].pos,16));
    g.time=12-wild;
    // The post remains occupied for spawn safety. It is not a force field.
    CHECK(!g.sight(wild,watch) && !g.withdraw(wild));
    v.hp=0;
    CHECK(!g.guarded(g.a[wild].pos,16));
    g.time+=150;
    CHECK(!g.withdraw(wild));
    v.hp=100;
    v.pos={0,80};
    CHECK(!g.guarded(g.a[wild].pos,16) && !g.withdraw(wild));
}
void pursuit() {
    for(int hunter:{watch,wild}) for(int target:{0,firstScav}) {
        Game g;pair(g);
        int other=hunter==watch?wild:watch;
        auto &q=g.a[target];
        q.hp=maxHealth;q.faction=target==0 ? 0 : scavFaction;
        q.pos={0,71};
        auto &b=g.bots[hunter];
        g.hear(q.pos,16,target);
        CHECK(!g.huntingRaiders(hunter));
        for(int k=0;k<8;k++) g.perceive(hunter);
        CHECK(b.target==target && g.huntingRaiders(hunter));
        q.pos={-125,125};
        g.perceive(hunter);
        CHECK(g.huntingRaiders(hunter));
        CHECK(!g.withdraw(other));
        for(int k=0;k<15;k++) g.perceive(other);
        CHECK(g.bots[other].target==hunter && g.bots[other].clashUntil>g.time);
        g.time+=240;
        g.perceive(other);
        CHECK(!g.huntingRaiders(hunter));
        CHECK(g.bots[other].target==hunter && !g.withdraw(other));
    }
}
void earlyWarning() {
    for(int form=0;form<4;form++) {
        Game g;pair(g);
        g.a[watch].hp=0;
        g.a[wild].look=uint8_t(form<<4);
        g.a[0].pos={0,71};
        g.a[0].yaw=g.input[0].yaw=pi;
        int first=0,warning=0;
        for(int t=0;t<200 && !warning;t++) {
            g.events.clear();
            g.step();
            if(heard(g,Sound(int(Sound::BreathRasp)+form))) first=g.time;
            if(heard(g,Sound(int(Sound::RushTell)+form))) warning=g.time;
        }
        CHECK(first==1 && warning>first && g.bots[wild].release>warning && g.a[0].hp==maxHealth);
        CHECK(g.bots[wild].release-warning==tellTicks[form]);
    }
    Game g;pair(g);
    g.a[watch].hp=0;
    g.a[0].pos={0,92};
    g.a[wild+1]=g.a[wild];
    g.a[wild+1].pos={3,66};g.a[wild+1].look=0x10;
    for(int t=1;t<=45;t++) {
        g.time=t;
        g.events.clear();
        g.wildCalls();
        CHECK(heard(g,Sound::BreathRasp)==(t==1));
        CHECK(heard(g,Sound::BreathVenin)==(t==25));
    }
}
void liveDistrict(int runs) {
    for (int d=0;d<districtCount;d++) {
        int shots=0,introductions=0;
        for(int seed=0;seed<runs;seed++) {
            Game g(seed);
            CHECK(g.selectDistrict(d) && g.command(0,{Action::Deploy}));
            g.night=seed%2;
            g.a[0].pos={-125,125};
            for(int i=firstScav;i<actors;i++) g.a[i].hp=0;
            for(int t=0;t<180*60;t++) {
                g.events.clear();
                g.step();
                for (const auto &e:g.events) {
                    if(e.kind==Sound::Pulse && e.who>=clients)++shots;
                    if(e.kind>=Sound::BreathRasp && e.kind<=Sound::BreathCanker)++introductions;
                }
            }
        }
        CHECK(introductions>0);
        std::cout<<districts[d].name<<" / "<<runs<<" unattended openings, "<<introductions
                 <<" calls, "<<shots<<" rounds\n";
    }
}
}
int main(int argc,char **argv) try {
    encounter(); listening(); post(); pursuit(); earlyWarning();
    liveDistrict(argc>1 ? std::stoi(argv[1]) : 2);
    std::cout<<"Sight, portal hearing, post occupancy, chase and warning checks passed\n";
} catch(const std::exception &e) { std::cerr<<e.what()<<"\n";return 1; }
