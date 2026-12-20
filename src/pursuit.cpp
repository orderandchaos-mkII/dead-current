#include "game.hpp"
#include "dialogue.hpp"
#include "district-fog.hpp"
#include "audio.hpp"
#include "navigation.hpp"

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
        if (!v.named() && !lure && (b.target>=0 || time<b.distracted || time<b.evadeUntil || b.responding(time))) continue;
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
            b.until=b.pauseUntil=0;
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
    const Vec dest=nav::steer(*this,id);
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
    walkNpc(id,delta*(std::min(d,pace*tick)/d));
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

float Game::magnification(int id) const {
    if(id>=firstScav && a[id].faction==scavFaction) {
        auto &gear=scavs[id-firstScav].gear;
        return gear.arms[gear.active].zoom();
    }
    return bots[id].issued.zoom();
}
// Evaluate the light path before recognition and before any optics bonus.
float Game::exposure(int id,int n) const {
    const auto &v=a[id], &q=a[n];
    if (q.hp<=0 || v.faction==q.faction ||
        !inDistrict(q.pos,.01f)) return 0;
    const float d=dist(v.pos,q.pos);
    const auto &b=bots[id];
    const bool beast=v.faction==2;
    if (d>1.6f && facing(v,q.pos)<(b.target==n ? -.16f : b.alert ? .08f : beast ? .26f : .46f))
        return 0;
    float air=1;
    if(mapSize::full){
        if(d>fog::horizon+1.f)return 0;
        air=fog::recognition(v.view(),q.view(),v.eye(bits),q.eye(bits),time*tick);
        if(air<=0)return 0;
    }
    const Ray view{v.view(),q.view(),v.eye(bits),q.eye(bits)};
    if (smoke(view) || view.loss(bits)>0) return 0;
    if (d<=2.5f) return 1;
    const float depth=foliage(v,q,bits);
    if (depth>=(q.pose ? 1.55f : 2.1f)) return 0;
    float clarity=1.f/(1+depth*(q.pose ? 2.2f : 1.22f));
    if (night && q.faction!=2 && !lit(n)) {
        float darkness=clamp((d-4.f)/9.f,0.f,1.f);
        clarity*=1-darkness*(beast ? .36f : .90f);
    }
    return clarity*air;
}
bool Game::sight(int id,int n) const {return exposure(id,n)>0;}
void Game::perceive(int id) {
    Actor &v=a[id];
    auto &b=bots[id];
    if (b.distracted>time) return;
    // Re-evaluate every nearby faction, retaining the previous target only
    // while there is fresh sensory evidence for it.
    int candidate=-1;
    float score=std::numeric_limits<float>::infinity(), clarity=0;
    for (int n=0;n<actors;n++) {
        if (n==id || a[n].hp<=0 || v.faction==a[n].faction) continue;
        const bool opposed=(v.faction==1 && a[n].faction==2) || (v.faction==2 && a[n].faction==1);
        if (opposed && !clash(id,n)) {
            if (dist(v.pos,a[n].pos)<(v.faction==1?25.f:18.f) && sight(id,n))
                recoilFrom(id,n,a[n].pos,162);
            continue;
        }
        float cost=dist(v.pos,a[n].pos)*(b.target==n?(v.faction==scavFaction?.56f:.8f):b.suspect==n?.9f:1.f);
        if (cost>=score) continue;
        float visible=exposure(id,n);
        if (visible<=0) continue;
        cost*=1+(1-visible)*.72f;
        if (cost>=score) continue;
        score=cost;
        clarity=visible;
        candidate=n;
    }
    if (candidate<0) {
        if (b.target>=0) {
            b.target=-1;
            b.committed=0;
            b.shots=0;
            // Losing sight is the point of ducking behind a crate. Keep the
            // return step and the last observation, never the live target.
            if (!b.usingCover() && time>=b.underFire) b.standDown();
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
        if (!b.usingCover() || candidate!=b.lastContact) b.standDown();
        b.suspect=candidate;
        b.studying=time;
    }
    const bool beast=v.faction==2;
    const float angle=facing(v,q.pos);
    const float magnify=beast ? 0 : magnification(id);
    const float reach=beast ? 31.f : (v.faction==1 ? 35.f : 29.f)+
                       (angle>.91f ? 3.4f*magnify : 0.f);
    const float size=d/reach;
    float gain=(beast ? .62f : .466f)*clarity/(1+size*size);
    if (b.alert || b.responding(time)) gain*=1.36f;
    if (q.faction!=2) {
        gain*=q.pose==2 ? .36f : q.pose==1 ? .67f : 1.f;
        if (q.speed>4 || (q.look&8)) gain*=1.65f;
        else if (q.speed>1.8f) gain*=1.19f;
    }
    if (angle<.65f) gain*=.62f;
    // Recent direct visual memory shortens a second look. It never survives
    // a switch to a different target and never substitutes for visibility.
    if (b.lastContact==candidate && time-b.seen<110 && dist(b.goal,q.pos)<5) gain*=1.65f;
    if (d<1.6f) gain=1;
    b.recognition=std::min(1.f,b.recognition+gain);
    if (b.recognition<1) {
        if (b.recognition>.48f) turn(v,q.pos,3.6f);
        if (v.faction!=2 && q.speed>.13f && d>8 && b.recognition>.18f && b.recognition<.45f) {
            const int role=speaker(id);
            if (cast) speakCue(id,dialogue::Cue::Shadow);
            else if(role==dialogue::Climber || role==dialogue::Rookie || role==dialogue::Boatman)
                say(id,dialogue::Quiet);
        }
        return;
    }
    // Territorial Horrors can notice a far silhouette without leaving the
    // whole nest empty. A prior chase, injury or a loud disturbance changes
    // their willingness to cross open ground. They still need actual sight.
    const float territory=beast && !q.pose?std::max(31.f,attackReach[hollow(v)]):31.f;
    if (beast && b.target<0 && time>=b.pursuitUntil && time>=b.clashUntil &&
        time>=b.rattled && d>territory+(q.pose?-9.f:0.f)+(q.speed>4?8.f:0.f)+(q.look&8?7.f:0.f)+(time-b.heard<150?12.f:0.f)) {
        if (time-b.noticed>300) {b.noticed=time;creatureCue(id,8,.52f);}
        return;
    }
    if (b.target!=candidate) {
        b.committed=time;
        b.shots=0;
        b.until=0;
        if (v.faction!=2) {
            const bool watch=v.faction==1;
            const bool called=watch && b.post>=0 && q.faction!=2 &&
                              time>=b.assistAt && !b.responding(time);
            if (called) callWatch(id,q.pos);
            bool quiet=false;
            if (!watch && id>=firstScav) {
                auto &runner=scavs[id-firstScav];
                quiet=q.faction==1 && d>7 && facing(q,v.pos)<.32f &&
                      time>=b.rattled && time>=b.underFire && !b.usingCover();
                runner.avoiding=quiet;
            }
            const bool bluff=cast && !watch && candidate<clients && (raidSeed+id)%3==0;
            const bool challenge=quiet || chatter[id].until>time || (q.faction==2 ?
                speakCue(id,dialogue::Cue::Horror) :
                (watch || d<=12) && (bluff ? speakCue(id,dialogue::Cue::Bluff) : say(id,dialogue::Challenge)));
            if (!challenge && time-b.seen>130 && time>=chatter[id].next && d<22)
                emit(Sound::Alert,id,v.pos,.77f);
            const bool again=b.lastContact==candidate && time-b.seen<114;
            float delay=again ? .09f : (watch?.143f:.193f)+roll()*.118f;
            if (d<1.6f && candidate>=clients) delay=.055f;
            if (bluff && challenge) delay=std::max(.72f,delay);
            b.cd=std::max(b.cd,delay);
            // A long sidestep out from a deep doorway can outlast the
            // fast reacquisition window. Keep the normal reaction delay
            // but finish this peek instead of ducking back on first sight.
            if (!b.usingCover() || b.lastContact!=candidate) b.standDown();
            b.lastContact=candidate;
            if (watch) b.leader=-1;
        } else if (time-b.challenge>121 && !b.release && time>=b.rushing) {
            b.challenge=time;
            creatureCue(id,4,1.14f);
        }
    }
    if (beast) b.track.observe(time,candidate,q.pos);
    b.sightHeight=q.eye(bits);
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
    if (n<0 || b.cd>0 || b.magAt>=0 || b.dazed>time || b.trapped>time) return false;
    float clarity=exposure(id,n);
    if (clarity<=0) return false;
    const auto &v=a[id], &q=a[n];
    float d=dist(v.pos,q.pos);
    if (d>1.6f && facing(v,q.pos)<.964f) return false;
    // A guard can see over a parapet before the muzzle clears it. Test the
    // current pose, including lean and floor height, on every round of a pair.
    const float muzzle=v.eye(bits)-.14f;
    if (Ray{v.view(),q.view(),muzzle,q.eye(bits)}.loss(bits)>0) return false;
    const bool watch=v.faction==1;
    // The rival advantage is restricted to uniforms in NPC encounters.
    // Visibility, turn, reaction, cover, damage and wear use the usual rules.
    const bool againstWatch=v.faction==scavFaction && n>=clients && q.faction==1;
    const float scope=magnification(id);
    const float hold=clamp((time-b.committed)/149.f,0.f,1.f);
    // Smooth falloff even beyond the longest unobstructed street. A magnified
    // optic helps the distant shot. It can't erase darkness or running.
    const float range=(watch?32.f:25.f)+10.f*scope;
    const float offset=std::max(0.f,d-3)/range;
    float chance=(.41f+.47f*hold+.16f*(d<5))/(1+offset*offset);
    // Temperament is consistent for a whole raid. Some scavengers are
    // experienced at reading patrols and others are out of their depth.
    const bool green=againstWatch && (raidSeed*17u+unsigned(id)*7u)%5==0;
    if (againstWatch && !green) chance=(.88f+.12f*hold)/(1+.28f*offset*offset);
    if (q.pose) chance*=q.pose==1?.84f:.62f;
    if (q.speed>4) chance*=againstWatch && !green?.85f:.63f;
    else if (q.speed>1.8f) chance*=againstWatch && !green?.94f:.84f;
    if (b.rattled>time) chance*=againstWatch?.79f:.5f;
    if (v.speed>2.8f) chance*=againstWatch?.96f:.77f;
    chance*=(.37f+.63f*clarity)*std::max(.16f,1-.91f*b.injury.instability());
    bool hit=roll()<std::min(.91f,chance) || (d<1.65f && n>=clients);
    bool precise=hit && (againstWatch && !green ? roll()<(b.shots?.38f:.19f) :
                          time>=b.rattled && hold>.78f && b.shots>=2 && roll()<.084f);
    emit(Sound::Pulse,id,v.pos,.87f,v.pose);
    b.firedRounds++;
    hear(v.pos,32.f,id);
    b.shots++;
    // A close pair, then space to break contact. A post doesn't fire in
    // lockstep and a rival on the move waits longer for the follow-up.
    const bool pair=(b.shots&1) && roll()<(watch ? (scope?.29f:.72f):.84f);
    b.cd=pair ? .245f+roll()*.126f : watch ? .735f+roll()*.36f : .48f+roll()*.29f;
    constexpr Zone zones[]{Zone::LeftLeg,Zone::Abdomen,Zone::Chest,Zone::RightArm,
                            Zone::RightLeg,Zone::LeftArm,Zone::Chest,Zone::Chest};
    const Zone aim=precise ? Zone::Head : hit ? zones[rng()%8] : Zone::Chest;
    const auto point=bodyPoint(q,aim,time);
    Ray ray{v.view(),point.pos,muzzle,q.floor(bits)+point.y};
    const Kit &issued=id<firstScav ? b.issued : scavs[id-firstScav].gear.arms[scavs[id-firstScav].gear.active];
    const Kit arm=isFrame(issued.frame) ? issued : Kit{watch?Vesper:Kite};
    const auto profile=arm.pulse();
    ray.h+=profile.drop(d)*(scope ? .93f : .42f+.35f*hold);
    if (!hit) {
        ray.b=ray.b+right(v.yaw)*((roll()<.5f?-1.f:1.f)*(.61f+roll()*(.68f+.54f*offset)))+front(v.yaw)*2.3f;
        ray.h=std::max(.08f,ray.h+.65f*roll()-.37f);
    }
    const auto shot=sweep(id,ray,profile,bits,hit?n:NoTarget);
    effect(shot.trail);
    flyby(id,shot);
    if (shot.target>=0) {
        const float scale=profile.power/Kit{arm.frame}.pulse().power;
        pulseDamage(id,shot,power*scale*profile.retained(shot.distance),
                    watch ? Impact::Militia : Impact::Standard,chargeHarm(arm.ammo()));
    }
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
        auto side=[&](Vec p){return door.crosswise?p.x-door.x:p.z-door.z;};
        const float along=door.crosswise?door.z-v.pos.z:door.x-v.pos.x;
        if (distance>best || side(b.goal)*side(v.pos)>.01f) continue;
        if (std::abs(along)>door.width*.5f+.2f) continue;
        chosen=i; best=distance;
    }
    if (chosen<0) { b.door=-1;return false; }
    if (b.door!=chosen) {
        b.door=chosen;
        b.doorAt=time+(beast ? 155 : 94);
        emit(beast ? Sound::DoorBatter : Sound::Clink,id,doors[chosen],1.f);
    } else if (beast && b.doorAt-time==79) emit(Sound::DoorBatter,id,doors[chosen],1.14f);
    if (time>=b.doorAt) {
        shiftDoor(chosen,id,1.1f);
        b.door=-1;
        b.until=0;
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
        else {v.look&=~(listeningWalk | scavSearch);v.braced=false;v.lean=0;}
        return;
    }
    if (beast && b.answerAt) {
        int age=time-b.answerAt;
        if (age>=0 && b.interval>0 && age%b.interval==0 && age<=b.interval*2)
            emit(Sound::Answer,id,v.pos,1.22f);
        if (age>=b.interval*2) b.answerAt=0;
    }
    if (b.target>=0 && a[b.target].hp<=0) {b.target=-1;b.recognition=0;b.standDown();}
    if ((time+id)%(beast ? 3 : 6)==0) perceive(id);
    if (!beast) {
        if (!v.braced) v.duck=v.crouch();
        v.braced=false;
        v.lean=0;
        v.pitch*=.86f;
    }
    v.look&=~listeningWalk;
    if (v.faction==scavFaction && id>=firstScav) {
        scavenge(id);
        const auto &task=scavs[id-firstScav];
        v.look=uint8_t((v.look & ~scavSearch) |
            (v.hp>0 && v.pose==1 && task.site>=0 && task.waitUntil>time ? scavSearch:0));
        return;
    }
    if (b.joining && (b.alert || b.target>=0 || b.evadeUntil>time) && b.order==Bot::Order::None)
        b.approach.clear();
    if (!beast && b.relayAt && time>=b.relayAt) callWatch(id,b.report);
    if (b.alert && b.searchUntil==0) b.searchUntil=time+328;
    // Let a guard finish looking into a faint silhouette before idly
    // turning away. A new obstruction drains suspicion on the next scan.
    if (!beast && b.target<0 && b.suspect>=0 && time-b.studying<54 && b.recognition>.12f &&
        !b.alert && time>=b.evadeUntil) {
        v.speed=0;
        return;
    }
    if (withdraw(id)) return;
    if (beast && time-b.challenge<challengeTicks && b.target>=0 && !b.release && time>=b.rushing &&
        (b.target<clients || dist(v.pos,b.goal)>=1.6f)) {
        // Eyes catch first. The limb brace, neck and cry follow. This is
        // short enough to read the lock without losing the pursuit.
        turn(v,b.goal,9.4f);
        v.speed=0;
        return;
    }
    if (beast && hunt(id)) return;
    if (!beast && (b.usingCover() || time<b.underFire) && fight(id)) return;
    if (!beast) {v.lean=0;v.pose=0;}
    if (breach(id)) return;
    if (investigate(id)) return;
    if (b.target<0 && b.alert && time>b.searchUntil) {
        b.alert=false;
        b.until=0;
        b.goal=b.home;
        b.returning=true;
        b.dwell=0;
    }
    if (!beast && watchDuty(id)) return;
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
        const float span=mapSize::full && beast ? 22.f : 8.f;
        Vec candidate=b.home+Vec{(roll()*2.f-1.f)*span,(roll()*2.f-1.f)*span};
        if (!blocked(candidate,bits,.5f) && (!beast || !guarded(candidate,17))) b.goal=candidate;
    }
    const Vec dest=nav::steer(*this,id);
    Vec delta=dest-v.pos;
    float d=delta.len();
    v.speed=0;
    if (d<(b.route.corners.size()>1?.015f:.63f)) {
        if (b.alert) v.yaw+=tick*1.23f;
        else if (beast && time-b.forage>155) b.forage=time;
        return;
    }
    turn(v,dest,beast ? (b.alert ? 9.3f : 4.8f) : 4.f);
    Vec old=v.pos;
    const Cadence &pace=gaitTable[hollow(v)];
    float speed=beast ? (b.alert ? pace.chase : pace.roam) : b.alert ? 2.38f : 1.18f;
    if (!beast && b.target<0 && nestDistance(v.pos)<12.25f) {
        speed=.83f;
        v.look|=listeningWalk;
    }
    if (beast) speed*=clamp(.69f+.42f*facing(v,dest),.12f,1.f);
    walkNpc(id,delta*(std::min(d,speed*tick)/d));
    v.speed=dist(old,v.pos)/tick;
    if (beast) return;
    b.walk+=v.speed*tick;
    if (b.walk>1.22f) {
        b.walk=0;
        emit(Sound::Step,id,v.pos,b.alert?.99f:.63f,14);
    }
}
} // namespace dc
