#include "game.hpp"
#include "dialogue.hpp"

#include "orders.hpp"
#include "navigation.hpp"

namespace dc {
using namespace orders;

// These are known nest sites. A patrol never samples live Horror positions
// to guess whether a particular way through the mist is currently safe.
float Game::nestDistance(Vec at) const {
    float nearest=1e6f;
    for (int i=clients;i<particleSlot;++i) if (a[i].faction==2) {
        const Vec delta=bots[i].home-at;
        nearest=std::min(nearest,delta.x*delta.x+delta.z*delta.z);
    }
    return std::sqrt(nearest);
}

void Game::callWatch(int id,Vec point) {
    auto &b=bots[id];
    bool radio=b.relayAt && time>=b.relayAt;
    b.relayAt=0;
    if (b.post<0 || b.responding(time) || a[id].faction!=1) return;
    if (!radio) {
        // One caller for this sighting. A second member looking at the same
        // crossing doesn't summon another watch, even across a post boundary.
        b.assistAt=time+14*60;
        for (int j=clients;j<firstScav;++j) {
            if (j!=id && a[j].faction==1 && time-bots[j].lastReport<8*60 &&
                dist(point,bots[j].report)<17) return;
        }
        b.lastReport=time;
        b.report=point;
    }
    int helping=0;
    for (int j=clients;j<firstScav;++j) {
        if (a[j].hp>0 && bots[j].responding(time) && dist(bots[j].report,point)<18) ++helping;
    }
    const unsigned pick=decision(raidSeed,id,b.lastReport);
    const int budget=radio ? 2 : 1+int(pick&1);
    bool spoke=false;
    while (helping<budget) {
        int choice=-1;
        float best=1e6f;
        for (int j=clients;j<firstScav;++j) {
            auto &m=bots[j];
            if (j==id || a[j].hp<=0 || a[j].faction!=1 || m.post<0 || m.target>=0 ||
                m.joining || m.fleeing() || m.responding(time) || m.usingCover() || time<m.underFire || time<m.dazed || time<m.trapped || time<m.distracted ||
                time<m.evadeUntil || time-m.seen<50 || time-m.lastReport<300 || held(j)) continue;
            const float away=dist(a[id].pos,a[j].pos);
            if (!radio) {
                if (m.post!=b.post || away>(clear(a[j].pos,a[id].pos,bits)?19.f:8.f)) continue;
            } else {
                // Never empty a neighbouring post. The remote responder must
                // be a free patrol, close enough to reach the reported area.
                if (m.sentry || m.post==b.post || away>61 || dist(a[j].pos,point)>48) continue;
                bool covered=false;
                for (int k=clients;k<firstScav;++k) {
                    const auto &other=bots[k];
                    if (k!=j && a[k].hp>0 && a[k].faction==1 && other.post==m.post &&
                        !other.responding(time) && dist(a[k].pos,m.station)<18) covered=true;
                }
                if (!covered) continue;
            }
            float cost=dist(a[j].pos,point)+.28f*away+(m.sentry ? 6.f:0.f)+
                       float(decision(pick,j,1)%530)*.01f;
            if (cost<best) {best=cost;choice=j;}
        }
        if (choice<0) break;
        auto &m=bots[choice];
        if (!radio && !spoke && time>=b.nextOrder &&
            assignSupport(id,choice,point,true)) {
            ++helping;
            spoke=true;
            continue;
        }
        const int duration=clamp(265+int(dist(a[choice].pos,point)*24),480,22*60);
        respond(choice,point,duration);
        m.reportUntil=m.searchUntil;
        m.leader=id;
        m.report=point;
        m.planAt=m.until=m.relayAt=0;
        m.approach.clear();
        m.assistAt=time+duration+240;
        m.order=Duty::None;
        m.assignment=Directive::None;
        ++helping;
        if (!radio && !spoke) {helpCall(id);spoke=true;}
        if (radio) break;
    }
    if (!radio) {
        if (!spoke && b.suspect>=clients && a[b.suspect].faction==2) commandVoice(id,Directive::Hollow);
        else if (!spoke) helpCall(id);
        if (helping<2) b.relayAt=time+64+int(pick%63);
    }
}

bool Game::watchDuty(int id) {
    auto &v=a[id];
    auto &b=bots[id];
    if (b.responding(time) && (b.assignment==Directive::Rear || b.assignment==Directive::Flank) &&
        time>=b.underFire && !b.usingCover()) {
        v.speed=0;
        if (nav::interrupted(v.pos,b.approach,bits,b.approachDoors)) {
            bark(id,dialogue::Bark::Blocked);
            b.standDown();
            b.assignment=Directive::None;
        } else {
            const bool enRoute=!b.approach.empty();
            followPost(id,b.postMove);
            if (enRoute && b.approach.empty() && b.target<0)
                bark(id,b.order==Duty::Hold ? dialogue::Bark::Blocked : dialogue::Bark::Set);
            if (b.target>=0) fireGuard(id,b.target,14);
            return true;
        }
    }
    if (b.target>=0 || b.usingCover() || time<b.underFire) return fight(id);
    if (!b.responding(time)) {
        if (b.leader>=0 || b.order!=Duty::None) {b.standDown();b.leader=-1;b.assignment=Directive::None;}
        return b.joining && !b.alert && joinPost(id);
    }
    const Vec point=b.report;
    const Vec delta=point-v.pos;
    const float d=delta.len();
    const Vec ahead=delta*(1.f/std::max(d,.01f));
    v.speed=0;
    if (time>=b.planAt || b.order==Duty::None) {
        const unsigned roll=decision(raidSeed,id,++b.choices);
        const float sign=(roll&1) ? -1.f:1.f;
        const Vec side=Vec{-ahead.z,ahead.x}*sign;
        b.approach.clear();
        b.planAt=time+85+int(roll%94);
        b.order=Duty::Hold;
        if (!b.sentry && d>3) {
            // Stop short of the sighting, entering from either side. A few
            // responders will brave a nest at a creep. The rest seek a way
            // round it or wait at the edge when the whole area is infested.
            const bool brave=(roll>>4)%5==0;
            const Vec aim=point-ahead*std::min(3.1f,d*.32f)+side*std::min(3.f,d*.34f);
            Vec dest=blocked(aim,bits) ? point : aim;
            bool risky=false;
            for (float step=1;step<d;step+=1)
                if (nestDistance(v.pos+ahead*step)<11) {risky=true;break;}
            if (!brave && nestDistance(dest)<11) {
                for (float step=1;step<d;step+=1) {
                    const Vec edge=dest-ahead*step+side*.71f;
                    if (!blocked(edge,bits) && nestDistance(edge)>11.5f) {dest=edge;break;}
                }
            }
            if (postRoute(id,dest,!brave)) {
                b.order=brave && risky ? Duty::Creep : risky ? Duty::Skirt : Duty::Close;
                b.planAt=b.reportUntil;
            }
        }
    }
    return followPost(id,point);
}

bool Game::followPost(int id,Vec point) {
    auto &v=a[id];
    auto &b=bots[id];
    const float d=dist(point,v.pos);
    if (nav::interrupted(v.pos,b.approach,bits,b.approachDoors)) {
        b.approach.clear();
        b.planAt=time+1;
    }
    while (!b.approach.empty() && dist(v.pos,b.approach.back())<.026f) b.approach.pop_back();
    if (b.approach.empty()) {
        face(v,point,4.6f);
        return true;
    }
    bool creep=nestDistance(v.pos)<12.25f || d<approachRadius;
    const float pace=creep ? quietPace : postPace;
    if(nav::shortcut(*this,id,b.approach,b.approach.front(),pace,
                     creep?nav::Intent::Quiet:nav::Intent::Travel))return true;
    Vec to=b.approach.back();
    face(v,creep && d<approachRadius ? point : to,creep?2.8f:5.3f);
    Vec old=v.pos;
    Vec step=to-old;
    walkNpc(id,step*(std::min(1.f,pace*tick/step.len())));
    float travel=dist(old,v.pos);
    v.speed=travel/tick;
    if (travel<.0001f) {
        if (b.route.yielded==time) return true;
        b.approach.clear();
        if (b.joining) b.retryPath=time+36;
        else {b.planAt=time+32; b.order=Duty::Hold;}
        return true;
    }
    b.walk+=travel;
    if (creep) {
        v.look|=listeningWalk;
        b.stepDistance+=travel;
        v.stride=uint8_t(int(64*b.stepDistance/v.strideLength())&63);
    }
    if (b.walk>(creep?.85f:1.22f)) {
        b.walk=0;
        emit(Sound::Step,id,v.pos,creep?.38f:.93f,14);
    }
    return true;
}
} // namespace dc
