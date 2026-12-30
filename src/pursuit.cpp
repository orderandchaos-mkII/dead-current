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
// Soft cover attenuates recognition, never the bullet or sound ray. Measure
// the union of crossed thickets so overlapping crowns and short glimpses
// across a cell boundary do not count twice or flicker between samples.
struct Screen {float depth=0,crown=0;};
Screen foliage(const Ray &view,WorldState state) {
    vector<std::pair<float,float>> spans;
    const Vec dir=view.b-view.a;
    const float length2=dir.x*dir.x+dir.z*dir.z;
    float crown=0;
    spatial(state).trace(view.a,view.b,Index::Layer::Brush,[&](Block brush) {
        brush.y+=elevation(brush,state);
        float lo,hi;
        if(!view.intersect(brush,lo,hi))return false;
        if(brush.thicket() && length2>.0001f) {
            // The box is just the broad phase. A diagonal glance past a
            // rounded canopy must not find an invisible square corner.
            const Vec offset=brush-view.a;
            const float t=(offset.x*dir.x+offset.z*dir.z)/length2;
            const Vec miss=offset-dir*t;
            const float chord2=.25f*brush.w*brush.w-miss.x*miss.x-miss.z*miss.z;
            if(chord2<=0)return false;
            const float half=std::sqrt(chord2/length2);
            lo=std::max(lo,t-half);
            hi=std::min(hi,t+half);
            if(hi<=lo)return false;
            crown=std::max(crown,hi-lo);
        }
        spans.emplace_back(lo,hi);
        return false;
    });
    if(spans.empty())return {};
    std::sort(spans.begin(),spans.end());
    float last=0,depth=0;
    for(auto [lo,hi]:spans) {
        depth+=std::max(0.f,hi-std::max(lo,last));
        last=std::max(last,hi);
    }
    const float length=std::sqrt(length2);
    return {depth*length,crown*length};
}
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
    if (q.hp<=0 || v.allied(q) ||
        !inDistrict(q.pos,.01f,bits.district)) return 0;
    const float d=dist(v.pos,q.pos);
    const auto &b=bots[id];
    const bool beast=v.faction==2;
    if (d>1.6f && facing(v,q.pos)<(b.target==n ? -.16f : b.alert ? .08f : beast ? .26f : .46f))
        return 0;
    float air=1;
    if(mapSize::full){
        if(d>fog::horizon+1.f)return 0;
        air=fog::sight(bits,time,v.view(),q.view(),v.eye(bits),q.eye(bits));
        if(air<=0)return 0;
    }
    const Ray view{v.view(),q.view(),v.eye(bits),q.eye(bits)};
    if (smoke(view) || view.loss(bits)>0) return 0;
    if (d<=2.5f) return 1;
    const auto screen=foliage(view,bits);
    // Looking into a broad bush is easier at arm's length. Further away
    // the small gaps between stems give a poor view of a low silhouette.
    // The bonus applies only to the actual chord through a mature crown.
    const float depth=screen.depth+screen.crown*(q.pose?.55f:.16f)*clamp((d-2.5f)/7.f,0.f,1.f);
    // A prone silhouette sits in the thick lower leaves. One full crown
    // can hide it while a crouching raider's head is still exposed.
    const float conceal=q.pose==2 ? 1.15f : q.pose ? 1.4f : 2.1f;
    if (depth>=conceal) return 0;
    float clarity=1.f/(1+depth*(q.pose ? 2.2f : 1.22f));
    if (night && q.faction!=2 && !lit(n)) {
        float darkness=clamp((d-4.f)/9.f,0.f,1.f);
        clarity*=1-darkness*(beast ? .36f : .90f);
    }
    return clarity*air;
}
bool Game::sight(int id,int n) const {return exposure(id,n)>0;}
// Lower cost wins. Source identity never enters the comparison. A recent
// hit matters more than a muzzle pointed this way, which matters more than
// someone walking past. Compare visible candidates on the same scale.
float Game::threatCost(int id,int n,float distance) const {
    const auto &b=bots[id];
    const auto &q=a[n];
    float cost=distance;
    if(a[id].faction==2 && n<clients && p[n].diet.odour<=100)cost*=1-.0038f*p[n].diet.odour;
    if (n==b.target) cost*=time-b.committed<25 ? .62f : .79f;
    else if (n==b.suspect) cost*=.87f;
    if (b.attacker==n && time-b.hitAt<119)
        cost*=.31f+.69f*(time-b.hitAt)/119.f;
    if (q.faction==2) {
        const bool attacking=q.named() ? q.action()==Gesture::Coil || q.action()==Gesture::Strike :
                                         (q.look&5)!=0;
        if (attacking && facing(q,a[id].pos)>.65f) cost*=.54f;
    } else if (time-bots[n].firedAt<38 && facing(q,a[id].pos)>.78f) cost*=.66f;
    return cost;
}

void Game::perceive(int id) {
    Actor &v=a[id];
    auto &b=bots[id];
    if (b.distracted>time) return;
    if (v.faction==2 && (b.release || time<b.rushing)) {
        // A telegraphed strike has an immutable aim. Losing sight during
        // the wind-up is legal, redirecting it to a bystander is not.
        if (b.target>=0 && !sight(id,b.target)) b.target=-1;
        return;
    }
    // Re-evaluate every nearby faction, retaining the previous target only
    // while there is fresh sensory evidence for it.
    int candidate=-1;
    float score=std::numeric_limits<float>::infinity(), clarity=0;
    for (int n=0;n<actors;n++) {
        if (n==id || a[n].hp<=0 || v.allied(a[n])) continue;
        const float distance=dist(v.pos,a[n].pos);
        if (mapSize::full && distance>fog::horizon+1.f) continue;
        float cost=threatCost(id,n,distance);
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
            const bool continuing=b.responding(time) &&
                (b.assignment==Directive::Flank || b.assignment==Directive::Rear);
            if (!continuing && !b.usingCover() && time>=b.underFire) b.standDown();
        }
        b.recognition=std::max(0.f,b.recognition-.16f);
        if (b.recognition<=0) b.suspect=-1;
        return;
    }
    const auto &q=a[candidate];
    const float d=dist(v.pos,q.pos);
    const bool moving=!b.approach.empty() &&
        (b.assignment==Directive::Flank || b.assignment==Directive::Rear);
    const bool manoeuvre=b.responding(time) && time>=b.underFire && d>6 && dist(q.pos,b.report)<5 &&
        (moving || (b.assignment==Directive::Cover && bots[b.leader].magAt>=0));
    if (candidate!=b.suspect) {
        b.recognition=b.attacker==candidate && time-b.hitAt<80?.43f:0.f;
        b.target=-1;
        b.shots=0;
        if (!manoeuvre && (!b.usingCover() || candidate!=b.lastContact)) b.standDown();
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
            const bool called=watch && b.post>=0 &&
                              time>=b.assistAt && !b.responding(time);
            const bool warned=q.faction==2 && sighting(id,candidate);
            if (called) callWatch(id,q.pos);
            bool quiet=false;
            if (!watch && id>=firstScav) {
                auto &runner=scavs[id-firstScav];
                quiet=q.faction!=2 && d>7 && facing(q,v.pos)<.32f &&
                      time>=b.rattled && time>=b.underFire && !b.usingCover();
                runner.avoiding=quiet;
            }
            const bool challenge=quiet || warned || chatter[id].until>time ||
                (q.faction!=2 && (watch || d<=12) && say(id,dialogue::Challenge));
            if (!challenge && time-b.seen>130 && time>=chatter[id].next && d<22)
                emit(Sound::Alert,id,v.pos,.77f);
            const bool again=b.lastContact==candidate && time-b.seen<114;
            float delay=again ? .09f : (watch?.143f:.193f)+roll()*.118f;
            if (d<1.6f) delay=.055f;
            // A fresh patrol surveying the street needs time to shoulder
            // its weapon on a distant, quiet contact. The same rule covers
            // rival raiders. A close rush or incoming fire breaks the pause.
            if (mapSize::full && watch && b.post>=originalPosts && b.lastContact<0 &&
                d>14 && b.firedAt<0 && b.hitAt<0 && time-bots[candidate].firedAt>120 &&
                b.dwell>time && q.faction!=2)
                delay+=.58f+clamp((d-14.f)/38.f,0.f,1.f)*.35f;
            b.cd=std::max(b.cd,delay);
            // A long sidestep out from a deep doorway can outlast the
            // fast reacquisition window. Keep the normal reaction delay
            // but finish this peek instead of ducking back on first sight.
            if (!manoeuvre && (!b.usingCover() || b.lastContact!=candidate)) b.standDown();
            b.lastContact=candidate;
            if (watch && !manoeuvre) {
                b.leader=-1;
                b.assignment=Directive::None;
            }
        } else if (time-b.challenge>121 && !b.release && time>=b.rushing) {
            b.challenge=time;
            creatureCue(id,4,1.14f);
        }
    }
    if (beast) b.track.observe(time,candidate,q.pos);
    b.sightHeight=q.eye(bits);
    b.target=candidate;
    b.response=Bot::Response::None;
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
// A little reaction time for a player surprised in the open. Count actual
// shots across the whole squad, never peeks or target reacquisitions. These
// are live rounds. The normal sweep can still hit an intervening actor.
float Game::openingAccuracy(int target,float distance) {
    if(target<0 || target>=clients)return 1.f;
    auto &player=p[target];
    if (time-player.lastIncoming>8*60)
        player.openingRounds=distance>6.f && time-bots[target].firedAt>134 ? 2 : 0;
    player.lastIncoming=time;
    if (time-bots[target].firedAt<=134 || distance<=6.f)player.openingRounds=0;
    if (!player.openingRounds)return 1.f;
    return --player.openingRounds ? .48f : .82f;
}

bool Game::fireGuard(int id,int n,float power) {
    auto &b=bots[id];
    if (n<0 || a[id].vault.active() || b.crossing.moving || b.cd>0 || b.magAt>=0 || b.dazed>time || b.trapped>time) return false;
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
    const float scope=magnification(id);
    const float hold=clamp((time-b.committed)/149.f,0.f,1.f);
    // Smooth falloff even beyond the longest unobstructed street. A magnified
    // optic helps the distant shot. It can't erase darkness or running.
    const float range=(watch?32.f:25.f)+10.f*scope;
    const float offset=std::max(0.f,d-3)/range;
    float chance=(.41f+.47f*hold+.16f*(d<5))/(1+offset*offset);
    if (q.pose) chance*=q.pose==1?.84f:.62f;
    if (q.speed>4) chance*=.63f;
    else if (q.speed>1.8f) chance*=.84f;
    if (b.rattled>time) chance*=.5f;
    if (v.speed>2.8f) chance*=.77f;
    chance*=(.37f+.63f*clarity)*std::max(.16f,1-.91f*b.injury.instability());
    const float aimScale=openingAccuracy(n,d);
    bool hit=roll()<std::min(.91f,chance)*aimScale || d<1.65f;
    bool precise=hit && time>=b.rattled && hold>.78f && b.shots>=2 && roll()<.084f;
    const Kit &issued=id<firstScav ? b.issued : scavs[id-firstScav].gear.arms[scavs[id-firstScav].gear.active];
    const Kit arm=isFrame(issued.frame) ? issued : Kit{watch?Vesper:Kite};
    emit(Sound::Pulse,id,v.pos,arm.reportGain(),v.pose);
    b.firedRounds++;
    reportShot(id,arm);
    b.shots++;
    // A close pair, then space to break contact. A post doesn't fire in
    // lockstep and a rival on the move waits longer for the follow-up.
    const bool pair=(b.shots&1) && roll()<(watch ? (scope?.29f:.72f):.84f);
    b.cd=pair ? .245f+roll()*.126f : watch ? .735f+roll()*.36f : .48f+roll()*.29f;
    b.cd=std::max(b.cd,arm.cooldown());
    constexpr Zone zones[]{Zone::LeftLeg,Zone::Abdomen,Zone::Chest,Zone::RightArm,
                            Zone::RightLeg,Zone::LeftArm,Zone::Chest,Zone::Chest};
    const Zone aim=precise ? Zone::Head : hit ? zones[rng()%8] : Zone::Chest;
    const auto point=bodyPoint(q,aim,time);
    Ray ray{v.view(),point.pos,muzzle,q.floor(bits)+point.y};
    const auto profile=arm.pulse();
    ray.h+=profile.drop(d)*(scope ? .93f : .42f+.35f*hold);
    if (!hit) {
        ray.b=ray.b+right(v.yaw)*((roll()<.5f?-1.f:1.f)*(.61f+roll()*(.68f+.54f*offset)))+front(v.yaw)*2.3f;
        ray.h=std::max(.08f,ray.h+.65f*roll()-.37f);
    }
    const auto shot=sweep(id,ray,profile,bits,hit?n:NoTarget);
    fireTrail(shot.trail);
    flyby(id,shot);
    if (shot.target>=0) {
        const float scale=profile.power/Kit{arm.frame}.pulse().power;
        pulseDamage(id,shot,power*scale*profile.retained(shot.distance),
                    watch ? Impact::Militia : Impact::Standard,chargeHarm(arm.ammo()));
    }
    fightVoice(id,n,shot.target==n);
    return true;
}

// A nearby closed threshold is a temporary refuge. A hunter must get to the
// correct side, commit to the noisy action, then regain sight on the far side.
bool Game::breach(int id) {
    auto &b=bots[id];
    auto &v=a[id];
    bool beast=v.faction==2;
    if (!b.alert || b.target>=0 || time>=b.searchUntil || b.response==Bot::Response::Watch ||
        b.response==Bot::Response::Cover) { b.door=-1; return false; }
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
    if (v.leap) {nav::advanceLeap(*this,id);return;}
    if (!beast && b.crossing.moving) {crossCover(id);return;}
    if (beast) v.look &= 0x30;
    if (b.dazed>time || b.trapped>time) {
        v.speed=0;
        if (beast) v.look|=2;
        else {v.look&=~(listeningWalk | scavSearch);v.braced=false;v.lean=0;}
        return;
    }
    if(beast && (time+id*13)%60==0)followScent(id);
    if (beast && b.answerAt) {
        int age=time-b.answerAt;
        if (age>=0 && b.interval>0 && age%b.interval==0 && age<=b.interval*2)
            emit(Sound::Answer,id,v.pos,1.22f);
        if (age>=b.interval*2) b.answerAt=0;
    }
    if (b.target>=0 && a[b.target].hp<=0) {b.target=-1;b.recognition=0;b.standDown();}
    if (b.fleeing() && escapeHorror(id))return;
    if ((time+id)%(beast ? 3 : 6)==0) {
        perceive(id);
        if (v.faction==1 && breakContact(id) && escapeHorror(id))return;
    }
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
    if (beast && (b.target>=0 || b.alert || b.investigating()) && nav::tryLeap(*this,id))return;
    if (beast && hunt(id)) return;
    if (!beast && (b.usingCover() || time<b.underFire) && fight(id)) return;
    if (!beast) {v.lean=0;v.pose=0;}
    if (b.leader>=clients && (b.assignment==Directive::Rear || b.assignment==Directive::Flank) &&
        b.responding(time) && !beast && watchDuty(id)) return;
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
            if (b.dwell==0) b.dwell=time+(b.post>=originalPosts ? 54+int(rng()%94) : 93+int(rng()%118));
            if (b.sentry || time<b.dwell) {
                v.speed=0;
                float yaw=b.watchYaw+1.08f*std::sin(time*.008f+id*2.36f);
                turn(v,v.pos+front(yaw),1.25f);
                return;
            }
            if (b.post>=originalPosts) {
                // A diversion or relief walk-in ends at home. Resume the
                // loop from there without skipping the third observation point.
                if (dist(b.goal,b.home)<1) b.goal=b.patrol;
                else if (dist(b.goal,b.patrol)<1) b.goal=b.via;
                else b.goal=b.home;
                b.returning=dist(b.goal,b.home)<1;
                b.watchYaw=std::atan2(b.goal.x-v.pos.x,v.pos.z-b.goal.z);
            } else {
                b.returning=!b.returning;
                b.goal=b.returning ? b.home : b.patrol;
            }
            b.dwell=b.until=0;
        }
    } else if (b.target<0 && !b.alert && (time+id)%24==0 && (dist(v.pos,b.goal)<1 || roll()<.045f)) {
        const bool roamer=id>=roamingStart && id<particleSlot;
        const float span=roamer ? (mapSize::widthLimit(bits.district)>200?43.f:30.f) :
                         mapSize::full && beast ? 22.f : 8.f;
        Vec candidate=b.home+Vec{(roll()*2.f-1.f)*span,(roll()*2.f-1.f)*span};
        // Give a foraging Hollow in a narrow yard a local walk if it
        // still hasn't left its nest after one complete feeding pose.
        if (beast && time-b.forage>=91 && time-b.forage<156 && dist(v.pos,b.goal)<1 &&
            dist(v.pos,b.home)<1) {
            candidate=nav::firstStride(v.pos,bits,nav::body(v),id+time/24);
        }
        if (beast ? (!roamer || inDistrict(candidate,0,bits.district)) && nav::fits(candidate,bits,nav::body(v)) && !guarded(candidate,7)
                  : !blocked(candidate,bits,.5f)) b.goal=candidate;
    }
    const Vec dest=nav::steer(*this,id);
    if(!beast && (b.alert || (b.route.corners.empty() && b.post<0)) &&
       nav::shortcut(*this,id,b.route.corners,b.goal,b.alert?2.38f:1.18f,
                     b.alert?nav::Intent::Travel:nav::Intent::Quiet))return;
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
    float speed=beast ? (b.alert ? pace.chase : pace.roam) : b.alert ? 2.38f :
                b.post>=originalPosts ? 1.52f : 1.18f;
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
