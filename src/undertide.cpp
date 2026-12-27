#include "puddles.hpp"
#include "navigation.hpp"
#include "district-fog.hpp"

namespace dc {
namespace {
using H=Haunting;
Vec unit(Vec v) {return v.len()>1e-5f ? v*(1/v.len()) : Vec{};}
int16_t yaw(Vec d) {return int16_t(std::round(10000*std::atan2(d.x,d.z)));}

// The breach needs room for the diving shell. A bell can ring inside a
// small store. Prefer a nearby free patch on the same side of the wall.
bool roomForShell(Vec at,WorldState bits,Vec &out) {
    if(nav::fits(at,bits,nav::tideBody)){out=at;return true;}
    for(float r:{.61f,1.f,1.6f,2.2f,3.1f,4.2f,5.1f})for(int j=0;j<16;j++) {
        Vec test=at+front(j*(pi/8))*r;
        if(nav::fits(test,bits,nav::tideBody) && nav::walkable(at,test,bits)) {out=test;return true;}
    }
    // If a bell is found indoors, open the rift out in the street
    // near a real exit. Keep the curse viable without spawning the shell
    // through a roof. The bell carrier can still use the room as cover.
    for(float radius:{6.f,8.f,11.f,14.f,18.f,22.f})for(int i=0;i<24;i++) {
        const Vec test=at+front(i*pi/12)*radius;
        if(!nav::fits(test,bits,nav::tideBody))continue;
        vector<Vec> route;
        if(nav::walkable(at,test,bits) || nav::path(at,test,bits,route)){out=test;return true;}
    }
    return false;
}
bool canSee(const Game &g,Vec from,int id,float range) {
    if(id<0 || id>=actors || g.held(id))return false;
    const auto &v=g.a[id];
    if(v.hp<=0 || v.faction==2 || dist(v.pos,from)>range)return false;
    const float y=2.72f+elevation(from,g.bits),end=v.eye(g.bits);
    const Ray ray{from,v.view(),y,end};
    return fog::sight(g.bits,g.time,from,v.view(),y,end)>0 && !g.smoke(ray) && !ray.loss(g.bits);
}
void scan(Game &g,int age) {
    auto &t=g.tideHunt;
    auto &h=g.haunt;
    if (g.time<t.scanAt && age!=H::commit && g.time!=t.nextJump) return;
    const Vec from=h.shell(age);
    t.scanAt=g.time+4;
    if(t.quarry<0) {
        float best=32.f;
        for(int j=0;j<actors;j++)if(canSee(g,from,j,best)) {
            t.quarry=j;
            best=dist(g.a[j].pos,from);
        }
    }
    t.visible=canSee(g,from,t.quarry,48.f);
    if(t.visible) {
        t.last=g.a[t.quarry].pos;
        t.track.observe(g.time,t.quarry,t.last,7.f);
        t.seen=g.time;
    }
}
bool pounce(Game &g,int age) {
    auto &h=g.haunt;
    auto &t=g.tideHunt;
    // Test sight on the commit tick, never use a cached lock after a door
    // closes. After takeoff there is no steering or backup ranged attack.
    if (!t.visible || !canSee(g,h.breach,t.quarry,H::reach))return false;
    // Jump to where a walking target is headed, while it is still
    // visible. Wait for a legal landing rather than lengthening the bite.
    const auto &q=g.a[t.quarry];
    const Vec d=q.pos-h.breach+t.track.pace*(H::bite*tick);
    if (d.len()>H::reach) return false;
    h.aimX=int16_t(std::round(d.x*100));
    h.aimZ=int16_t(std::round(d.z*100));
    h.leapAt=uint16_t(age);
    const Vec dest=h.shell(age+H::touch);
    const float y=elevation(h.breach,g.bits);
    if (!nav::horrorWalk(h.breach,dest,g.bits,nav::tideBody.lifted(1.66f)) ||
        std::abs(elevation(dest,g.bits)-y)>1.2f || !clear(dest,h.jaws(),g.bits)) {
        h.resetLeap();
        t.nextJump=g.time+12;
        return false;
    }
    // The launch spends one attempt. Neither a catch nor a dodge
    // refunds it or cancels the remaining jumps in this hunt.
    --t.jumps;
    t.path.clear();
    t.pathAt=t.stranded=0;
    h.pace=0;
    g.emit(Sound::Undertide,-1,h.breach,1.12f);
    g.events.back().tone=2;
    g.events.back().take=uint8_t((g.raidSeed+age/8)%4);
    return true;
}
void advance(Game &g) {
    auto &h=g.haunt;
    auto &t=g.tideHunt;
    // The trail ends at the last visible position. Route only when needed.
    const Vec here=h.breach;
    if(nav::crossBarrier(g,tideSource))return;
    if (g.time>=t.pathAt) {
        t.pathAt=g.time+19;
        t.path.clear();
        if(!nav::horrorWalk(here,t.last,g.bits,nav::tideBody))
            nav::approach(here,t.last,g.bits,nav::tideBody,t.path);
    }
    const Vec next=nav::nextCorner(here,g.bits,nav::tideBody,t.path);
    Vec delta=(t.path.empty()?t.last:next)-here;
    float target=yaw(delta)*.0001f;
    if(!t.visible && delta.len()<.42f)target=h.diver.yaw()+.81f*std::sin((g.time-t.seen)*.041f);
    const float angle=h.stance*.0001f;
    const float turn=clamp(std::remainder(target-angle,2*pi),-.074f,.074f);
    h.stance=int16_t(std::round(10000*std::remainder(angle+turn,2*pi)));
    const float stop=t.path.empty()?(t.visible?2.6f:.12f):0.f;
    const float speed=t.visible?8.35f:4.68f;
    const Vec step=unit(delta)*clamp(delta.len()-stop,0.f,speed*tick);
    if (step.len()>.001f && nav::horrorWalk(here,here+step,g.bits,nav::tideBody)) {
        h.breach=here+step;
        t.bound.step(g.time,step.len());
        const auto prior=h.gait;
        h.gait=uint16_t(prior+int(18300*step.len()));
        h.pace=uint8_t(std::min(255,int(h.pace*.76f+step.len()*678)));
        if((prior^h.gait)&32768) {
            g.emit(Sound::Scrape,-1,here,.81f);
            g.events.back().tone=16;
            g.events.back().take=uint8_t((g.time/11)%4);
        }
        t.stranded=0;
    } else if (!t.stranded && g.time>=t.nextJump) t.stranded=g.time;
}
void leave(Game &g,int age) {
    auto &h=g.haunt;
    h.retreatAt=uint16_t(age);
    h.pace=0;
    g.emit(Sound::Undertide,-1,h.breach,.89f);
    g.events.back().take=uint8_t((g.time/19)%4);
}
} // namespace

bool Game::openBreach(int id,bool cursed) {
    if(id<0 || id>=actors || a[id].hp<=0 || held(id) ||
       haunt.present(time-haunt.breachAt) || (!cursed && !haunt.available(time)))return false;
    Vec at;
    if(!roomForShell(a[id].pos,bits,at)) return false;
    tideHunt={};
    tideHunt.quarry=id;
    haunt.breachAt=time;
    haunt.retreatAt=haunt.gait=haunt.pace=0;
    haunt.crossing={};
    haunt.breach=at;
    haunt.diver={};
    haunt.stance=0;
    haunt.resetLeap();
    emit(Sound::Undertide,-1,at,1.18f);
    events.back().take=uint8_t((time/31+raidSeed)%4);
    return true;
}
bool Game::devour(int id) {
    auto &h=haunt;
    if(a[id].hp>0 || !h.inMouth(id,time))return false;
    h.swallowAt=uint8_t(h.phase(time-h.breachAt));
    h.mealLook=a[id].look;
    h.mealFaction=a[id].faction;
    h.mealFit=a[id].fit;
    h.mealOutfit=a[id].outfit;
    scream(id,true,true);
    h.captive=-1;
    if(tideHunt.quarry==id)tideHunt.quarry=-1;
    return true;
}
void Game::undertide(int elapsed) {
    advanceThrow(false);
    auto &h=haunt;
    const Vec at=h.breach;
    const float eye=elevation(at,bits)+2.72f;
    auto exposed=[&](Vec point) {
        return Ray{at,point,eye,elevation(point,bits)+.36f}.loss(bits)==0;
    };
    // The initial shock travels through the flooded floor. Reaching the
    // bank before the last ring closes still avoids this hit completely.
    if (elapsed==180) {
        emit(Sound::Undertide,-1,at,1.35f);
        events.back().tone=1;
        events.back().take=uint8_t((time/23+raidSeed)%4);
        for (int j=0;j<actors;++j) {
            if (a[j].hp<=0 || dist(a[j].pos,at)>=4.8f || rainfall::surface(a[j].pos,bits,time)!=Waterway ||
                !exposed(a[j].pos)) continue;
            if (j<clients) {p[j].stam=0; p[j].tired=1;}
            damage(j,24,tideSource,j%2 ? Zone::LeftLeg : Zone::RightLeg,Impact::Standard,Harm::Lash);
        }
    }
    auto &t=tideHunt;
    if(h.retreatAt) {
        const int returning=elapsed-h.retreatAt;
        if(returning==39 || returning==56 || returning==104 || returning==125) {
            emit(Sound::Scrape,-1,at,returning<70?.82f:.51f);
            events.back().tone=16;
            events.back().take=uint8_t((returning>>2)%4);
        }
        return;
    }
    if(elapsed<180)return;
    if(elapsed==180) {
        t.seen=time;
        t.last=at;
        t.jumps=2+(((raidSeed^unsigned(h.breachAt))*2654435761u)>>31);
        t.nextJump=h.breachAt+H::commit;
    }
    h.pace=uint8_t(h.pace*.91f);
    // This is locomotion only. Do not spend a bite attempt, steer
    // towards new evidence or let the jaws catch during a crossing.
    if(h.crossing.phase) {nav::crossBarrier(*this,tideSource);return;}
    if(h.swallowAt) {
        const int hunger=h.swallowing(time);
        if(hunger==41 || hunger==73) {
            emit(Sound::Undertide,-1,h.jaws(),hunger==41?1.12f:.83f);
            events.back().tone=3;
            events.back().take=uint8_t((raidSeed+time/3)%4);
        }
        if(hunger<H::swallow)return;
        h.breach=h.shell(elapsed);
        h.stance=yaw(h.direction());
        h.resetLeap();
        t.last=h.breach;
        t.visible=false;
        t.seen=time;
        t.nextJump=time+H::rearm;
        t.pathAt=t.scanAt=0;
    }
    if(h.captive<0)scan(*this,elapsed);
    if(elapsed<H::commit)return;
    int phase=h.phase(elapsed);
    if(h.leapAt && h.captive<0 && phase>=H::bite+H::recover) {
        // Keep the landing, not the original portal, as the next base.
        h.breach=h.shell(elapsed);
        h.stance=yaw(h.direction());
        h.resetLeap();
        t.nextJump=time+H::rearm;
        t.pathAt=t.scanAt=0;
    }
    if(!h.leapAt) {
        if(!t.jumps || time-t.seen>=H::memory || (t.stranded && time-t.stranded>=H::memory)) {
            leave(*this,elapsed);
            return;
        }
        if(time<t.nextJump || !pounce(*this,elapsed)) {
            if(time>=t.nextJump-H::rearm)advance(*this);
            return;
        }
        phase=0;
    }
    if (phase>H::takeoff && phase<=H::touch && !h.stopped &&
        !nav::horrorWalk(h.shell(elapsed-1),h.shell(elapsed),bits,nav::tideBody.lifted(1.66f)))
        h.stopped=uint8_t(phase-H::takeoff);
    if (phase==H::touch) {
        const Vec here=h.shell(elapsed);
        emit(Sound::Scrape,-1,here,1.36f);
        events.back().tone=16;
        events.back().take=uint8_t((raidSeed+time/9)%4);
        if (rainfall::surface(here,bits,time)==Waterway) {
            emit(Sound::Step,-1,here,1.38f,32,false,true);
            events.back().tone=4;
        }
        hear(here,15.f,-1,false,Noise::Step);
    }
    if (h.captive>=0) {
        const int j=h.captive, age=phase-H::bite;
        auto &v=a[j];
        if (v.hp<=0 || age<0) { h.captive=-1; return; }
        if(age<=H::spit)v.yaw=std::atan2(-h.direction().x,h.direction().z);
        v.pose=0;v.lean=v.speed=0;
        v.bearing=v.ascent=0;
        if (age<H::spit) {
            const Vec delta=h.jaws()-v.pos;
            const float n=delta.len();
            if (n>.001f && age<=H::draw) {
                Vec next=v.pos+delta*(std::min(.11f,n/std::max(1,H::draw-age))/n);
                if (!blocked(next,bits)) v.pos=next;
            }
            v.jump=H::curve(float(age)/H::draw)*(.77f+.074f*std::sin(age*.201f));
            if (age==H::draw || age==H::draw+41) {
                emit(Sound::Undertide,-1,v.pos,.93f);
                events.back().tone=3;
                events.back().take=uint8_t((age+j+raidSeed)%4);
            }
        } else {
            if (age==H::spit) {
                launch(j,h.direction(),false);
                emit(Sound::Undertide,-1,v.pos,1.2f);
                events.back().tone=4;
                events.back().take=uint8_t((raidSeed+j)%4);
            }
            if (age>=H::spit+H::flight) {
                h.captive=-1;
                h.breach=h.shell(elapsed);
                h.stance=yaw(h.direction());
                h.resetLeap();
                tideHunt.nextJump=time+H::reprieve;
                tideHunt.seen=time;
                tideHunt.scanAt=0;
                v.jump=0;
                if (j<clients) {
                    auto &runner=p[j];
                    runner.stam=std::max(runner.stam,36.f);
                    runner.tired=runner.vy=runner.walk=0;
                } else {
                    bots[j].dazed=time+36;
                    bots[j].cd=std::max(bots[j].cd,.75f);
                }
            }
        }
        return;
    }
}
void Game::undertideBite() {
    auto &h=haunt;
    if (h.heldTicks(time)!=0 || h.stopped || !h.leapAt || h.captive>=0) return;
    const Vec mouth=h.jaws(), body=h.shell(h.leapAt+H::touch);
    const float height=elevation(body,bits)+H::jawY;
    emit(Sound::Undertide,-1,mouth,.91f);
    events.back().tone=3;
    events.back().take=uint8_t((raidSeed+time/3)%4);
    if (Ray{body,mouth,height,height}.loss(bits)>0) return;
    float best=1;
    int grabbed=-1;
    for (int j=0;j<actors;++j) {
        const auto &v=a[j];
        if (v.hp<=0 || v.faction==2 || held(j)) continue;
        const float score=h.contactScore(v.pos);
        if (score>best || v.floor(bits)+v.jump>height+.48f || v.eye(bits)+.68f<height ||
            Ray{mouth,v.pos,height,std::min(height,v.eye(bits))}.loss(bits)>0 ||
            !clear(mouth,v.pos,bits)) continue;
        grabbed=j;
        best=score;
    }
    if (grabbed<0) return;
    emit(Sound::HollowHit,-1,mouth,1.04f);
    auto &v=a[grabbed];
    v.vault={};v.onCover=false;
    bots[grabbed].crossing={};
    if (grabbed<clients) {
        auto &runner=p[grabbed];
        runner.reload=runner.vy=runner.walk=0;
        runner.portal.cancel();
        v.swing={runner.grip()};
        runner.reloadSpan=0;
        runner.reloadCount=runner.changeLoad=0;
        closeSearch(grabbed);
        input[grabbed]={};
    }
    v.speed=v.jump=v.lean=0;
    v.pose=v.stride=0;
    h.captive=int8_t(grabbed);
    damage(grabbed,H::biteDamage,tideSource,Zone::RightArm,Impact::Standard,Harm::Bite);
    if (v.hp>0) scream(grabbed);
}
} // namespace dc
