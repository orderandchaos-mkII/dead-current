#include "game.hpp"
#include "storm.hpp"
#include "dialogue.hpp"
#include "retch.hpp"
#include "spill.hpp"

namespace dc {
namespace {
void retchCue(Game &g,int id,retch::Phase phase) {
    const auto &a=g.a[id];
    const auto &state=g.retches[id];
    const bool hit=retch::wet(phase);
    g.emit(Sound::Retch,id,hit?state.point:a.pos);
    auto &e=g.events.back();
    e.tone=phase;
    e.take=uint8_t(a.raider()*2+state.alternate);
    if(!hit) {
        const Item helmet=g.p[id].gear.wear(Head);
        // The mixer blends the two breaths across the moving seal. The
        // heaves themselves start and end with the mouth clear.
        e.mass=uint8_t(retch::breathStart(phase)?dialogue::wearing(a.outfit,helmet):
                       dialogue::voiceCover(a,helmet));
    }
    const float deck=hit?state.deck:a.deck;
    e.bearing=uint8_t(std::lround(clamp(deck*4.f,0.f,255.f)));
    // Only the two expulsions give the raider away to AI.
    if(phase==retch::First || phase==retch::Second)g.hear(e.pos,retch::reach(phase),id);
}
} // namespace

void ScentTrail::queue(int now) {
    // At most eight simultaneous pending doses at one every 2.8 seconds.
    for(auto &when:delayed)if(!when) {
        when=now+scentDelaySeconds*60;
        ++doseCount;
        return;
    }
}
void Game::beginDiet(int id) {
    auto &trail=trails[id];
    trail={};
    a[id].heave=0;
    retches[id]={};
    retches[id].alternate=(raidSeed+id)&1;
    auto &diet=p[id].diet;
    diet={};
    if(user[id].tolerance.trace) {
        trail.inherited=user[id].tolerance.trace;
        diet.odour=101;
    }
}
bool Game::consumePart(int id,Item k) {
    auto &v=a[id];
    auto &b=p[id];
    const Dose dose=doseFor(k);
    if(!b.diet.accepts(dose.benefit))return fail(Problem::ActiveDose);
    if(b.diet.pause || v.heave || v.jump || v.vault.active() || v.swing.frame ||
       b.reload || b.searching() || b.portal.station>=0 || held(id))return fail(Problem::Busy);
    const int roll=std::uniform_int_distribution<int>(0,99)(rng);
    b.diet.pause=heaveFrames;
    // A failed dose is fully consumed, but never starts a buff, heals,
    // clears poison, advances an existing timer or feeds the scent trail.
    if(!user[id].tolerance.swallow(roll)) {
        v.heave=1;
        v.weapon.raised=false;
        b.shoulder=0;
        auto &state=retches[id];
        state.impact=0;
        state.alternate=!state.alternate;
        retchCue(*this,id,retch::Inhale);
        return true;
    }
    auto &trail=trails[id];
    trail.queue(time);
    if(!b.diet.odour)b.diet.odour=101;
    b.diet.start(dose);
    if(dose.benefit==Benefit::Purge)b.venom=b.poisonLoss=0;
    if(dose.benefit==Benefit::Clot) {
        seepUntil[id]=0;
        v.wound=Bleed::None;
    }
    return true;
}

void Game::shedScent(int id) {
    auto &trail=trails[id];
    auto &odour=p[id].diet.odour;
    auto &v=a[id];
    // Update one player at most once per second, on the correct raid clock.
    if(!odour || (time-reports[id].started)%60)return;
    if(trail.inherited && time-reports[id].started>=scentDelaySeconds*60) {
        trail.reservoir+=8.f*trail.inherited;
        trail.inherited=0;
    }
    bool pending=trail.inherited>0;
    for(auto &when:trail.delayed)if(when) {
        if(time<when){pending=true;continue;}
        trail.reservoir=std::min(144.f,trail.reservoir+40.f);
        when=0;
    }
    if(trail.reservoir>0 || trail.power>0) {
        const auto weather=storm::sample(bits,time,v.pos);
        const bool covered=sheltered(v.pos,bits);
        float release=std::min(trail.reservoir,1.37f+.32f*std::min(7.f,v.speed));
        trail.reservoir-=release;
        trail.power=clamp(trail.power+release-.24f-(covered?0.f:weather.rain*.71f),0.f,100.f);
        if(trail.power>=1 && time-trail.last>=120 && !v.jump && !v.vault.active()) {
            trail.last=time;
            auto &m=trail.marks[trail.nextMark++%int(trail.marks.size())];
            m={v.pos,v.floor(bits),trail.power,time};
        }
    }
    odour=trail.power>0 ? uint8_t(std::ceil(trail.power)) : pending ? 101 : 0;
}
void Game::followScent(int id) {
    const auto &v=a[id];
    auto &b=bots[id];
    if(v.faction!=2 || v.hp<=0 || b.target>=0 || b.suspect>=0 || b.release ||
       v.leap || b.rushing>time || b.distracted>time || b.searchUntil>time ||
       time-b.heard<240 || time-b.seen<240)return;
    if(v.named()) {
        if(id<firstVisitor || id>=firstScav)return;
        const auto &e=encounter[id-firstVisitor];
        if(e.attention>time || e.baskUntil>time || e.alarm>time)return;
    }
    // A downwind creature can pick up a stronger trail. A wall shortens
    // reach substantially. A different storey is never a destination.
    float best=0;
    Vec goal{};
    for(const auto &trail:trails) {
        if(!trail.last || time-trail.last>20*60)continue;
        for(const auto &m:trail.marks) {
            const int age=time-m.at;
            if(!m.at || age<120 || age>=20*60 || std::abs(m.height-v.floor(bits))>2.5f)continue;
            const Vec delta=v.pos-m.pos;
            float d=delta.len();
            const float range=(6.f+.48f*m.power)*(1.f-age/(20.f*60.f));
            if(d<1.3f || d>range*1.35f)continue;
            float reach=range;
            if(!sheltered(m.pos,bits)) {
                const auto w=storm::sample(bits,time,m.pos);
                reach*=1+.35f*w.gust*(delta.x*w.wind.x+delta.z*w.wind.z)/d;
            }
            if(Ray{v.pos,m.pos,v.floor(bits)+.65f,m.height+.48f}.loss(bits,true)>0)reach*=.32f;
            float score=reach-d;
            if(score>best) {best=score;goal=m.pos;}
        }
    }
    if(best<=0)return;
    b.goal=goal;
    b.searchUntil=time+168;
    if(!v.named())b.alert=true;
}

void Game::digest(int id) {
    auto &v=a[id];
    auto &b=p[id];
    auto &diet=b.diet;
    // Two points each second, never re-enable a destroyed limb, repair a
    // fracture or delete a bleed. Let normal treatment select the priority.
    if(diet.has(Benefit::Mend) && diet.left(Benefit::Mend)%30==1 && b.health.vitality()) {
        const Zone z=b.health.choose(Patch);
        if(z!=Zone::Auto) {
            ++b.health.hp[zoneIndex(z)];
            v.hp=float(b.health.vitality());
            v.limp=b.health.gait();
        }
    }
    if(v.heave) {
        auto &state=retches[id];
        const int f=v.heave+1;
        if(f==firstHeave-5 || f==secondHeave-5)
            retchCue(*this,id,f<firstHeave?retch::First:retch::Second);
        if(f==firstHeave || f==secondHeave) {
            const auto hit=spill::cast(v,bits,f==secondHeave);
            state.point=hit.point;
            state.deck=hit.y-elevation(hit.point,bits);
            state.impact=f+hit.flight;
        }
        if(f==state.impact)retchCue(*this,id,f<secondHeave?retch::Hit:retch::Scatter);
        if(f==retch::recoverFrame)retchCue(*this,id,retch::Recover);
        v.heave=f>heaveFrames?0:uint8_t(f);
    }
    shedScent(id);
    diet.tick();
}
} // namespace dc
