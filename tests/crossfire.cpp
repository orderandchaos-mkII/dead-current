#include "dialogue.hpp"
#include "acoustic-space.hpp"
#include <iostream>
#include <stdexcept>
using namespace dc;

namespace {
int district=0,seed=0,kind=0;
#define CHECK(x) do {if(!(x)) throw std::runtime_error(std::to_string(district)+" / "+std::to_string(seed)+" / "+std::to_string(kind)+" / "+std::to_string(__LINE__)+" " #x);} while(false)
int first(const Game &g,int faction,bool named=false) {
    for (int j=clients;j<operatorSlot;++j)
        if (g.a[j].hp>0 && g.a[j].faction==faction && g.a[j].named()==named)return j;
    return -1;
}
void casualty() {
    Game g(seed);
    CHECK(g.selectDistrict(district));
    CHECK(g.command(0,{Action::Deploy}));
    g.time=militiaStart;
    g.musterWatch();
    const int guard=first(g,1), beast=first(g,2), resident=first(g,2,true);
    CHECK(guard>=clients && beast>=clients && resident>=firstVisitor);
    const int victim=kind==0 ? guard : kind==1 ? beast : resident;
    const int killer=kind==0 ? beast : guard;
    const auto old=g.a[victim];
    const int post=g.bots[victim].post;
    g.chatter[victim].next=g.time+12000;
    g.bots[victim].target=killer;
    g.damage(victim,5000,killer,Zone::Head);
    CHECK(!g.a[victim].hp);
    const int due=g.relief.replacementAt[victim];
    CHECK(due>=g.time+60*60 && due<=g.time+120*60 && due==g.relief.nextReplacement);
    const auto bodies=g.loot.size();
    // Regular district shifts and nest waves must respect this death's timer.
    g.time=due-1;
    g.relief.waveAt=g.relief.checkAt=g.relief.horrorAt=g.time;
    g.relieveWatch();
    g.relieveHorrors();
    g.relieveCasualties();
    CHECK(!g.a[victim].hp && g.relief.replacementAt[victim]==due);
    CHECK(g.relief.guardsReplaced==0 && g.relief.horrorsReplaced==0);
    g.time=due;
    g.relieveCasualties();
    auto &a=g.a[victim];
    const auto &b=g.bots[victim];
    CHECK(a.hp>0 && g.relief.replacementAt[victim]==0);
    CHECK(a.faction==old.faction && a.visitor()==old.visitor());
    CHECK(b.target==-1 && b.suspect==-1 && b.attacker==-1 && !b.fleeing());
    CHECK(!g.chatter[victim].next && !g.chatter[victim].request);
    CHECK(bodies==g.loot.size());
    CHECK(g.relief.guardsReplaced==(kind==0) && g.relief.horrorsReplaced==(kind!=0));
    if(!kind)CHECK(b.post==post && b.joining && !b.approach.empty() && a.costume()==old.costume());
    if(kind==1) {
        CHECK(hollow(a)==hollow(old));
        const auto &border=trial::layout(g.bits.district).perimeter;
        CHECK(border.size()==4);
        CHECK(a.pos.x>border[0].a.x && a.pos.x<border[2].a.x);
        CHECK(a.pos.z>border[0].a.z && a.pos.z<border[2].a.z);
    }
    const auto hp=a.hp;
    a.hp=0;
    CHECK(g.unseenEntry(a.pos));
    a.hp=hp;
    g.time+=200;
    g.relieveCasualties();
    CHECK(g.relief.guardsReplaced+g.relief.horrorsReplaced==1);
    // Killing one yourself or leading a rival raider into it does not start
    // the crossfire timer. Ordinary district replenishment remains available.
    const int source=seed%2 ? firstScav : 0;
    g.damage(victim,5000,source,Zone::Head);
    CHECK(!a.hp && !g.relief.replacementAt[victim]);
}

// Let the two sides find one another without a player crossing a trigger,
// firing or leading them together. Only opposing kills reserve a slot.
void unattended() {
    Game g(seed);
    CHECK(g.selectDistrict(district));
    CHECK(g.command(0,{Action::Deploy}));
    g.a[0].pos={-440,-450};
    for(int i=firstScav;i<actors;++i)g.a[i].hp=0;
    bool guard=false, creature=false;
    for(int i=0;i<90*60 && !(guard && creature);++i) {
        g.events.clear();g.effects.clear();
        g.step();
        for(const auto &e:g.events)if(e.kind==Sound::Dialogue)CHECK(dialogue::valid(e));
        for(int j=clients;j<operatorSlot;++j) if(g.relief.replacementAt[j]) {
            guard|=g.a[j].faction==1;
            creature|=g.a[j].faction==2;
        }
    }
    CHECK(guard && creature);
}

void rearExit() {
    Game g(seed);
    CHECK(g.selectDistrict(district));
    CHECK(g.command(0,{Action::Deploy}));
    g.bits.doors=0x3fff;
    for(int j=clients;j<actors;++j)g.a[j]={};
    const int caller=clients,partner=clients+1;
    const auto &map=trial::layout(district);
    auto post=[&](Vec where,Vec side) {
        for(int id:{caller,partner}) {
            auto &v=g.a[id];
            v.faction=1;v.hp=65;
            v.pos=id==caller?where:where+side;
            g.bots[id]={};
            g.bots[id].post=1;
            g.chatter[id]={};
        }
        g.events.clear();
    };
    auto said=[&](int id,dialogue::Bark call) {
        for(const auto &e:g.events)
            if(e.kind==Sound::Dialogue && e.who==id && e.bearing==int(call))return true;
        return false;
    };
    auto &m=g.bots[partner];
    bool assigned=false;
    for(const auto &room:map.interiors) {
        if(room.doors<2)continue;
        const auto &near=map.thresholds[room.first];
        const Vec start=near.at+near.out*1.65f, side={-near.out.z*1.65f,near.out.x*1.65f};
        if(blocked(start,g.bits) || blocked(start+side,g.bits))continue;
        const Vec mark=near.at-near.out*1.5f;
        post(start,side);
        g.time=1000+room.first;
        CHECK(g.assignSupport(caller,partner,mark,true));
        if(m.assignment!=Directive::Rear)continue;
        CHECK(!m.approach.empty() && said(caller,dialogue::Bark::Rear));
        CHECK(dist(m.postMove,near.at)>2.f);
        bool other=false;
        for(int i=1;i<room.doors;++i)
            other|=dist(m.postMove,map.thresholds[room.first+i].at)<.6f;
        CHECK(other && clear(m.approach.front(),m.postMove,g.bits));
        const Vec destination=m.approach.front();
        while(g.time<m.reportUntil && !m.approach.empty()){
            CHECK(g.watchDuty(partner));
            ++g.time;
        }
        CHECK(dist(g.a[partner].pos,destination)<.1f && m.target<0);
        assigned=true;
        break;
    }
    CHECK(assigned);
    // A shutter closing across a route invalidates it. Never confirm arrival.
    for(const auto &door:map.thresholds) {
        if(door.gate<0)continue;
        const Vec start=door.at+door.out*2.f;
        post(start+door.out,door.out*(-1.f));
        m.leader=caller;
        m.reportUntil=g.time+600;
        m.assignment=Directive::Flank;
        m.order=Bot::Order::Skirt;
        m.approach={door.at-door.out*2.f};
        m.approachDoors=g.bits.doors;
        m.report=m.postMove=door.at;
        g.bits.doors&=~(1u<<door.gate);
        g.watchDuty(partner);
        CHECK(m.assignment==Directive::None);
        CHECK(said(partner,dialogue::Bark::Blocked) && !said(partner,dialogue::Bark::Set));
        return;
    }
    CHECK(false);
}
}
int main() {
    for(int area:mapSize::rotation) {
        district=area;
        for(seed=0;seed<4;++seed)
            for(kind=0;kind<3;++kind)casualty();
        seed=0;
        rearExit();
        unattended();
    }
    std::cout<<"Screened crossfire relief passed across all districts\n";
}
