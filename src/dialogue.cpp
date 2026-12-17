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

void Game::scream(int id,bool enclosed,bool terminal) {
    const int role=speaker(id);
    if (role<0 || (a[id].hp<=0 && !terminal)) return;
    const Reading *clip=nullptr;
    if (cast) {
        const auto &pool=cast->byCue[role][int(Cue::Terror)];
        unsigned n=0;
        for (auto i:pool) n+=cast->entries[i].mouth;
        if(n) {
            unsigned pick=(raidSeed+id+time/60)%n;
            for(auto i:pool) if(cast->entries[i].mouth && !pick--) {
                clip=&cast->entries[i];break;
            }
        } else if(!terminal)return;
    }
    deliver(id,clip ? int(clip->tone) : int(Panic),clip,terminal?2:uint8_t(enclosed));
}

bool Game::say(int id,int line,uint32_t key) {
    const int role=speaker(id);
    if(role<0 || a[id].hp<=0 || line<Quiet || line>Panic || held(id)) return false;
    if (!cast) return !key && deliver(id,line,nullptr);
    if (id>=clients) {
        if (key) return false;
        return speakCue(id,line==Quiet ? Cue::Heard : line==Challenge ? Cue::Contact : Cue::Terror);
    }
    const auto *clip=key ? cast->find(key) : cast->wheel(role,line);
    if (!clip || clip->role!=role || clip->tone!=line) return false;
    return deliver(id,line,clip);
}
bool Game::helpCall(int id) {
    // Beat one is explicitly marked as a request for assistance. Cutting
    // that line in review falls back to an ordinary challenge.
    return cast ? speakCue(id,Cue::Fight,1) : say(id,Challenge);
}
bool Game::speakCue(int id,Cue cue,int beat) {
    if (!cast || id<clients || id>=actors || cue>=Cue::Count || held(id) ||
        (a[id].hp<=0 && cue!=Cue::Last) || (cue==Cue::Last && a[id].hp>0)) return false;
    const auto role=speaker(id);
    if (role<0) return false;
    auto &s=chatter[id];
    if (s.after[int(cue)]>time) return false;
    // Rotating through a seeded list uses no gameplay RNG and doesn't
    // repeat a line until every available take for that cue has played.
    const auto seq=(raidSeed^(unsigned(id)*0x7ab47u+unsigned(cue)*0x9055u))%65536+s.played[int(cue)];
    if (cue==Cue::Fight && beat<0 && a[id].faction==1) beat=0;
    const auto *line=cast->select(role,cue,seq,beat);
    if (!line || !deliver(id,line->tone,line)) return false;
    s.played[int(cue)]++;
    int repeat=cue==Cue::Terror?712 : cue==Cue::Idle?2160 : cue==Cue::Hurt?636 :
               cue==Cue::Answer?485 : cue==Cue::Signal?528 : 1197;
    s.after[int(cue)]=uint16_t(time+repeat);
    return true;
}
bool Game::deliver(int id,int line,const Reading *clip,uint8_t swallowed) {
    const int role=speaker(id);
    if(role<0 || line<Quiet || line>Panic || (cast && !clip && !(swallowed==2 && line==Panic))) return false;
    auto &s=chatter[id];
    const bool npc=id>=clients;
    const auto cue=clip ? clip->cue : Cue::Count;
    const bool urgent=clip ? cue==Cue::Terror || cue==Cue::Last || cue==Cue::Hurt : line==Panic;
    const auto pos=a[id].pos;
    if(!swallowed && npc) {
        if ((!clip && time<s.repeat[line]) || (!urgent && time<s.next)) return false;
        // A shared patch of street gets quiet time even when the individual
        // speakers are fresh. Never queue a stale warning behind a sentence.
        if (!urgent && clip) {
            const bool shortCall=cue==Cue::Contact || cue==Cue::Horror || cue==Cue::Signal ||
                                 cue==Cue::Fight || (cue>=Cue::Rasp && cue<=Cue::Canker);
            int gap=cue==Cue::Idle ? 25*60 : shortCall ? 4*60 : 12*60;
            for (int j=clients;j<actors;j++) {
                const auto &other=chatter[j];
                if (!other.until || dist(other.spokenAt,pos)>20) continue;
                if (cue==Cue::Answer && j==s.partner && other.lastCue==Cue::Call && time>=other.until) continue;
                if (time<other.until+gap) return false;
            }
        } else if (!urgent) for(int j=clients;j<actors;j++)
            if(j!=id && a[j].hp>0 && chatter[j].until>time && dist(a[j].pos,pos)<13)return false;
    } else if(!swallowed && time<s.next)return false;
    Item head=id<clients ? p[id].gear.wear(Head) :
              id>=firstScav ? scavs[id-firstScav].gear.wear(Head) : Shell;
    emit(Sound::Dialogue,id,pos,swallowed ? 1.15f : line==Quiet?.51f:line==Panic?1.13f:.87f);
    auto &e=events.back();
    e.mass=uint8_t(wearing(role,head));
    e.tone=uint8_t(line);
    e.take=uint8_t(role);
    e.recording=clip ? clip->key:0;
    e.swallowed=uint8_t(swallowed);
    s.spokenAt=pos;
    s.lastCue=cue;
    s.until=time+(swallowed==2 ? Haunting::swallow : clip ? clip->ticks() : take(role,line).ticks());
    s.next=swallowed ? std::max(s.until,time+Haunting::spit+Haunting::flight)+26 : s.until+(npc ? 237 : 26);
    s.repeat[line]=time+(urgent?712:line==Quiet?2867:2033);
    s.answer=s.request=0;
    // Never retain an event reference across hear(), which may emit more
    // events. Only human player speech can prompt a voiced investigation.
    if(swallowed || !npc || line!=Quiet)
        hear(pos,swallowed ? 19.f : carry(line),id,false,Noise::Speech);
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
    if(cast || role==Mire || role==Veteran || (role==Lamp && type==Noise::Gear))s.request=time+13+id%11;
}

// Pair questions by their script beat. A missing or rejected reply never
// causes a different answer to be substituted.
bool Game::exchange(int id,int beat) {
    auto &s=chatter[id];
    if (!cast || time<s.next || a[id].faction!=1 || bots[id].post<0) return false;
    for (int j=clients;j<firstScav;++j) {
        if (j==id || a[j].hp<=0 || a[j].faction!=1 || bots[j].post!=bots[id].post ||
            time<bots[j].dazed || time<bots[j].trapped || held(j) || bots[j].usingCover() ||
            bots[j].target>=0 || time<chatter[j].next || chatter[j].answer ||
            dist(a[id].pos,a[j].pos)>6.7f || !clear(a[id].pos,a[j].pos,bits)) continue;
        // The reply describes the respondent's condition. A wounded caller
        // should not prompt a healthy partner to claim they are bleeding.
        if (beat==3 && a[j].wound==Bleed::None) continue;
        if (beat==2 && time-bots[j].seen>300) continue;
        if (!cast->select(speaker(j),Cue::Answer,0,beat)) continue;
        if (!speakCue(id,Cue::Call,beat)) return false;
        auto &reply=chatter[j];
        reply.answer=s.until+18+(j%11);
        reply.partner=id;
        reply.beat=beat;
        reply.request=0;
        return true;
    }
    return false;
}

void Game::catchUp(int id) {
    auto &s=chatter[id];
    const auto &v=a[id];
    const auto &b=bots[id];
    if (held(id) || b.dazed>time || b.trapped>time) {
        s.request=s.answer=s.running=0;
        return;
    }
    auto close=[&] {
        for (int j=0;j<clients;++j)
            if (a[j].hp>0 && dist(a[j].pos,v.pos)<25) return true;
        return false;
    };
    if (v.speed>3.f) ++s.running;
    else {
        if (s.running>172) speakCue(id,Cue::Spent);
        s.running=0;
    }
    if ((id>=firstScav && scavs[id-firstScav].avoiding && b.target>=0) ||
        (b.usingCover() && b.target<0)) {
        s.request=s.answer=0;
        return;
    }
    if (b.target>=0) {
        s.request=s.answer=0;
        s.heardAt=-500;
        s.lastSeen=b.target;
        s.lostAt=0;
        // Keep sentences apart. Panic and death may interrupt a line.
        if (time>=s.next && (time+id)%57==0 && b.committed>0 && time-b.committed>90) {
            if (a[b.target].faction==2) speakCue(id,Cue::Horror);
            else if (v.faction==scavFaction && v.hp<31) speakCue(id,Cue::Mercy);
            else if (b.shots>=2) speakCue(id,Cue::Fight);
            else if (v.faction==scavFaction && (raidSeed+id)%2) speakCue(id,Cue::Tease);
            else speakCue(id,Cue::Hunt);
        }
        return;
    }
    if (s.lastSeen>=0 && !s.lostAt) s.lostAt=time;
    if (s.lostAt && time-s.lostAt>45) {
        if (a[s.lastSeen].hp>0 && time-b.seen<205) {
            if ((id+raidSeed)%3==0) exchange(id,2);
            speakCue(id,Cue::Lost);
        }
        s.lastSeen=-1;s.lostAt=0;
    }
    if (s.answer && s.answer<=time) {
        s.answer=0;
        const int j=s.partner;
        if (j>=clients && a[j].hp>0 && !held(j) && dist(v.pos,a[j].pos)<7 &&
            clear(a[j].pos,v.pos,bits)) speakCue(id,Cue::Answer,s.beat);
    }
    if (s.request && s.request<=time) {
        s.request=0;
        if (b.investigating && !s.answer) {
            if ((id+raidSeed)%3==1) exchange(id,1);
            speakCue(id,(id+time/180)%2?Cue::Heard:Cue::Sweep);
        }
    }
    if (time<s.next || b.investigating || b.suspect>=0 || b.responding(time) || time<b.evadeUntil) return;
    if (s.heardAt>=0 && time-s.heardAt>=97 && time>=b.searchUntil) {
        if (time-b.searchUntil<240) speakCue(id,Cue::Clear);
        s.heardAt=-500;
        return;
    }
    if (conditions.sounded && time==conditions.sounded+18+id && dist(v.pos,passages(bits)[conditions.watch])<17)
        speakCue(id,Cue::Signal,3);
    if (conditions.serviceUntil && time==conditions.serviceUntil-90*60+20+id &&
        dist(v.pos,world(bits).exits[serviceExit(bits)])<12) {
        if (v.faction==1 && id%2) exchange(id,5);
        else speakCue(id,Cue::Signal,4);
    }
    if ((time+id*131+int(raidSeed%971))%1069!=0 || !close()) return;
    for (int i=0;i<int(world(bits).doors.size());i++) {
        const auto d=world(bits).doors[i];
        if (open(bits,i) && dist(v.pos,d)<4.7f && clear(v.pos,d,bits)) {
            speakCue(id,Cue::Signal,1);
            return;
        }
    }
    if (v.faction==1 && exchange(id,3)) return;
    if (b.fearing>=0 && b.evadeAt>0 && time-b.evadeAt<300) exchange(id,4);
    else if (!b.alert && v.speed<1.4f && time>290) speakCue(id,Cue::Idle);
}

void Game::conversation() {
    for(int id=clients;id<actors;++id) {
        if(a[id].hp<=0 || a[id].faction==2)continue;
        if(cast) {catchUp(id);continue;}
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
