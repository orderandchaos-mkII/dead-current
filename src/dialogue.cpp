#include "dialogue.hpp"
namespace dc {
using namespace dialogue;
int Game::speaker(int id) const {
    if(id<0 || id>=actors || a[id].faction==2)return -1;
    if(a[id].faction!=1)return a[id].raider();
    // Alternate voices within each uniform, even on a crowded post.
    const int type=a[id].costume()-5;
    int alternate=(raidSeed>>type)&1;
    for(int j=clients;j<id;++j)
        if(a[j].faction==1 && a[j].costume()==a[id].costume())alternate^=1;
    return Veteran+2*type+alternate;
}

bool Game::say(int id,int line) {
    const int role=speaker(id);
    if(role<0 || a[id].hp<=0 || line<Quiet || line>Panic)return false;
    auto &s=chatter[id];
    const bool npc=id>=clients, urgent=line==Panic;
    const auto pos=a[id].pos;
    if(npc) {
        if(time<s.repeat[line] || (!urgent && time<s.next))return false;
        if(!urgent)for(int j=clients;j<actors;j++)
            if(j!=id && a[j].hp>0 && chatter[j].until>time && dist(a[j].pos,pos)<13)return false;
    } else if(time<s.next)return false;
    Item head=id<clients ? p[id].gear.wear(Head) :
              id>=firstScav ? scavs[id-firstScav].gear.wear(Head) : Shell;
    const auto cover=wearing(role,head);
    emit(Sound::Dialogue,id,pos,line==Quiet?.51f:urgent?1.13f:.87f);
    auto &e=events.back();
    e.mass=uint8_t(cover);
    e.tone=uint8_t(line);
    e.take=uint8_t(role);
    s.until=time+take(role,line).ticks();
    s.next=s.until+(npc ? 237 : 26);
    s.repeat[line]=time+(urgent?712:line==Quiet?2867:2033);
    s.answer=s.request=0;
    // A real source can start an investigation. Speech cannot recursively
    // trigger another spoken reply simply by being audible.
    if(!npc || line!=Quiet)hear(pos,carry(line),id,false,Noise::Speech);
    return true;
}

void Game::heardBy(int id,int who,Noise type,bool fresh) {
    auto &s=chatter[id];
    const int role=speaker(id);
    if(role<0)return;
    if(type==Noise::Speech && who>=clients)return;
    if(type==Noise::Step && who>=0) {
        if(role==Keeper && who!=s.boot && time-s.bootTick<104)s.request=time+21;
        s.bootTick=time;
        s.boot=who;
    }
    if(!fresh)return;
    s.heardAt=time;
    if(role==Mire || role==Veteran || (role==Lamp && type==Noise::Gear))s.request=time+13+id%11;
}

void Game::conversation() {
    for(int id=clients;id<actors;++id) {
        if(a[id].hp<=0 || a[id].faction==2)continue;
        auto &s=chatter[id];
        const auto &b=bots[id];
        if(b.target>=0 || b.dazed>time || b.clashUntil>time || b.evadeUntil>time) {
            s.request=s.answer=0;
            s.heardAt=-500;
            continue;
        }
        if(s.request && s.request<=time) {
            s.request=0;
            if(b.investigating)say(id,Quiet);
        }
        if(s.answer && s.answer<=time) {
            s.answer=0;
            const int partner=s.partner;
            if(!b.investigating && partner>=clients && a[partner].hp>0 &&
               dist(a[partner].pos,a[id].pos)<7 && clear(a[partner].pos,a[id].pos,bits))
                say(id,Quiet);
        }
        if(b.investigating || b.suspect>=0 || s.heardAt<0 || time-s.heardAt<97 ||
           time<b.searchUntil || speaker(id)!=Clerk)continue;
        // Only a search that genuinely went cold can produce a false alarm.
        s.heardAt=-500;
        if(!say(id,Quiet))continue;
        for(int j=clients;j<firstScav;++j) {
            if(a[j].hp<=0 || speaker(j)!=Bully || dist(a[id].pos,a[j].pos)>7 ||
               !clear(a[id].pos,a[j].pos,bits))continue;
            chatter[j].answer=s.until+21;
            chatter[j].partner=id;
            break;
        }
    }
}
} // namespace dc
