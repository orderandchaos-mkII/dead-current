#include "net.hpp"
#include "field-lanes.hpp"
#include "dialogue.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace {
#define CHECK(x) do { if(!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #x); } while(false)
constexpr int lead=clients;
using Duty=Bot::Order;
Game testRaid(int district=mapSize::first) {
    Game g(1986);
    CHECK(g.selectDistrict(district));
    CHECK(g.command(0,{Action::Deploy}));
    g.bits.doors=0x3fff;
    g.time=240;
    for(int i=lead;i<actors;i++) {g.a[i]={};g.bots[i]={};}
    g.events.clear();g.effects.clear();
    return g;
}
void facePlayer(Game &g,int id,Vec p) {
    auto &b=g.bots[id];
    auto &v=g.a[id];
    b={};v={};v.hp=65;
    v.faction=1;v.pos=b.home=b.station=b.patrol=p;
    b.goal=g.a[0].pos;b.target=0;b.seen=b.committed=g.time;b.post=0;
    b.sightHeight=g.a[0].eye(g.bits);
    v.yaw=std::atan2(b.goal.x-p.x,p.z-b.goal.z);
    b.issued.frame=Lumen;
}
void corners() {
    for(int district:dc::mapSize::rotation) {
        Game g=testRaid(district);
        int covered=0,peeked=0,returned=0,solid=0;
        for (int i=0;i<WorldState::gates;i++) {
            g.raidSeed=128+i;
            const auto &door=world(g.bits).doors[i];
            const Vec axis=door.crosswise ? Vec{1,0} : Vec{0,1};
            auto &player=g.a[0];
            Vec normal=axis*(i%2?1.f:-1.f);
            for(auto &t:trial::layout(district).thresholds)if(t.gate==i)normal=t.out;
            Vec from=door-normal*1.36f;
            player.pos=door+normal*6.5f;
            if (blocked(player.pos,g.bits) || blocked(from,g.bits)) continue;
            facePlayer(g,lead,from);
            if (!g.sight(lead,0)) continue;
            auto &v=g.a[lead];
            auto &b=g.bots[lead];
            g.damage(lead,6,0,Zone::LeftArm);
            CHECK(b.underFire>g.time);
            bool hidden=false,peek=false,replied=false;
            for(int k=0;k<240;k++) {
                g.time++;
                player.hp=100;g.p[0].health={};
                g.events.clear();g.effects.clear();
                const Vec old=v.pos;
                g.think(lead);
                CHECK(!blocked(v.pos,g.bits) && dist(old,v.pos)<.11f);
                for (auto &e:g.events) if(e.kind==Sound::Pulse && e.who==lead) {
                    CHECK(g.sight(lead,0));
                    if(peek)replied=true;
                }
                if(b.order==Duty::Hide && v.duck>.93f) {
                    CHECK(v.pose==1 && !g.sight(lead,0));
                    hidden=true;
                }
                if(hidden && b.order==Duty::Peek) peek=true;
                if(replied)break;
            }
            // A corrugated wall can be seen through by the simulated
            // projectile. A solid jamb must be usable as cover. Sheet
            // buildings may still have an independent crate or partition.
            const bool reinforced=std::any_of(world(g.bits).blocks.begin(),world(g.bits).blocks.end(),
                [&](const Block &w){return !w.sheet && !w.y && w.h>=2.9f && inside(door+Vec{axis.z,axis.x}*(door.width*.5f+.54f),w);});
            if (reinforced) {
                ++solid;
                if(!hidden || !peek)std::cerr<<districts[district].name<<" door "<<i<<" "<<hidden<<" "<<peek<<std::endl;
                CHECK(hidden && peek);
            }
            covered+=hidden;peeked+=peek;returned+=replied;
        }
        std::cout<<districts[district].name<<" / "<<covered<<" sheltered, "<<peeked<<" peeked, "
                 <<returned<<" reacquired and returned fire\n";
        CHECK(solid>=4 && peeked==covered && returned>=solid);
    }
}
void warning() {
    auto g=testRaid();
    auto &b=g.bots[lead];
    g.a[0].pos=field::yard+Vec{0,8};
    facePlayer(g,lead,field::yard-Vec{0,1});
    b.target=-1;b.seen=-600;
    Flight shot;
    auto &s=shot.trail;
    s.from=field::yard+Vec{.8f,8};s.to=field::yard+Vec{.8f,-5};s.y=s.h=elevation(field::yard,g.bits)+1.25f;
    g.flyby(0,shot);
    CHECK(b.underFire>g.time && b.target==-1 && b.seen==-600);
    const Vec reported=b.goal;
    g.a[0].pos={35,39};
    CHECK(g.fight(lead) && !b.approach.empty() && g.a[lead].speed>.1f);
    CHECK(dist(b.goal,reported)<.01f && b.target<0 && b.shots==0);
    // A near miss at the opposite face of a shut door has no direct path.
    auto wall=testRaid();
    const Vec door=world(wall.bits).doors[1];
    const Vec axis=world(wall.bits).doors[1].crosswise?Vec{1,0}:Vec{0,1};
    wall.bits.doors^=2;
    wall.a[0].pos=door+axis*6;
    facePlayer(wall,lead,door-axis*.63f);
    s.from=wall.a[0].pos;s.to=door+axis*.24f;s.y=s.h=elevation(door,wall.bits)+1.25f;
    wall.flyby(0,shot);
    CHECK(!wall.bots[lead].underFire);
    wall.bits.doors|=2;
    wall.flyby(0,shot);
    CHECK(wall.bots[lead].underFire>wall.time);
}
void squad() {
    auto g=testRaid();
    g.a[0].pos=field::yard-Vec{0,9};
    CHECK(clear(g.a[0].pos,field::yard+Vec{0,7},g.bits));
    int rush=0,apart=0,holds=0;
    for (int seed=0;seed<128;seed++) {
        g.raidSeed=seed;
        for(int j=0;j<3;j++) facePlayer(g,lead+j,field::yard+Vec{2.f*(j-1),7});
        vector<Vec> spots;
        int runners=0;
        for (int j=lead;j<lead+3;j++) {
            auto &b=g.bots[j];
            b.cd=1;
            CHECK(g.fight(j));
            runners+=b.order==Duty::Rush;
            holds+=b.order==Duty::Hold;
            if(b.approach.empty())continue;
            for(auto p:spots) CHECK(dist(p,b.approach.back())>.73f);
            spots.push_back(b.approach.back());
        }
        CHECK(runners<=1);
        rush+=runners;apart+=spots.size()>1;
    }
    CHECK(rush>6 && holds>4 && apart>=118);
    // No observation through the cloud. Moving the hidden player cannot
    // steer an enemy to their fresh position.
    auto &b=g.bots[lead];
    g.beacons[0]={field::yard-Vec{0,1},g.time+556,FogCapsule};
    const Vec last=b.goal;
    g.a[0].pos.x+=1.9f;b.cd=0;
    CHECK(!g.fireGuard(lead,0,14));
    g.perceive(lead);
    CHECK(b.target<0 && dist(last,b.goal)<.01f);
}
void partners() {
    using namespace dialogue;
    auto g=testRaid();
    g.a[0].pos=field::yard-Vec{0,11.5f};
    for (int j=0;j<3;j++) {
        facePlayer(g,lead+j,field::yard+Vec{0,2.f+j});
        g.bots[lead+j].target=-1;
    }
    auto cast=std::make_shared<Library>();
    auto add=[&](int who,Cue cue,int beat) {
        Reading clip;
        clip.key=uint32_t(cast->entries.size()+1);clip.role=g.speaker(who);
        clip.cue=cue;clip.beat=beat;clip.samples=rate;
        cast->byCue[clip.role][int(cue)].push_back(uint16_t(cast->entries.size()));
        cast->entries.push_back(clip);
    };
    g.cast=cast;
    add(lead,Cue::Call,3);
    add(lead+1,Cue::Answer,3);
    add(lead+2,Cue::Answer,3);
    CHECK(!g.exchange(lead,3) && g.events.empty());
    g.a[lead+2].wound=Bleed::Light;
    CHECK(g.exchange(lead,3) && g.chatter[lead+1].answer==0);
    const int at=g.chatter[lead+2].answer;
    CHECK(at>g.chatter[lead].until && g.events.size()==1 && g.events.back().who==lead);
    g.time=at;
    g.catchUp(lead+2);
    CHECK(g.events.size()==2 && g.events.back().who==lead+2);
    CHECK(g.chatter[lead+2].lastCue==Cue::Answer && !g.exchange(lead,3));
}
void pose() {
    auto g=testRaid();
    g.a[0].pos={0,70};
    facePlayer(g,lead,{0,62});
    g.enterScav(0,{0,73});
    for (int id:{lead,firstScav}) {
        auto &v=g.a[id];
        v.braced=true;
        v.pose=1;v.lean=-.22f;v.duck=.76f;v.speed=2.81f;
        v.stride=31;v.pitch=-.43f;v.bearing=64;
    }
    Snapshot packet;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),packet));
    for(int id:{lead,firstScav}) {
        auto &q=packet.a[id];
        CHECK(q.braced && q.pose==1 && !q.creeping() && !q.jump && q.stride==31);
        CHECK(std::abs(q.bearing-64)<3 && std::abs(q.pitch+.43f)<.024f);
        CHECK(std::abs(q.lean+.22f)<.012f && std::abs(q.duck-.76f)<.01f);
    }
}
}
int main() try {
    warning();squad();pose();partners();corners();
} catch (const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
