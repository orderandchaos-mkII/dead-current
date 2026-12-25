#include "orders.hpp"
#include "navigation.hpp"
#include "audio.hpp"

namespace dc {
using Response=Bot::Response;
void Game::respond(int id, Vec where, int duration) {
    auto &b=bots[id];
    b.alert=true;
    b.response=Response::None;
    if (dist(where,b.goal)>2) b.until=0;
    b.goal=where;
    b.heard=time;
    b.searchUntil=time+duration;
}
// Every weapon uses the same limits regardless of who pulled the trigger.
// Distant outdoor carry belongs to the mix, not the much shorter search radius.
void Game::reportShot(int id,const Kit &kit) {
    bots[id].firedAt=time;
    hear(a[id].pos,(isShotgun(kit.frame)?44.f:30.f)*kit.reportGain(),id,false,Noise::Gunshot);
}

void Game::hearShot(int id,Vec apparent,float distance,float strength) {
    auto &v=a[id];
    auto &b=bots[id];
    const bool beast=v.faction==2, rival=v.faction==scavFaction;
    const bool leaving=rival && scavs[id-firstScav].exit>=0;
    // Only audible paths arrive here. A loud crack on the other side of a
    // thin wall is still alarming even when the audible opening is far away.
    const float close=clamp((10.f-distance)/8.f,0.f,1.f);
    const float urgency=clamp((.22f+.67f*strength)*(1+1.16f*close),0.f,1.f);
    const int age=time-b.shotHeard;
    const bool nearby=dist(apparent,b.shotMark)<6.f;
    if (age<66 && urgency<b.urgency+.22f) return;
    if (b.investigating() && age<145 && !nearby && urgency<b.urgency*.78f) return;
    // Keep a decision stable across an automatic burst, even a decision to
    // ignore it. A second burst can wake a lookout or change the approach.
    b.shotHeard=time;
    b.shotMark=apparent;
    b.urgency=urgency;
    const unsigned pick=orders::decision(raidSeed^0xa40c157u,id,time);
    const float weight=urgency+(nearby && age<175?.19f:0.f);
    if (float(pick&1023)/1024.f>=std::min(.985f,weight)) return;

    const bool fresh=!b.investigating() || time>=b.searchUntil;
    const float push=float((pick>>10)&1023)/1024.f;
    const float drive=beast ? .33f+.66f*weight : leaving ? 0.f :
                      (.17f+.57f*weight)*(b.sentry?.63f:rival?.84f:1.f);
    Response action=push<drive ? (push<drive*(beast?.61f:.39f)*weight ? Response::Rush : Response::Check) :
                    !beast && ((pick>>20)&3)!=0 ? Response::Cover : Response::Watch;
    if (!fresh && nearby && (b.response==Response::Rush || b.response==Response::Check))
        action=b.response;
    const bool holding=action==Response::Cover || action==Response::Watch;
    const int duration=holding ? 121+int(pick%119) :
        clamp(142+int(dist(v.pos,apparent)*(action==Response::Rush?23.f:62.f)),204,beast?437:517);
    b.evadeUntil=b.dwell=b.until=b.pauseUntil=0;
    b.door=-1;
    b.standDown();
    respond(id,apparent,duration);
    b.response=action;
    if (fresh) {
        b.stepDistance=0;
        if (beast) {
            b.noticed=time;
            creatureCue(id,8,.68f);
        } else {
            v.stride=0;
            heardBy(id,-1,Noise::Gunshot,true);
        }
    }
    if (rival && b.response==Response::Cover) watchFromCover(id);
}

void Game::hear(Vec pos,float range,int who,bool lure,Noise type) {
    if (who>=actors || range<=0) return;
    const bool shot=type==Noise::Gunshot && !lure;
    for (int id=clients; id<actors; ++id) {
        auto &v=a[id];
        auto &b=bots[id];
        if (v.hp<=0 || who==id || time<b.dazed || time<b.trapped || held(id) || b.fleeing() ||
            (!lure && who>=clients && a[who].allied(v))) continue;
        bool beast=v.faction==2;
        if (!v.named() && !lure && (b.target>=0 || time<b.distracted || b.responding(time) ||
            time<b.underFire || b.usingCover() || b.release || time<b.rushing ||
            (!shot && (time<b.evadeUntil || (b.investigating() && time-b.shotHeard<96))))) continue;
        float d=dist(pos,v.pos), r=range*(beast ? 1.13f : 1.f);
        if (d>r) continue;
        // Listen along the same direct and open-door paths as the player.
        // Compare the obstruction loss and actual path length to the cue's
        // range, without applying the mixer's distance rolloff twice.
        const auto paths=acoustics(v.pos,v.yaw,pos,bits,v.deck,who>=0?a[who].deck:0.f);
        int path=-1;
        float best=-1;
        for (int i=0;i<paths.count;i++) {
            const auto &p=paths.route[i];
            const float length=p.delay*343.f;
            if (length>r*p.gain*(1+.13f*length)+.001f || p.gain<=best) continue;
            best=p.gain;
            path=i;
        }
        if (path<0) continue;
        const auto &route=paths.route[path];
        if(v.named()) {
            disturb(id,who,route.apparent,range,lure,type);
            continue;
        }
        const bool direct=route.gain*(1+.13f*route.delay*343)>.99f;
        // A decoy steals attention while searching. An obviously visible
        // target at touching distance remains a more credible stimulus.
        if (lure) {
            if (b.target>=0 && dist(v.pos,a[b.target].pos)<3.5f) continue;
            b.target=b.suspect=-1;
            b.leader=-1; b.relayAt=0; b.standDown(); b.underFire=0;
            b.recognition=0;
            b.distracted=time+(beast ? 148 : 83);
            b.release=b.rushing=b.answerAt=b.pursuitUntil=0;
        }
        Vec apparent=route.apparent;
        if (path==0 && (!direct || d>11.f)) {
            float wander=direct ? .95f : 1.8f;
            float phase=.65f*id+float(time/32);
            Vec candidate=pos+front(phase)*wander;
            if (!blocked(candidate,bits)) apparent=candidate;
        }
        if (shot) {
            const float length=route.delay*343.f;
            const float reach=r*route.gain*(1+.13f*length);
            hearShot(id,apparent,d,clamp(1-length/std::max(.01f,reach),0.f,1.f));
            continue;
        }
        const bool cautious=!lure && b.pursuitUntil<=time && b.clashUntil<=time;
        const bool starting=cautious && (!b.investigating() || b.searchUntil<=time);
        const int duration=clamp(80+int((d-1.9f)*(beast?31:70)),80,beast ? 402 : 525);
        respond(id,apparent,cautious ? duration : beast ? 314 : 228);
        b.response=cautious ? Response::Check : Response::None;
        if (beast && (starting || lure) && time-b.noticed>48) {
            b.noticed=time;
            creatureCue(id,8,.68f);
        }
        if(cautious && !beast)heardBy(id,who,type,starting);
        if (starting) {
            b.until=b.pauseUntil=0;
            b.stepDistance=0;
            if (!beast) v.stride=0;
        }
    }
    if (shot) {
        // Resolve everyone's own hearing first. A Warden who heard the
        // shot gets first say, independent of actor slot or update order.
        for (bool warden:{true,false})
            for (int j=clients;j<firstVisitor;++j)
                if (a[j].hp>0 && a[j].faction==1 && bots[j].shotHeard==time &&
                    (a[j].costume()==5)==warden) coordinate(j);
        for (int j=clients;j<firstVisitor;++j) {
            auto &b=bots[j];
            if (a[j].hp>0 && a[j].faction==1 && b.shotHeard==time && b.heard==time &&
                b.response==Response::Cover && !b.responding(time)) watchFromCover(j);
        }
    }
}
// Follow a point in the world, never the emitter. A fresh noise can move
// that point. Only recognition can turn this into a pursuit.
bool Game::investigate(int id) {
    auto &b=bots[id];
    auto &v=a[id];
    if (!b.investigating()) return false;
    if (b.target>=0 || time>=b.searchUntil) {
        // Rival listening already runs on searchUntil. Consuming the
        // alert twice would restart a second stationary listen on expiry.
        if(v.faction==scavFaction && b.target<0)b.alert=false;
        b.response=Response::None;
        b.until=0;
        return false;
    }
    const bool beast=v.faction==2, raider=v.faction==scavFaction;
    v.speed=0;
    if (b.response==Response::Watch || b.response==Response::Cover) {
        // Stay on the likely approach. A closed threshold is not an order
        // to force entry. Visual recognition still runs on every scan.
        orders::face(v,b.goal,beast?7.8f:5.8f);
        if (!beast) {
            v.pose=b.response==Response::Cover;
            v.braced=true;
        }
        return true;
    }
    const bool rush=b.response==Response::Rush;
    if (!beast && !rush) v.look|=listeningWalk;
    const float range=dist(b.goal,v.pos);
    const bool arrived=range<(beast ? 1.05f : .86f);
    if (arrived || time<b.pauseUntil) {
        // Check the edges of the apparent source. Once close, settle for a
        // short listen even if a longer search was budgeted for a detour.
        if (arrived) b.searchUntil=std::min(b.searchUntil,time+109);
        v.yaw+=tick*(beast ? 1.35f : .91f)*std::sin(.052f*time+1.73f*id);
        return true;
    }
    const Vec dest=nav::steer(*this,id);
    if(!beast && nav::shortcut(*this,id,b.route.corners,b.goal,rush?4.18f:raider?.79f:.91f,
                               rush?nav::Intent::Hurry:nav::Intent::Quiet))return true;
    orders::face(v,dest,beast ? 9.2f : rush ? 6.8f : 2.3f);
    const Vec delta=dest-v.pos;
    const float d=delta.len();
    if (d<.01f) return true;
    // A sharp first bound, then stalk the last few metres. Long searches
    // still provide a moment to slip away between listening stops.
    const float stalk=gaitTable[hollow(v)].listen*(time-b.noticed<21 ? 1.17f : range<3.3f ? .54f : .86f);
    const float speed=rush ? (beast ? gaitTable[hollow(v)].chase : 4.18f) :
                      beast ? stalk : raider ? .79f : .91f;
    const Vec face=front(v.yaw);
    const float pace=speed*clamp(.63f+.42f*(face.x*delta.x+face.z*delta.z)/d,.17f,1.f);
    const Vec before=v.pos;
    walkNpc(id,delta*(std::min(d,pace*tick)/d));
    const float step=dist(v.pos,before);
    v.speed=step/tick;
    // Both boot contacts fall on the planted part of the pose. Pause at
    // double support, never halfway through a swing.
    const float cycle=beast ? gaitTable[hollow(v)].stride : rush ? 2.1f : v.strideLength();
    const int old=int(2*b.stepDistance/cycle);
    b.stepDistance+=step;
    const int contacts=int(2*b.stepDistance/cycle);
    if (!beast) v.stride=uint8_t(int(64*b.stepDistance/cycle)&63);
    if (contacts>old) {
        if (!rush && contacts%(beast ? 6 : raider ? 3 : 4)==0) b.pauseUntil=time+(beast ? 11 : raider ? 28 : 19);
        if (!beast) emit(Sound::Step,id,v.pos,rush?.93f:.37f,
             raider ? scavs[id-firstScav].gear.weight() : 14.f);
    }
    return true;
}

} // namespace dc
