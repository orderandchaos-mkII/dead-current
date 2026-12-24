#include "audio.hpp"
#include "navigation.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
using dialogue::Bark;
using Response=Bot::Response;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #x); } while (false)

namespace {
constexpr int guard=clients, beast=clients+1, mate=clients+2;

void spawn(Game &g,int id,int faction,Vec pos,float yaw=0.f) {
    auto &v=g.a[id];
    v={};v.faction=faction;v.hp=faction==1?65:100;v.pos=pos;v.yaw=yaw;
    auto &b=g.bots[id];
    b={};b.home=b.goal=b.station=pos;
    if(faction==1)b.issued.frame=Vesper;
    g.chatter[id]={};
}
Game staging() {
    Game g;
    CHECK(g.command(0,{Action::Deploy}));
    g.a[0].pos={-125,125};
    g.time=1000;
    for (int id=clients;id<actors;++id) {g.a[id]={};g.bots[id]={};}
    g.events.clear();
    spawn(g,guard,1,{0,76});
    spawn(g,beast,2,{0,66},pi);
    return g;
}
bool said(const Game &g,int id,Bark call) {
    for(auto &e:g.events)if(e.who==id && e.kind==Sound::Dialogue && e.bearing==int(call)) {
        CHECK(dialogue::valid(e));
        return true;
    }
    return false;
}
void scan(Game &g,int id) {
    for(int i=0;i<20;++i){g.time+=6;g.perceive(id);}
}

void priority() {
    for(int observer:{guard,beast})for(int quarry:{0,firstScav}) {
        auto g=staging();
        const int other=observer==guard?beast:guard;
        const Vec here=g.a[observer].pos,dir=front(g.a[observer].yaw);
        spawn(g,quarry,quarry?scavFaction:0,here+dir*6.f);
        auto &b=g.bots[observer];
        scan(g,observer);
        CHECK(b.target==quarry);
        // Same geometry, identical threat. No free distraction.
        g.a[other].pos=here+dir*7.f+Vec{1,0};
        scan(g,observer);
        CHECK(b.target==quarry);
        g.a[other].pos=here+dir*2.f+Vec{.2f,0};
        scan(g,observer);
        CHECK(b.target==other);
        g.a[other].pos=here+dir*7.f+Vec{1,0};
        g.damage(observer,4,quarry);
        scan(g,observer);
        CHECK(b.target==quarry);
        // A committed strike cannot redirect during the wind-up.
        if(observer==beast) {
            b.release=g.time+260;
            b.aim=b.goal;
            const auto aim=b.aim;
            g.a[other].pos=here+dir*1.1f;
            scan(g,observer);
            CHECK(b.target==quarry && dist(aim,b.aim)<.001f);
        }
    }
    auto g=staging();
    g.a[guard].hp=g.a[beast].hp=0;
    spawn(g,firstScav,scavFaction,{0,76});
    spawn(g,firstScav+1,scavFaction,{1,72},pi);
    scan(g,firstScav);
    scan(g,firstScav+1);
    CHECK(g.bots[firstScav].target==firstScav+1 && g.bots[firstScav+1].target==firstScav);
    CHECK(g.sight(firstScav,firstScav+1) && !g.sight(firstScav,firstScav));
}

void hearing() {
    auto g=staging();
    g.a[beast].hp=0;
    // One thin closed shutter, a couple of metres from both parties.
    const auto &door=doors[1];
    const Vec normal=door.crosswise ? Vec{0,1} : Vec{1,0};
    const Vec ear=Vec{door.x,door.z}+normal*1.23f, muzzle=ear-normal*2.46f;
    CHECK(!clear(ear,muzzle,g.bits));
    int outcomes[5]{},far=0;
    for(unsigned seed=0;seed<256;++seed) {
        g.raidSeed=seed;
        auto listen=[&](int shooter,Vec where,Kit weapon) {
            spawn(g,guard,1,ear);
            if(shooter==0)g.a[0].pos=where;
            else spawn(g,shooter,scavFaction,where);
            g.reportShot(shooter,weapon);
            const auto &b=g.bots[guard];
            CHECK(b.target<0 && b.suspect<0);
            return b.response;
        };
        const auto response=listen(0,muzzle,Kit{Vesper});
        CHECK(response==listen(firstScav,muzzle,Kit{Vesper}));
        ++outcomes[int(response)];
        // Consecutive shots form a single stimulus.
        const auto until=g.bots[guard].searchUntil;
        ++g.time;
        g.reportShot(firstScav,Kit{Vesper});
        CHECK(g.bots[guard].response==response && g.bots[guard].searchUntil==until);
        --g.time;
        spawn(g,guard,1,{0,76});
        g.hearShot(guard,{0,49},27.f,.1f);
        far+=g.bots[guard].investigating();
    }
    CHECK(outcomes[0]<16 && outcomes[1] && outcomes[2] && outcomes[3] && outcomes[4]);
    CHECK(outcomes[2]+outcomes[3]>135 && far<140);
    std::cout<<"Closed shutter, 256 seeds. Ignore, watch, check, rush, cover";
    for(int n:outcomes)std::cout<<" "<<n;
    std::cout<<"\n";
    // Equal mix and investigation budgets for the same gun and pose.
    spawn(g,guard,1,{0,76});
    g.a[0].pos={0,64};
    Kit quiet{Vesper};quiet.parts[6]=Veil;
    CHECK(quiet.reportGain()<.3f);
    g.reportShot(0,quiet);
    CHECK(g.bots[guard].shotHeard<0);
    g.reportShot(0,Kit{Vesper});
    CHECK(g.bots[guard].shotHeard==g.time);
}

void calls() {
    auto g=staging();
    CHECK(!g.sighting(-1,beast) && !g.sighting(actors,beast) && !g.sighting(guard,0));
    CHECK(g.sighting(guard,beast) && said(g,guard,Bark::Rasp));
    CHECK(!g.sighting(guard,beast));
    g.events.clear();
    g.time+=1500;
    g.a[guard].yaw=pi;
    CHECK(!g.sighting(guard,beast));
    g.a[guard].yaw=0;
    g.bots[guard].shots=1;
    g.fightVoice(guard,beast,true);
    CHECK(!said(g,guard,Bark::StillUp));
    g.bots[guard].shots=4;
    g.fightVoice(guard,beast,true);
    CHECK(said(g,guard,Bark::StillUp) && !said(g,guard,Bark::Down));
    g.a[beast].hp=0;
    g.time+=240;
    g.fightVoice(guard,beast,false);
    CHECK(!said(g,guard,Bark::Down));
    g.fightVoice(guard,beast,true);
    CHECK(said(g,guard,Bark::Down));
    g.scream(0,false);
    CHECK(said(g,0,Bark::Grab));
    g.scream(0,true,true);
    CHECK(said(g,0,Bark::Taken));
    CHECK(!g.bark(firstScav,Bark::Rear));
}

void coverReload() {
    for (int situation=0;situation<6;++situation) {
        auto g=staging();
        spawn(g,mate,1,{1.6f,76});
        auto &b=g.bots[guard], &help=g.bots[mate];
        b.post=help.post=2;
        b.firedRounds=b.issued.capacity();
        b.target=b.suspect=beast;
        b.seen=g.time;
        b.goal=g.a[beast].pos;
        if(situation==1)g.a[mate].hp=0;
        if(situation==2)g.a[mate].pos={25,76};
        if(situation==3)help.magAt=g.time-4;
        if(situation==4)help.target=0;
        if(situation==5)g.a[beast].hp=0;
        g.reloadNPCs();
        CHECK(b.magAt==g.time);
        if(situation!=0) {
            CHECK(!said(g,guard,Bark::Cover) && said(g,guard,Bark::Reload));
            CHECK(!help.responding(g.time));
            continue;
        }
        CHECK(said(g,guard,Bark::Cover) && !said(g,guard,Bark::Reload));
        CHECK(help.responding(g.time) && help.assignment==Directive::Cover && help.leader==guard);
        CHECK(help.target<0 && help.order==Bot::Order::Hold && help.response==Response::Watch);
        const int until=help.reportUntil;
        for (int i=0;i<8;++i) {g.time+=6;g.perceive(mate);}
        CHECK(help.target==beast && help.order==Bot::Order::Hold && help.planAt==until);
        CHECK(!help.responding(until));
        g.react(mate,g.a[beast].pos,true);
        CHECK(!help.responding(g.time));
    }
}

void dispatch() {
    auto g=staging();
    spawn(g,mate,1,{2,76});
    auto &b=g.bots[guard], &m=g.bots[mate];
    b.post=m.post=1;
    b.target=b.suspect=beast;
    CHECK(g.sighting(guard,beast));
    m.sentry=true;
    CHECK(g.assignSupport(guard,mate,g.a[beast].pos,true));
    CHECK(!said(g,guard,Bark::Hold) && m.assignment==Directive::Hold);
    const int scheduled=g.chatter[guard].dispatchAt;
    CHECK(scheduled>g.chatter[guard].until);
    g.time=scheduled;
    auto cancelled=g;
    cancelled.bots[mate].leader=-1;
    cancelled.conversation();
    CHECK(!said(cancelled,guard,Bark::Hold) && !cancelled.chatter[mate].replyAt);
    g.conversation();
    CHECK(said(g,guard,Bark::Hold) && g.chatter[mate].replyAt>g.time);
    g.time=g.chatter[mate].replyAt;
    m.standDown();
    g.conversation();
    CHECK(said(g,mate,Bark::Set));
    g.time+=600;
    m.target=beast;
    m.firedAt=g.time;
    b.shots=4;
    g.fightVoice(guard,beast,true);
    CHECK(said(g,guard,Bark::Heavy));
}

void retreat() {
    auto g=staging();
    int solo=0,together=0,split=0,held=0;
    for(unsigned seed=0;seed<80;++seed) {
        g.time=1000;g.events.clear();g.raidSeed=seed;
        spawn(g,guard,1,{0,76});
        spawn(g,mate,1,{1.7f,76});
        spawn(g,beast,2,{0,71},pi);
        g.a[guard].hp=23;
        auto &b=g.bots[guard];
        b.target=b.suspect=beast;b.seen=g.time;b.goal=g.a[beast].pos;
        b.post=g.bots[mate].post=3;
        if(!g.breakContact(guard)){++held;continue;}
        CHECK(b.target<0 && b.fleeing() && !b.usingCover());
        const bool paired=b.escape.partner==mate;
        if(!paired) {
            ++solo;
            CHECK(!g.bots[mate].fleeing());
        } else {
            const auto &m=g.bots[mate];
            CHECK(m.fleeing() && m.escape.partner==guard);
            CHECK(said(g,guard,b.escape.split ? Bark::Split : Bark::Together) || said(g,guard,Bark::Break));
            const float distance=dist(b.escape.path.front(),m.escape.path.front());
            if (b.escape.split){++split;CHECK(distance>=9);}
            else if (said(g,guard,Bark::Together)) {++together;CHECK(distance<4.7f);}
            else CHECK(distance>=1.35f);
        }
        const auto mark=b.escape.danger;
        g.a[beast].pos={-45,-35};
        for (int i=0; i<380 && (b.fleeing() || g.bots[mate].fleeing()); ++i) {
            ++g.time;
            for(int j:{guard,mate})if (g.bots[j].fleeing()) {
                CHECK(g.escapeHorror(j));
                CHECK(!blocked(g.a[j].pos,g.bits) && g.bots[j].target<0);
            }
        }
        CHECK(!b.fleeing() && b.response==Response::Watch && dist(b.goal,mark)<.01f);
        CHECK(dist(g.a[guard].pos,mark)>7);
    }
    std::cout<<"Retreat choices. Hold "<<held<<", solo "<<solo<<", together "<<together<<", split "<<split<<"\n";
    CHECK(held && solo && together && split);
}

void grace() {
    auto g=staging();
    CHECK(g.openingAccuracy(0,14)==.48f);
    g.time+=16;
    CHECK(g.openingAccuracy(0,14)==.82f);
    for(int i=0;i<10;++i){g.time+=50;CHECK(g.openingAccuracy(0,14)==1);}
    g.time+=510;
    CHECK(g.openingAccuracy(0,4)==1 && g.openingAccuracy(firstScav,14)==1);
    g.time+=510;g.bots[0].firedAt=g.time-21;
    CHECK(g.openingAccuracy(0,14)==1);
    auto shoot=[&](int source,Zone zone,float range,int hp,int power) {
        auto &p=g.p[0];
        p.gear.clearGear();p.health={};
        p.health.hp[zoneIndex(zone)]=hp;
        g.a[0].hp=p.health.vitality();
        Flight hit{};hit.zone=zone;hit.distance=range;hit.target=0;
        g.pulseDamage(source,hit,power,Impact::Standard,Harm::Shard);
        return g.a[0].hp>0;
    };
    CHECK(shoot(guard,Zone::Chest,12,14,16));
    CHECK(g.p[0].grazed && g.p[0].health.hp[1]==3);
    CHECK(!shoot(guard,Zone::Chest,12,14,16));
    g.p[0].grazed=false;
    CHECK(!shoot(guard,Zone::Head,12,51,14));
    CHECK(!shoot(guard,Zone::Chest,12,14,19));
    CHECK(!shoot(guard,Zone::Chest,3,14,16));
    CHECK(!shoot(1,Zone::Chest,12,14,16));
    CHECK(!g.p[0].grazed);
}
}
int main() try {
    priority();hearing();calls();coverReload();dispatch();retreat();grace();
    std::cout<<"Battlefield decisions passed\n";
} catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
