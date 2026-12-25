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
    const auto call=terminal ? Bark::Taken : Bark::Grab;
    if (!cast || cast->action(role,int(call))) {
        deliver(id,Panic,nullptr,terminal ? 2 : uint8_t(enclosed),uint8_t(call));
        return;
    }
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
    return commandVoice(id,Directive::Support);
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
    s.after[int(cue)]=time+repeat;
    return true;
}
bool Game::bark(int id,Bark call) {
    if (id<clients || !eligible(id,speaker(id),int(call)) || a[id].hp<=0 || held(id) ||
        bots[id].dazed>time || bots[id].trapped>time) return false;
    auto &s=chatter[id];
    const bool fighting=call==Bark::Fighting || call==Bark::StillUp || call==Bark::Heavy;
    if (time<s.nextBark[int(call)] || (fighting && time<s.fightAt))return false;
    if (!deliver(id,toneFor(call),nullptr,0,uint8_t(call)))return false;
    if(fighting)s.fightAt=time+7*60;
    s.nextBark[int(call)]=time+(call==Bark::Wound || call==Bark::Bitten ? 11 : 19)*60;
    ++s.reactions;
    return true;
}
bool Game::sighting(int id,int target) {
    if (id<clients || id>=actors || a[id].hp<=0 || a[id].faction==2 ||
        target<clients || target>=firstScav || a[target].hp<=0 || a[target].faction!=2 ||
        !sight(id,target))return false;
    auto &s=chatter[id];
    if (time-s.warnAt<230 || (s.warning==target && time-s.warnAt<720))return false;
    for(int j=clients;j<actors;++j) {
        const auto &other=chatter[j];
        if(other.warning==target && time-other.warnAt<243 && dist(a[id].pos,other.spokenAt)<16)return false;
    }
    const auto &q=a[target];
    const auto call=q.named() ? Bark(int(Bark::Operator)+int(q.visitor())) :
                                 Bark(int(Bark::Rasp)+int(hollow(q)));
    // A panicked observer may only manage a generic warning.
    const bool close=dist(a[id].pos,q.pos)<4;
    if(!bark(id,close && (raidSeed+id+target)%3==0 ? Bark::Horror : call))return false;
    s.warnAt=time;
    s.warning=target;
    return true;
}
void Game::fightVoice(int id,int target,bool hit) {
    if (id<clients || id>=actors || a[id].hp<=0 || a[id].faction==2 ||
        target<clients || target>=firstScav) return;
    const auto &q=a[target];
    if (q.faction!=2)return;
    if (q.hp<=0) {
        if(hit)bark(id,Bark::Down);
        return;
    }
    // The firing solution just confirmed exposure. Only describe a charge
    // aimed down our line while the creature is actually attacking.
    const bool charge=q.named() ? q.action()==Gesture::Strike : bots[target].rushing>time;
    Vec gap=a[id].pos-q.pos, face=front(q.yaw);
    if(charge && gap.len()<11 && gap.x*face.x+gap.z*face.z>gap.len()*.83f) {
        bark(id,Bark::Closing);
        return;
    }
    if (bots[id].shots<2 || time<chatter[id].until+29 || time<chatter[id].fightAt)return;
    if (a[id].costume()==5 && bots[id].shots>=3) {
        for(int j=clients;j<firstVisitor;++j) {
            if (j==id || a[j].hp<=0 || a[j].faction!=1 || bots[j].target!=target ||
                time-bots[j].firedAt>55 || dist(a[j].pos,a[id].pos)>14 ||
                !clear(a[j].pos,a[id].pos,bits))continue;
            if (bark(id,Bark::Heavy))return;
            break;
        }
    }
    if(hit && bots[id].shots>=3)bark(id,Bark::StillUp);
    else if((raidSeed+id+bots[id].shots)%4==0)bark(id,Bark::Fighting);
}
bool Game::commandVoice(int id,Directive order) {
    if (id<clients || id>=firstVisitor || a[id].faction!=1 || order>=Directive::None)return false;
    if (order==Directive::Hollow)return sighting(id,bots[id].suspect);
    return bark(id,order==Directive::Support ? Bark::Support : Bark(int(Bark::Cover)+int(order)));
}
bool Game::deliver(int id,int line,const Reading *clip,uint8_t swallowed,uint8_t command) {
    const int role=speaker(id);
    if(role<0 || line<Quiet || line>Panic || (cast && !command && !clip && !(swallowed==2 && line==Panic))) return false;
    if(command && (!eligible(id,role,command) || line!=toneFor(Bark(command)) || clip ||
                   (swallowed && command>wheelEnd)))return false;
    const auto *edit=command && cast ? cast->action(role,command) : nullptr;
    if (command && cast && !edit)return false;
    auto &s=chatter[id];
    const bool npc=id>=clients;
    const auto cue=clip ? clip->cue : Cue::Count;
    const bool urgent=clip ? cue==Cue::Terror || cue==Cue::Last || cue==Cue::Hurt : line==Panic;
    const auto pos=a[id].pos;
    const bool captive=command && command<=wheelEnd;
    const bool retreat=command>=int(Bark::Together) && command<=int(Bark::Break);
    if(!swallowed && !captive && npc) {
        if (command && time<s.until && !urgent)return false;
        const bool immediate=retreat || (command>=int(Bark::Cover) && command<=int(Bark::Rear)) || (command>=int(Bark::Closing) && command<=int(Bark::Down)) ||
                             command==int(Bark::Ack) || command==int(Bark::Set) || command==int(Bark::Blocked) ||
                             (command>=int(Bark::Horror) && command<=int(Bark::Kiln));
        if ((!command && !clip && time<s.repeat[line]) || (!urgent && !immediate && time<s.next)) return false;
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
    } else if(!swallowed && !captive && time<s.next)return false;
    Item head=id<clients ? p[id].gear.wear(Head) :
              id>=firstScav ? scavs[id-firstScav].gear.wear(Head) : Shell;
    emit(Sound::Dialogue,id,pos,swallowed ? 1.15f : line==Quiet?.51f:line==Panic?1.13f:.87f);
    auto &e=events.back();
    e.mass=uint8_t(id<clients?wearing(a[id].outfit,head):wearing(role,head));
    e.tone=uint8_t(line);
    e.take=uint8_t(role);
    e.recording=clip ? clip->key:0;
    e.bearing=command;
    e.swallowed=uint8_t(swallowed);
    s.spokenAt=pos;
    s.lastCue=cue;
    s.until=time+(swallowed==2 ? Haunting::swallow : edit ? edit->ticks() :
                  command ? dialogue::orders[orderIndex(role,command)].ticks() :
                  clip ? clip->ticks() : take(role,line).ticks());
    s.next=swallowed ? std::max(s.until,time+Haunting::spit+Haunting::flight)+26 : s.until+(npc ? 237 : 26);
    if(!command)s.repeat[line]=time+(urgent?712:line==Quiet?2867:2033);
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
    if(!fresh)return;
    s.heardAt=time;
    s.stimulus=type;
    s.request=time+13+id%11;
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

// Optional imported question-and-answer pairs have explicit beats. If the
// partner moved off or a fight started, drop the reply instead of queuing it.
void Game::catchUp(int id) {
    auto &s=chatter[id];
    if (!s.answer)return;
    const int j=s.partner;
    const auto &b=bots[id];
    if(j<clients || j>=firstVisitor || a[j].hp<=0 || held(j) || held(id) ||
       b.dazed>time || b.trapped>time || b.target>=0 || b.usingCover() || b.fleeing() ||
       bots[j].target>=0 || bots[j].fleeing() || dist(a[id].pos,a[j].pos)>=7 ||
       (s.beat==3 && a[id].wound==Bleed::None)) {
        s.answer=0;
        return;
    }
    if(time<s.answer)return;
    s.answer=0;
    if(clear(a[j].pos,a[id].pos,bits))speakCue(id,Cue::Answer,s.beat);
}

void Game::conversation() {
    for(int id=clients;id<actors;++id) {
        if(a[id].hp<=0 || a[id].faction==2)continue;
        auto &s=chatter[id];
        const auto &b=bots[id];
        if (held(id) || b.dazed>time || b.trapped>time || b.evadeUntil>time || b.fleeing()) {
            s.answer=s.request=s.replyAt=s.dispatchAt=0;
            s.lastSeen=-1;
            continue;
        }
        if(s.dispatchAt && time>=s.dispatchAt)relayOrder(id);
        if(cast && s.answer)catchUp(id);
        if(a[id].faction==1 && time>=s.next && (time+id)%23==0) {
            for (int victim:{int(choir.captive),int(haunt.captive)}) {
                if (victim<clients || victim>=firstVisitor || a[victim].faction!=1 ||
                    a[victim].hp<=0 || !held(victim) || dist(a[id].pos,a[victim].pos)>11 ||
                    !clear(a[id].pos,a[victim].pos,bits))continue;
                if (bark(id,Bark::Infighting))break;
            }
        }
        if(s.replyAt && time>=s.replyAt) {
            s.replyAt=0;
            if (b.responding(time) && b.leader==s.replyTo && a[b.leader].hp>0 && b.target<0 &&
                b.assignment!=Directive::None && dist(a[id].pos,a[b.leader].pos)<19) {
                const bool fixed=b.assignment==Directive::Hold || b.assignment==Directive::Cover;
                if(fixed && !b.usingCover())bark(id,Bark::Set);
                else if(a[id].speed>.1f)bark(id,Bark::Ack);
            }
        }
        if(b.target>=0) {
            s.request=0;
            s.lastSeen=b.target;
            continue;
        }
        if (s.lastSeen>=0 && time-b.seen>48) {
            if (time-b.seen<99 && a[s.lastSeen].hp>0 && !b.usingCover() && !b.investigating() &&
                !sight(id,s.lastSeen) && (raidSeed+id)%3==0)bark(id,Bark::Lost);
            s.lastSeen=-1;
        }
        if (s.request && s.request<=time) {
            s.request=0;
            if(!b.investigating() || b.responding(time) || time-s.heardAt>48)continue;
            if (s.stimulus==Noise::Gunshot)bark(id,Bark::Shots);
            else if (s.stimulus==Noise::Step && (raidSeed+id)%2==0)bark(id,Bark::Steps);
            else say(id,Quiet);
        }
    }
}
} // namespace dc
