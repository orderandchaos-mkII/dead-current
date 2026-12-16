#include "game.hpp"
#include "dialogue.hpp"
#include "audio.hpp"

namespace dc {
namespace {
float facing(const Actor &a,Vec target) {
    Vec d=target-a.pos, f=front(a.yaw);
    return (f.x*d.x+f.z*d.z)/std::max(.01f,d.len());
}
void turn(Actor &a,Vec target,float rate) {
    auto delta=target-a.pos;
    if (delta.len()>.02f) a.yaw+=clamp(std::remainder(std::atan2(delta.x,-delta.z)-a.yaw,2*pi),-rate*tick,rate*tick);
}
// Integrate the visible canopy along the actual line. The sparse index repeats
// large shrubs in adjacent cells, so count their depth once per sample.
float foliage(const Actor &a,const Actor &q,WorldState state) {
    const Vec start=a.view(), end=q.view(), delta=end-start;
    int count=std::max(1,int(std::ceil(delta.len()/.7f)));
    const float from=a.eye(state), h=q.eye(state)-from;
    float depth=0;
    for (int i=1;i<=count;i++) {
        float t=float(i)/count;
        const Vec p=start+delta*t;
        for (auto brush:spatial(state).get(p).brush)
            if (inside(p,*brush) && brush->h+elevation(*brush,state)>from+h*t-.1f) {
                depth+=delta.len()/count;
                break;
            }
        if (depth>2.2f) break;
    }
    return depth;
}
}

void Game::respond(int id, Vec where, int duration) {
    auto &b=bots[id];
    b.alert=true;
    b.investigating=false;
    if (dist(where,b.goal)>2) b.until=0;
    b.goal=where;
    b.heard=time;
    b.searchUntil=time+duration;
}
void Game::hear(Vec pos,float range,int who,bool lure,Noise type) {
    for (int id=clients; id<actors; ++id) {
        auto &v=a[id];
        auto &b=bots[id];
        if (v.hp<=0 || who==id || time<b.dazed ||
            (!lure && who>=clients && a[who].faction==v.faction)) continue;
        bool beast=v.faction==2;
        if (!lure && (b.target>=0 || time<b.distracted || time<b.evadeUntil)) continue;
        // The Watch and the Hollows keep their distance from one another.
        // In particular, patrol fire shouldn't summon every nearby creature.
        if (!lure && who>=clients && a[who].faction==1 && beast && !clash(id,who)) continue;
        float d=dist(pos,v.pos), r=range*(beast ? 1.13f : 1.f);
        if (d>r) continue;
        // Listen along the same direct and open-door paths as the player.
        // Compare the obstruction loss and actual path length to the cue's
        // range, without applying the mixer's distance rolloff twice.
        const auto paths=acoustics(v.pos,v.yaw,pos,bits);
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
        const bool direct=route.gain*(1+.13f*route.delay*343)>.99f;
        // A decoy steals attention while searching. An obviously visible
        // target at touching distance remains a more credible stimulus.
        if (lure) {
            if (b.target>=0 && dist(v.pos,a[b.target].pos)<3.5f) continue;
            b.target=b.suspect=-1;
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
        const bool cautious=!lure && b.pursuitUntil<=time && b.clashUntil<=time;
        const bool starting=cautious && (!b.investigating || b.searchUntil<=time);
        const int duration=clamp(80+int((d-1.9f)*(beast?31:70)),80,beast ? 402 : 525);
        respond(id,apparent,cautious ? duration : beast ? 314 : 228);
        b.investigating=cautious;
        if (beast && (starting || lure) && time-b.noticed>48) {
            b.noticed=time;
            creatureCue(id,8,.68f);
        }
        if(cautious && !beast)heardBy(id,who,type,starting);
        if (starting) {
            b.until=b.pauseUntil=b.listenAt=0;
            b.stepDistance=0;
            if (!beast) v.stride=0;
        }
    }
}
// Follow a point in the world, never the emitter. A fresh noise can move
// that point. Only recognition can turn this into a pursuit.
bool Game::investigate(int id) {
    auto &b=bots[id];
    auto &v=a[id];
    if (!b.investigating) return false;
    if (b.target>=0 || time>=b.searchUntil) {
        b.investigating=false;
        b.until=0;
        return false;
    }
    const bool beast=v.faction==2, raider=v.faction==scavFaction;
    if (!beast) v.look|=listeningWalk;
    v.speed=0;
    const float range=dist(b.goal,v.pos);
    const bool arrived=range<(beast ? 1.05f : .86f);
    if (arrived || time<b.pauseUntil) {
        // Check the edges of the apparent source. Once close, settle for a
        // short listen even if a longer search was budgeted for a detour.
        if (arrived) b.searchUntil=std::min(b.searchUntil,time+109);
        v.yaw+=tick*(beast ? 1.35f : .91f)*std::sin(.052f*time+1.73f*id);
        return true;
    }
    if (time<b.until && dist(b.waypoint,v.pos)<.07f) b.until=0;
    if (time>=b.until && time>=b.listenAt) {
        b.listenAt=time+24;
        const Vec delta=b.goal-v.pos;
        // Check only the next two metres. Walking reduces the cost of
        // periodically planning a route around an obstructed shelf or wall.
        for (float along=.32f;along<std::min(range,2.1f);along+=.32f) {
            if (!blocked(v.pos+delta*(along/range),bits,.39f)) continue;
            b.waypoint=detour(v.pos,b.goal);
            if (dist(b.waypoint,v.pos)>.22f) b.until=time+94;
            break;
        }
    }
    const Vec dest=time<b.until ? b.waypoint : b.goal;
    turn(v,dest,beast ? 9.2f : 2.3f);
    const Vec delta=dest-v.pos;
    const float d=delta.len();
    if (d<.01f) return true;
    // A sharp first bound, then stalk the last few metres. Long searches
    // still provide a moment to slip away between listening stops.
    const float stalk=gaitTable[hollow(v)].listen*(time-b.noticed<21 ? 1.17f : range<3.3f ? .54f : .86f);
    const float speed=beast ? stalk : raider ? .79f : .91f;
    const float pace=speed*clamp(.63f+.42f*facing(v,dest),.17f,1.f);
    const Vec before=v.pos;
    move(v.pos,delta*(std::min(d,pace*tick)/d),bits);
    const float step=dist(v.pos,before);
    v.speed=step/tick;
    // Both boot contacts fall on the planted part of the pose. Pause at
    // double support, never halfway through a swing.
    const float cycle=beast ? gaitTable[hollow(v)].stride : v.strideLength();
    const int old=int(2*b.stepDistance/cycle);
    b.stepDistance+=step;
    const int contacts=int(2*b.stepDistance/cycle);
    if (!beast) v.stride=uint8_t(int(64*b.stepDistance/cycle)&63);
    if (contacts>old) {
        if (contacts%(beast ? 6 : raider ? 3 : 4)==0) b.pauseUntil=time+(beast ? 11 : raider ? 28 : 19);
        if (!beast) emit(Sound::Step,id,v.pos,.37f,
             raider ? scavs[id-firstScav].gear.weight() : 14.f);
    }
    return true;
}

bool Game::sight(int id,int n) const {
    const auto &v=a[id], &q=a[n];
    float d=dist(v.pos,q.pos);
    if (q.hp<=0 || v.faction==q.faction || d>32 || smoke(v.pos,q.pos)) return false;
    const auto &b=bots[id];
    bool beast=v.faction==2;
    if (d>1.6f && facing(v,q.pos)<(b.target==n ? -.16f : b.alert ? .08f : beast ? .26f : .46f))
        return false;
    if (d>2.5f) {
        float range=beast ? 24.f : 26.f;
        if (n<clients) {
            range*=q.pose==2 ? .52f : q.pose==1 ? .78f : 1.f;
            if (night && !lit(n)) range*=beast ? .79f : .49f;
            if (q.look&8) range=30;
            if (q.speed>4) range*=1.13f;
        }
        if (b.target==n) range+=3;
        if (d>range) return false;
        float cover=foliage(v,q,bits);
        if (cover>0 && d>range/(1+cover*(q.pose ? 1.67f : .94f))) return false;
    }
    return Ray{v.view(),q.view(),v.eye(bits),q.eye(bits)}.loss(bits)==0;
}
void Game::perceive(int id) {
    Actor &v=a[id];
    auto &b=bots[id];
    if (b.distracted>time) return;
    // Re-evaluate every nearby faction, retaining the previous target only
    // while there is fresh sensory evidence for it.
    int candidate=-1;
    float score=34;
    for (int n=0;n<actors;n++) {
        if (n==id || a[n].hp<=0 || v.faction==a[n].faction) continue;
        const bool opposed=(v.faction==1 && a[n].faction==2) || (v.faction==2 && a[n].faction==1);
        if (opposed && !clash(id,n)) {
            if (dist(v.pos,a[n].pos)<(v.faction==1?25.f:18.f) && sight(id,n))
                recoilFrom(id,n,a[n].pos,162);
            continue;
        }
        float cost=dist(v.pos,a[n].pos)*(b.target==n?.8f:b.suspect==n?.9f:1.f);
        if (cost>=score || !sight(id,n)) continue;
        score=cost;
        candidate=n;
    }
    if (candidate<0) {
        if (b.target>=0) {
            b.target=-1;
            b.committed=0;
            b.shots=0;
        }
        b.recognition=std::max(0.f,b.recognition-.16f);
        if (b.recognition<=0) b.suspect=-1;
        return;
    }
    const auto &q=a[candidate];
    const float d=dist(v.pos,q.pos);
    if (candidate!=b.suspect) {
        b.recognition=0;
        b.target=-1;
        b.shots=0;
        b.suspect=candidate;
    }
    float gain=(.38f-.009f*std::min(28.f,d))*(b.alert?1.58f:1.f);
    if (candidate<clients) {
        gain*=q.pose==2 ? .39f : q.pose==1 ? .68f : 1.f;
        if (night && !lit(candidate)) gain*=.71f;
        if (q.speed>4 || (q.look&8)) gain*=1.65f;
        if (facing(v,q.pos)<.65f) gain*=.71f;
    }
    if (v.faction==2 && (!q.pose || b.alert)) gain*=1.14f;
    if (d<1.6f) gain=1;
    b.recognition=std::min(1.f,b.recognition+gain);
    if (b.recognition<1) {
        if (b.recognition>.48f) turn(v,q.pos,3.6f);
        if (v.faction!=2 && q.speed>.13f && d>8 && b.recognition>.18f && b.recognition<.45f) {
            const int role=speaker(id);
            if(role==dialogue::Climber || role==dialogue::Rookie || role==dialogue::Boatman)
                say(id,dialogue::Quiet);
        }
        return;
    }
    if (b.target!=candidate) {
        b.committed=time;
        b.shots=0;
        b.until=0;
        if (v.faction!=2) {
            // A challenge is appropriate for a recognised raider. A Horror
            // has to actually hurt the speaker before the panic take plays.
            const bool challenge=q.faction!=2 && !(v.faction==scavFaction && d>12) &&
                                 say(id,dialogue::Challenge);
            if(!challenge && time>=chatter[id].until && time-b.seen>130)
                emit(Sound::Alert,id,v.pos,.77f);
            if(challenge && speaker(id)==dialogue::Mire)
                b.cd=std::max(b.cd,1.43f);
            // A shout passes one last sighting to nearby members of this
            // watch. Each listener still has to see and identify a target.
            if (v.faction==1 && b.post>=0 && time>=b.assistAt) {
                b.assistAt=time+240;
                for (int j=clients;j<firstScav;++j) {
                    auto &mate=bots[j];
                    if (j==id || a[j].hp<=0 || mate.post!=b.post || mate.target>=0 ||
                        time<mate.dazed || time<mate.distracted || time-mate.seen<50) continue;
                    if (dist(v.pos,a[j].pos)>(clear(v.pos,a[j].pos,bits)?19.f:8.f)) continue;
                    respond(j,q.pos,197);
                }
            }
            float delay=d<1.6f && candidate>=clients ? .055f : .34f+.23f*roll();
            b.cd=std::max(b.cd,delay);
        } else if (time-b.challenge>121 && !b.release && time>=b.rushing) {
            b.challenge=time;
            creatureCue(id,4,1.14f);
        }
    }
    if (v.faction==2) b.sightHeight=q.eye(bits);
    b.target=candidate;
    b.investigating=false;
    if (candidate<clients || q.faction==scavFaction) {
        b.pursuitUntil=time+161;
        b.evadeUntil=0;
    } else if ((v.faction==1 && q.faction==2) || (v.faction==2 && q.faction==1)) {
        b.clashUntil=time+218;
        b.evadeUntil=0;
    }
    b.alert=true;
    b.seen=time;
    b.searchUntil=time+(v.faction==2 ? 347 : 245);
    b.goal=q.pos;
}
bool Game::fireGuard(int id,int n,float power) {
    auto &b=bots[id];
    if (n<0 || b.cd>0 || b.dazed>time || b.trapped>time || !sight(id,n)) return false;
    const auto &v=a[id], &q=a[n];
    float d=dist(v.pos,q.pos);
    if (d>18 || (d>1.6f && facing(v,q.pos)<.925f)) return false;
    float hold=clamp((time-b.committed)/185.f,0.f,1.f);
    float chance=.39f+.46f*hold-.014f*d+.18f*(d<5);
    if (q.pose) chance-=q.pose==1?.07f:.17f;
    if (q.speed>4) chance-=.13f;
    if (b.rattled>time) chance*=.5f;
    if (night && n<clients && !lit(n)) chance*=.69f;
    bool hit=roll()<clamp(chance,.1f,.91f) || (d<1.65f && n>=clients);
    bool precise=hit && hold>.78f && b.shots>=2 && time>=b.rattled && roll()<.095f;
    emit(Sound::Pulse,id,v.pos,.87f);
    hear(v.pos,26.f,id);
    b.shots++;
    b.cd=(v.faction==scavFaction ? 1.15f : .93f)+roll()*.31f;
    constexpr Zone zones[]{Zone::LeftLeg,Zone::Abdomen,Zone::Chest,Zone::RightArm,
                            Zone::RightLeg,Zone::LeftArm,Zone::Chest,Zone::Chest};
    const Zone aim=precise ? Zone::Head : hit ? zones[rng()%8] : Zone::Chest;
    const auto point=bodyPoint(q,aim);
    Ray ray{v.view(),point.pos,v.eye(bits)-.14f,elevation(q.pos,bits)+point.y};
    if (!hit) {
        ray.b=ray.b+right(v.yaw)*((roll()<.5f?-1.f:1.f)*(.67f+roll()*.69f))+front(v.yaw)*2.3f;
        ray.h=std::max(.08f,ray.h+.65f*roll()-.37f);
        trace(id,ray,false,bits);
        return true;
    }
    // An arm or a low wall can be in front of the intended part. Resolve
    // from the actual segment, then use the same endpoint for its effect.
    float t=1;
    Zone struck=bodyHit(q,ray,bits,t);
    ray.b=ray.a+(ray.b-ray.a)*t;
    ray.h=ray.y+(ray.h-ray.y)*t;
    bool connected=struck!=Zone::Auto && ray.loss(bits)==0;
    trace(id,ray,connected,bits);
    if (connected) damage(n,precise && struck==Zone::Head ? 51.f : power,id,struck,
                          v.faction==1 ? Impact::Militia : Impact::Standard);
    return true;
}

// A nearby closed threshold is a temporary refuge. A hunter must get to the
// correct side, commit to the noisy action, then regain sight on the far side.
bool Game::breach(int id) {
    auto &b=bots[id];
    auto &v=a[id];
    bool beast=v.faction==2;
    if (!b.alert || b.target>=0 || time>=b.searchUntil) { b.door=-1; return false; }
    const auto &doors=world(bits).doors;
    float best=2.42f;
    int chosen=-1;
    for (int i=0;i<int(doors.size());++i) {
        if (open(bits,i)) continue;
        const auto &door=doors[i];
        float distance=dist(v.pos,door);
        if (distance>best || (b.goal.z-door.z)*(v.pos.z-door.z)>.01f) continue;
        if (std::abs(door.x-v.pos.x)>1.8f) continue;
        chosen=i; best=distance;
    }
    if (chosen<0) { b.door=-1;return false; }
    if (b.door!=chosen) {
        b.door=chosen;
        b.doorAt=time+(beast ? 155 : 94);
        emit(beast ? Sound::DoorBatter : Sound::Clink,id,doors[chosen],1.f);
    } else if (beast && b.doorAt-time==79) emit(Sound::DoorBatter,id,doors[chosen],1.14f);
    if (time>=b.doorAt) {
        bits|=1<<chosen;
        b.door=-1;
        b.until=0;
        emit(Sound::Door,id,doors[chosen],1.1f);
    }
    turn(v,doors[chosen],5);
    v.speed=0;
    return true;
}

void Game::think(int id) {
    auto &v=a[id];
    auto &b=bots[id];
    bool beast=v.faction==2;
    b.cd=std::max(0.f,b.cd-tick);
    if (v.hp<=0) return;
    if (beast) v.look &= 0x30;
    if (b.dazed>time || b.trapped>time) {
        v.speed=0;
        if (beast) v.look|=2;
        else v.look&=~(listeningWalk | scavSearch);
        return;
    }
    if (beast && b.answerAt) {
        int age=time-b.answerAt;
        if (age>=0 && b.interval>0 && age%b.interval==0 && age<=b.interval*2)
            emit(Sound::Answer,id,v.pos,1.22f);
        if (age>=b.interval*2) b.answerAt=0;
    }
    if (b.target>=0 && a[b.target].hp<=0) {b.target=-1;b.recognition=0;}
    if ((time+id)%(beast ? 4 : 6)==0) perceive(id);
    v.look&=~listeningWalk;
    if (v.faction==scavFaction && id>=firstScav) {
        scavenge(id);
        const auto &task=scavs[id-firstScav];
        v.look=uint8_t((v.look & ~scavSearch) |
            (v.hp>0 && v.pose==1 && task.site>=0 && task.waitUntil>time ? scavSearch:0));
        return;
    }
    if (b.alert && b.searchUntil==0) b.searchUntil=time+328;
    if (withdraw(id)) return;
    if (beast && time-b.challenge<17 && b.target>=0 && !b.release && time>=b.rushing &&
        (b.target<clients || dist(v.pos,b.goal)>=1.6f)) {
        // Eyes catch first. The limb brace, neck and cry follow. This is
        // short enough to read the lock without losing the pursuit.
        turn(v,b.goal,9.4f);
        v.speed=0;
        return;
    }
    if (beast && hunt(id)) return;
    if (breach(id)) return;
    if (investigate(id)) return;
    if (b.target<0 && b.alert && time>b.searchUntil) {
        b.alert=false;
        b.until=0;
        b.goal=b.home;
        b.returning=true;
        b.dwell=0;
    }
    if (!beast && b.post>=0 && b.target<0 && !b.alert) {
        if (dist(v.pos,b.goal)<.67f) {
            if (b.dwell==0) b.dwell=time+93+int(rng()%118);
            if (b.sentry || time<b.dwell) {
                v.speed=0;
                float yaw=b.watchYaw+1.08f*std::sin(time*.008f+id*2.36f);
                turn(v,v.pos+front(yaw),1.25f);
                return;
            }
            b.returning=!b.returning;
            b.goal=b.returning ? b.home : b.patrol;
            b.dwell=b.until=0;
        }
    } else if (b.target<0 && !b.alert && (time+id)%24==0 && (dist(v.pos,b.goal)<1 || roll()<.045f)) {
        Vec candidate=b.home+Vec{roll()*16-8,roll()*16-8};
        if (!blocked(candidate,bits,.5f) && (!beast || !guarded(candidate,17))) b.goal=candidate;
    }
    if (!beast && b.target>=0 && dist(v.pos,b.goal)<15) {
        turn(v,b.goal,6.3f);
        v.speed=0;
        fireGuard(id,b.target,14);
        return;
    }
    if (time<b.until && dist(b.waypoint,v.pos)<.16f) b.until=0;
    if ((time+id)%24==0 && time>=b.until && dist(v.pos,b.goal)>1.2f) {
        Vec delta=b.goal-v.pos;
        int count=std::min(44,int(delta.len()*2.5f));
        for (int i=1;i<=count;i++) {
            if (!blocked(v.pos+delta*(i*.4f/delta.len()),bits,.39f)) continue;
            b.waypoint=detour(v.pos,b.goal);
            if (dist(b.waypoint,v.pos)>.5f) b.until=time+64;
            break;
        }
    }
    Vec dest=time<b.until ? b.waypoint : b.goal;
    Vec delta=dest-v.pos;
    float d=delta.len();
    v.speed=0;
    if (d<(time<b.until?.13f:.63f)) {
        if (b.alert) v.yaw+=tick*1.23f;
        else if (beast && time-b.forage>155) b.forage=time;
        return;
    }
    turn(v,dest,beast ? (b.alert ? 9.3f : 4.8f) : 4.f);
    Vec old=v.pos;
    const Cadence &pace=gaitTable[hollow(v)];
    float speed=beast ? (b.alert ? pace.chase : pace.roam) : b.alert ? 2.38f : 1.18f;
    if (beast) speed*=clamp(.69f+.42f*facing(v,dest),.12f,1.f);
    move(v.pos,delta*(std::min(d,speed*tick)/d),bits);
    v.speed=dist(old,v.pos)/tick;
    if (beast) return;
    b.walk+=v.speed*tick;
    if (b.walk>1.22f) {
        b.walk=0;
        emit(Sound::Step,id,v.pos,b.alert?.99f:.63f,14);
    }
}
} // namespace dc
