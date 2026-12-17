#include "game.hpp"
#include "navigation.hpp"
#include "dialogue.hpp"
#include "audio.hpp"

namespace dc {
bool Game::huntingRaiders(int id) const {
    if (id<clients || id>=firstScav || a[id].hp<=0) return false;
    const auto &b=bots[id];
    if (b.distracted>time || b.dazed>time || b.trapped>time) return false;
    if (b.target>=0 && a[b.target].hp>0 && (b.target<clients || a[b.target].faction==scavFaction))
        return true;
    return time<b.pursuitUntil;
}

bool Game::clash(int id,int other) const {
    // Guard and Hollow normally give one another space. They can cross
    // paths in a close chase or respond to an actual injury. A distant
    // chase is never an invitation for the entire district to pile in.
    if (time<bots[id].clashUntil && (bots[id].target==other || bots[id].suspect==other)) return true;
    return dist(a[id].pos,a[other].pos)<12 &&
           (huntingRaiders(id) || huntingRaiders(other) || time<bots[id].clashUntil);
}
bool Game::guarded(Vec point,float radius) const {
    for (int j=clients;j<firstScav;++j) {
        const auto &post=bots[j];
        if (a[j].hp<=0 || a[j].faction!=1 || post.post<0 || dist(point,post.station)>radius) continue;
        if (dist(post.station,a[j].pos)<18) return true;
    }
    return false;
}
void Game::recoilFrom(int id,int other,Vec danger,int duration) {
    auto &b=bots[id];
    if (huntingRaiders(id) || b.clashUntil>time || b.dazed>time || b.trapped>time) return;
    if (b.evadeUntil>time && b.fearing!=other &&
        dist(a[id].pos,b.danger)<dist(a[id].pos,danger)) return;
    if (b.evadeUntil<=time || dist(danger,b.danger)>2.8f) b.evadeAt=0;
    b.standDown();
    a[id].lean=0;
    a[id].pose=0;
    b.danger=danger;
    b.fearing=other;
    b.evadeUntil=time+duration;
    b.door=-1;
    b.until=0;
}

void Game::wildCalls() {
    for (int i=clients;i<firstScav;++i) {
        const auto &beast=a[i];
        auto &b=bots[i];
        if (beast.hp<=0 || beast.faction!=2 || beast.named() || b.dazed>time || b.release || b.rushing>time) continue;
        uint8_t nearby=0;
        bool close=false,urgent=false,overlap=false;
        for (int j=0;j<clients;++j) if (a[j].hp>0) {
            float d=dist(a[j].pos,beast.pos);
            if (d<((b.listeners&(1<<j))?39.f:34.f)) {
                nearby|=1<<j;
                overlap|=time-lastApproach[j]<24;
            }
            close|=d<21;
            urgent|=d<11 || b.target==j;
        }
        if (!b.nextCall) b.nextCall=time+54+(i*61)%193;
        const bool arrival=(nearby&~b.listeners) && time-b.lastCall>=102;
        b.listeners&=nearby;
        if (!arrival && time<b.nextCall && !(close && time-b.lastCall>244 && b.lastCall>0)) continue;
        // Stagger a cluster of distant calls when entering range. Avoid a
        // false chorus on deployment, but never queue an imminent warning.
        if ((overlap && !urgent) || b.answerAt ||
            (b.target>=0 && b.cd<.26f && time-b.lastCall<330)) continue;
        b.listeners=nearby;
        for (int j=0;j<clients;++j) if (nearby&(1<<j)) lastApproach[j]=time;
        b.lastCall=time;
        b.nextCall=time+(close?167:263)+(i*73+time/7)%115;
        emit(Sound(int(Sound::BreathRasp)+hollow(beast)),i,beast.pos,1.1f);
    }
}

void Game::warnPatrol(int id,Vec where,Sound sound,float volume) {
    if (id<clients || id>=firstScav || a[id].hp<=0) return;
    const bool scrape=sound==Sound::Scrape;
    for (int j=clients;j<firstScav;++j) {
        const auto &guard=a[j];
        if (guard.faction!=1 || guard.hp<=0 || dist(guard.pos,where)>(scrape?10.f:27.f)
            || clash(j,id) || huntingRaiders(j)) continue;
        // Use the same apparent opening as the player mixer. There is no
        // secret direct line to a caller behind a concrete wall.
        auto paths=acoustics(guard.pos,guard.yaw,where,bits);
        float loudest=0;
        Vec apparent{};
        for (int k=0;k<paths.count;k++) {
            const auto &path=paths.route[k];
            float received=path.gain*volume*(path.cutoff<1100 ? .56f : 1.f)*(scrape?.53f:1.f);
            if (received<=loudest) continue;
            loudest=received;
            apparent=path.apparent;
        }
        if (loudest<.242f) continue;
        if (cast && !scrape) {
            const bool tell=sound>=Sound::RushTell && sound<=Sound::BileTell;
            if (tell || bots[j].evadeUntil<=time)
                speakCue(j,tell ? dialogue::Cue(int(dialogue::Cue::Rasp)+int(hollow(a[id]))) : dialogue::Cue::Horror);
        } else if(!scrape && bots[j].evadeUntil<=time && speaker(j)==dialogue::Night)
            say(j,dialogue::Quiet);
        recoilFrom(j,id,apparent,scrape ? 118 : 195);
    }
}

bool Game::withdraw(int id) {
    auto &b=bots[id];
    auto &v=a[id];
    bool beast=v.faction==2;
    if (huntingRaiders(id) || b.clashUntil>time || b.release || b.rushing>time ||
        (b.fearing>=clients && clash(id,b.fearing))) {
        b.evadeUntil=0;
        return false;
    }
    if (beast && (time+id)%6==0) {
        for (int j=clients;j<firstScav;++j) {
            const auto &station=bots[j];
            if (a[j].hp>0 && a[j].faction==1 && station.post>=0 && dist(v.pos,station.station)<16 &&
                dist(a[j].pos,station.station)<18 && !clash(id,j))
                recoilFrom(id,j,station.station,140);
        }
    }
    if (!b.evadeUntil) return false;
    if (b.evadeUntil<=time) {
        b.evadeUntil=b.evadeAt=b.until=0;
        b.fearing=-1;
        b.alert=b.investigating=false;
        b.returning=true; b.dwell=0;
        b.goal=b.home;
        return false;
    }
    const float gap=dist(v.pos,b.danger);
    if (b.evadeAt<=time) {
        b.retreat=v.pos;
        b.evadeAt=time+28;
        bool exposed=clear(v.pos,b.danger,bits);
        const float safe=beast ? 19.f : 22.f;
        if ((exposed && gap<safe) || gap<(beast?16.f:15.f)) {
            float yaw=std::atan2(v.pos.x-b.danger.x,b.danger.z-v.pos.z);
            float best=.035f;
            // Search a few metres of walkable space. A corner that breaks
            // sight is worth a longer way round, but never run at the sound.
            for (int i=-5;i<=5;++i) {
                Vec direction=front(yaw+float(i)*pi/6);
                for (float length:{4.4f,2.2f,.86f}) {
                    Vec to=v.pos+direction*length;
                    const float improvement=dist(to,b.danger)-gap;
                    if (improvement<-.45f || !nav::walkable(v.pos,to,bits,.38f)) continue;
                    float score=improvement+(dist(v.pos,b.home)-dist(to,b.home))*.26f;
                    if (exposed && !clear(to,b.danger,bits)) score+=4.7f;
                    if (beast && guarded(to,15)) score-=.6f;
                    for (int j=clients;j<firstScav;j++)
                        if (j!=id && a[j].hp>0 && dist(to,a[j].pos)<1.3f) score-=2;
                    if (score>best) { best=score; b.retreat=to; }
                    break;
                }
            }
        }
    }
    Vec delta=b.retreat-v.pos;
    const float len=delta.len();
    v.speed=0;
    if (len>.12f) {
        Vec prior=v.pos;
        walkNpc(id,delta*(std::min(len,(beast?3.48f:3.04f)*tick)/len));
        v.speed=dist(prior,v.pos)/tick;
        if (!beast) b.walk+=v.speed*tick;
        if (!beast && b.walk>1.22f) {
            b.walk=0;
            emit(Sound::Step,id,v.pos,.92f,14);
        }
    } else delta=b.danger-v.pos;
    const float yaw=std::atan2(delta.x,-delta.z);
    v.yaw+=clamp(std::remainder(yaw-v.yaw,2*pi),-4.6f*tick,4.6f*tick);
    return true;
}
} // namespace dc
