#include "dialogue.hpp"
#include "navigation.hpp"

namespace dc {
namespace {
// Separate stream: taking a hit must not reroll the rest of a raid.
float breakRoll(unsigned seed,int time,int id,Zone zone) {
    unsigned n=(seed*0x9e3779b9u)^(unsigned(time)*0x87001345u)^
               (unsigned(id)*0xa511e9b3u)^unsigned(zone);
    n=(n^(n>>16))*0x7feb352du;
    n=(n^(n>>15))*0x846ca68bu;
    return ((n^(n>>16))&0xffffu)/65536.f;
}
}
void Game::walkNpc(int id,Vec delta) {
    auto &actor=a[id];
    const Vec before=actor.pos;
    const auto &h=bots[id].injury;
    if (actor.faction!=2) delta=delta*h.pace();
    delta=delta*brushPace(actor,bits,delta.len()>4*tick);
    if (!actor.braced && id<firstScav) delta=nav::pass(*this,id,delta);
    if(actor.faction==2)nav::moveHorror(actor,delta,bits);
    else move(actor.pos,delta,bits);
    gaitPhase(actor,dist(before,actor.pos));
}

void Game::injure(int id,Zone zone,float amount,Harm cause,bool panic) {
    auto &actor=a[id];
    const bool player=id<clients;
    auto &h=player ? p[id].health : bots[id].injury;
    const bool wound=cause!=Harm::Fall && cause!=Harm::Strain && cause!=Harm::Song && cause!=Harm::Portal &&
                     cause!=Harm::Fist && cause!=Harm::Grip && cause!=Harm::Stock && cause!=Harm::Venom;
    const int loss=h.injure(zone,amount,wound && !(player && p[id].diet.has(Benefit::Clot)));
    if (player) {
        actor.hp=float(h.vitality());
        auto &report=reports[id];
        report.add(zone,cause,float(loss));
        if (cause==Harm::Venom) report.venom=zone;
        if (amount>=3 || time+1-p[id].hitTick>22) {
            p[id].hitTick=time+1;
            p[id].impact=uint8_t(clamp(std::round(amount),1.f,48.f));
            p[id].lastZone=zone;
        }
    } else {
        // Guards and scavengers keep their existing endurance and 45 HP head.
        actor.hp-=amount;
        if (h.critical() || h.hp[0]<=zoneMax[0]-45) actor.hp=0;
    }
    bool broken=zone>=Zone::LeftArm && !h.fractured(zone) &&
                breakRoll(raidSeed,time,id,zone)<fractureChance(cause,amount);
    if (broken) h.fracture(zone);
    actor.limp=h.gait();
    if (actor.hp>0 && amount>=5 && !panic && !held(id))
        impactVoice(id,zone,amount,broken);
}

// Landings are evaluated from vertical speed just before contact, including
// the change in terrain height during a leap. Ordinary level jumps are safe.
void Game::landing(int id,float speed) {
    if (speed<=6.25f || !std::isfinite(speed)) return;
    auto &v=a[id];
    auto &runner=p[id];
    const float vulnerability=1+runner.health.legLoad();
    float loss=std::min(2.f*maxHealth,(speed-6.25f)*(9.5f+speed*.79f)*vulnerability);
    if (loss<1) return;
    runner.stam=std::max(0.f,runner.stam-std::min(loss+5,60.f));
    const bool left=(id+time+raidSeed)&1;
    const Zone first=left?Zone::LeftLeg:Zone::RightLeg;
    const Zone second=left?Zone::RightLeg:Zone::LeftLeg;
    damage(id,loss*.64f,id,first,Impact::Standard,Harm::Fall);
    if (v.hp>0) damage(id,loss*.36f,id,second,Impact::Standard,Harm::Fall);
}

void Game::advanceWounds(int id) {
    auto &v=a[id];
    auto &b=p[id];
    auto &log=reports[id];
    auto &health=b.health;
    uint8_t due=0;
    // Bandaging is still possible while a wound clock is paused.
    if(!b.diet.has(Benefit::Clot)) {
        health.tick(&due);
        if(b.diet.rebound) {
            uint8_t again=0;
            health.tick(&again);
            due|=again;
        }
    }
    for (int i=0;i<zoneCount;++i) if (due&(1<<i))
        log.add(zoneAt(i),health.bleed[i]==Bleed::Heavy ? Harm::Heavy : Harm::Light,1);
    // Keep sub-point exposure separate from wound clocks. Whole HP are
    // debited only when earned, independently of the rendering frame rate.
    auto exposure=[&](uint16_t &fraction,int rate,Zone zone,Harm kind) {
        fraction+=rate;
        if (fraction>=600) {
            fraction-=600;
            log.add(zone,kind,float(health.drain(1)));
        }
    };
    if (b.venom) exposure(b.poisonLoss,16,log.venom,Harm::Venom);
    if (!b.food || !b.water) exposure(b.depletionLoss,14,Zone::Auto,Harm::Exhaustion);
    if (due || b.venom || !b.food || !b.water) {
        v.hp=float(health.vitality());
        v.limp=health.gait();
    }
}

void Game::impactVoice(int id,Zone zone,float amount,bool broke) {
    auto &s=chatter[id];
    if (time<s.gruntAt || s.until>time) return;
    s.gruntAt=time+94;
    const int role=speaker(id);
    if (role<0) return;
    const unsigned variation=raidSeed+id*7u+s.reactions++;
    // A short, wordless intake on ordinary hits. Reserve intelligible
    // reactions for real injuries and leave the manual wheel available.
    const auto cue=dialogue::Cue::Hurt;
    if (cast && id<clients && time>=s.after[int(cue)] && time>=s.next &&
        (broke || amount>=24 || (variation%4==0 && amount>=12))) {
        const auto &list=cast->byCue[role][int(cue)];
        for (size_t i=0;i<list.size();i++) {
            const auto &line=cast->entries[list[(variation+i)%list.size()]];
            // Beat zero is neutral. Body-specific takes require a match.
            if (line.beat && line.beat!=(zone>=Zone::LeftLeg?3:zone>=Zone::LeftArm?2:1)) continue;
            if (!deliver(id,line.tone,&line)) break;
            s.after[int(cue)]=time+16*60;
            return;
        }
    }
    if (id>=clients && cast && amount>=20 && speakCue(id,cue)) return;
    emit(Sound::Hurt,id,a[id].pos,broke?.96f:.71f);
    auto &e=events.back();
    e.tone=uint8_t(broke);
    e.take=uint8_t(variation%4);
    if (id<clients) hear(a[id].pos,broke?10.f:6.f,id,false,Noise::Speech);
}
} // namespace dc
