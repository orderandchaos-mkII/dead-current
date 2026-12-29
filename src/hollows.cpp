#include "navigation.hpp"

namespace dc {
namespace {
constexpr float hazeRadius=4.5f;
// Keep the network endpoint in the same playable strip as the shot.
// Solids, gates and terrain are still tested during flight, every tick.
Vec withinEdge(Vec from,Vec delta,int area) {
    if (inDistrict(from+delta,0,area)) return from+delta;
    float lo=0,hi=1;
    for (int i=0;i<10;i++) {
        const float t=(lo+hi)*.5f;
        if (inDistrict(from+delta*t,0,area)) lo=t;
        else hi=t;
    }
    return from+delta*lo;
}
Vec aimAt(Hollow kind,Vec origin,const SightTrack &track,Vec mark,Vec &fork,int area) {
    fork={};
    Vec velocity=track.pace;
    const Vec gap=mark-origin;
    const float d=std::max(.01f,gap.len());
    const Vec line=gap*(1.f/d);
    const Vec across=velocity-line*(line.x*velocity.x+line.z*velocity.z);
    // The Rasp throws its weight into a crossing. The eye tracks the
    // whole stride. Bile lands a little short of the victim's escape.
    if (kind==Rasp) velocity=across;
    if (kind==Canker) velocity=velocity*.81f;
    // Against a sustained crossing Venin opens two fangs, leaving a
    // lane between them. One fang leads, the other mirrors the lead.
    const bool split=kind==Venin && d>4.f && across.len()>1.25f;
    if (kind==Venin && !split) velocity=velocity-across;
    const float speed=kind==Rasp ? rushStep/tick : boltSpeed[kind];
    Vec lead{};
    for (int i=0;i<3;i++) {
        const float travel=std::max(0.f,(gap+lead).len()-(kind==Rasp?1.1f:0.f));
        lead=velocity*(tellTicks[kind]*tick+travel/speed);
    }
    // Don't lead through a doorway into the next street or aim so
    // far to one side that the wind-up no longer points at the threat.
    lead=lead*std::min(1.f,.72f*d/std::max(.01f,lead.len()));
    if (split) {
        const Vec forward=line*(line.x*lead.x+line.z*lead.z);
        fork=lead-forward;
        lead=forward;
    }
    return withinEdge(mark,lead,area);
}
// Space the beginnings of local tells, not the hits. During the gap
// other hunters can still pursue. A different quarry needs no token.
bool overlappingTell(const Game &g,int id,int who) {
    for (int j=clients;j<firstVisitor;j++) {
        const auto &other=g.a[j];
        if (id==j || other.hp<=0 || other.faction!=2) continue;
        const auto &b=g.bots[j];
        if (b.warnedWho==who && g.time-b.warned<tellSpacing && dist(g.a[id].pos,other.pos)<38)
            return true;
    }
    return false;
}
// Between spits, look for a short, visible lane around the target.
// Test each side only once per shot. If both are bad, resume the chase.
// The memory here is the last observed goal, never a through-wall fix.
bool circle(Game &g,int id,float distance) {
    auto &v=g.a[id];
    auto &b=g.bots[id];
    const int since=g.time-b.spent;
    if (since<24 || since>86 || distance<.25f || distance>attackReach[hollow(v)]*.84f ||
        b.target!=b.warnedWho) return false;
    const Vec line=(b.goal-v.pos)*(1.f/distance);
    if (since==24) {
        const Vec side{-line.z,line.x};
        const float cross=hollow(v)==Halo ? 3.8f : hollow(v)==Venin ? 2.9f : 1.7f;
        const float forward=clamp(distance-6,-1.6f,2.f);
        float score=-1;
        const float preferred=(id+b.shots)%2?1.f:-1.f;
        for (float sign:{preferred,-preferred}) {
            const Vec pos=v.pos+side*(sign*cross)+line*forward;
            if (!nav::horrorWalk(v.pos,pos,g.bits,nav::body(v)) || !clear(pos,b.goal,g.bits) ||
                g.smoke(pos,b.goal)) continue;
            float room=6;
            for (int j=clients;j<firstScav;j++) if (j!=id && g.a[j].hp>0 && g.a[j].faction==2)
                room=std::min(room,dist(pos,g.a[j].pos));
            if (room>score && room>1.2f) {
                score=room;
                b.orbit=pos;
                b.circling=true;
            }
        }
    }
    if (!b.circling) return false;
    const Vec next=b.orbit-v.pos;
    const float remaining=next.len();
    if (remaining<.12f || remaining>4.6f || !nav::horrorWalk(v.pos,b.orbit,g.bits,nav::body(v))) {
        b.circling=false;
        return false;
    }
    const Vec prior=v.pos;
    const float turn=std::remainder(std::atan2(line.x,-line.z)-v.yaw,2*pi);
    v.yaw+=clamp(turn,-7.f*tick,7.f*tick);
    g.walkNpc(id,next*(std::min(remaining,gaitTable[hollow(v)].listen*tick)/remaining));
    v.speed=dist(v.pos,prior)/tick;
    return true;
}
// Same ellipsoid as capsuleSmoke in scene.frag, clipped to the room
// height. A smoke capsule upstairs cannot blind the guard beneath it.
float span(const Ray &ray,Vec centre,float height,float radius,bool confined) {
    Vec line=ray.b-ray.a, off=centre-ray.a;
    const float rise=ray.h-ray.y;
    float scale=std::min(radius*.6f,1.54f);
    float dy=rise*scale,oy=(height-ray.y)*scale;
    float length2=line.x*line.x+line.z*line.z+dy*dy;
    if(length2<1e-6f)return 0;
    float mid=(off.x*line.x+off.z*line.z+oy*dy)/length2;
    float chord2=radius*radius-(off.x*off.x+off.z*off.z+oy*oy-mid*mid*length2);
    if (chord2<=0) return 0;
    float half=std::sqrt(chord2/length2);
    float lo=std::max(0.f,mid-half),hi=std::min(1.f,mid+half);
    if (confined && std::abs(rise)<.0001f) {
        if(std::abs(height-ray.y)>1.245f)return 0;
    } else if(confined) {
        float y0=(height-ray.y-1.245f)/rise,y1=(height-ray.y+1.245f)/rise;
        lo=std::max(lo,std::min(y0,y1));
        hi=std::min(hi,std::max(y0,y1));
    }
    return std::max(0.f,hi-lo)*std::sqrt(length2-dy*dy+rise*rise);
}
}
bool Game::smoke(const Ray &ray) const {
    for (auto &s:beacons) {
        if (s.kind!=FogCapsule || s.until<=time) continue;
        float r=hazeRadius*clamp(std::min(600-(s.until-time),s.until-time)/30.f,.08f,1.f);
        if (span(ray,s.pos,s.floor(bits)+1.245f,r,s.confined(bits))>.85f) return true;
    }
    return false;
}
void Game::disturb(int id,int duration,bool stuck) {
    auto &b=bots[id];
    b.standDown();
    b.underFire=0;
    a[id].lean=0;
    b.release=b.rushing=b.answerAt=b.pursuitUntil=0;
    b.door=-1;
    b.cd=std::max(.35f,b.cd);
    b.until=0;
    if (stuck) b.trapped=time+duration;
    else {
        b.dazed=time+duration;
        b.target=b.suspect=-1;
        b.recognition=0;
        b.searchUntil=time+duration+80;
    }
    emit(Sound::Dazed,id,a[id].pos,.81f);
}
bool Game::fieldItem(int id,Item item) {
    auto slot=std::find_if(beacons.begin(),beacons.end(),[&](const Beacon &s){return s.until<=time;});
    if (slot==beacons.end()) return fail(Problem::Limit);
    int steps=0,life=0;
    switch(item) {
    case FogCapsule: steps=8; life=600; break;
    case EchoLure: steps=53; life=480; break;
    case TanglePad: steps=5; life=2700; break;
    case FlareBulb: steps=15; life=42; break;
    default: return false;
    }
    *slot=placeBeacon(id,item,steps,life);
    Vec end=slot->pos;
    if (item==FlareBulb) {
        emit(Sound::Dazed,-1,end,1.1f);
        for (int i=clients;i<actors;++i) {
            if (a[i].hp<=0 || dist(a[i].pos,end)>9) continue;
            const auto ray=slot->to(a[i],bits,.34f);
            if(ray.loss(bits,true) || smoke(ray))continue;
            disturb(i,a[i].faction==2 ? 188 : 143,false);
        }
    } else if (item==FogCapsule) emit(Sound::FogHiss,-1,end,.99f);
    else if (item==EchoLure) {
        emit(Sound::LurePing,-1,end,1.05f);
        hear(end,24,-1,true);
    }
    return true;
}
void Game::releaseBolt(int id) {
    auto &v=a[id];
    auto &b=bots[id];
    const Hollow kind=hollow(v);
    const float y=v.floor(bits)+1.48f;
    auto launch=[&](Vec point) {
        auto slot=std::find_if(bolts.begin(),bolts.end(),[&](const Bolt &s){return !s.live(time);});
        if (slot==bolts.end()) return;
        Vec end=point;
        // Each fang was aimed at the same body height above its own
        // patch of street. Using the centre elevation sends one through
        // the kerb and the other overhead on a cross slope. Neither
        // position follows a target once the tell has started.
        float h=b.aimHeight;
        if(kind==Venin && b.fork.len()>.01f)
            h+=elevation(point,bits)-elevation(b.aim,bits);
        // Pass through the aim point, preserving its height on slopes.
        // Only a lob should burst at the mark.
        const Vec gap=point-v.pos;
        const float d=gap.len();
        if (kind!=Canker && d>.05f) {
            const float follow=kind==Venin?7.f:9.f;
            end=withinEdge(v.pos,gap*(1+std::min(1.5f,follow/d)),bits.district);
            const float t=d/std::max(d,dist(end,v.pos));
            h=y+(h-y-Bolt::arc(kind,t))/t;
        }
        const int duration=clamp(int(std::ceil(dist(v.pos,end)/(tick*boltSpeed[kind]))),9,150);
        *slot={v.pos,end,y,h,time,time+duration,0,int8_t(id),kind};
    };
    if (kind==Venin && b.fork.len()>.01f) {
        launch(withinEdge(b.aim,b.fork,bits.district));
        launch(withinEdge(b.aim,b.fork*-1.f,bits.district));
    } else launch(b.aim);
}
bool Game::hunt(int id) {
    auto &v=a[id];
    auto &b=bots[id];
    auto kind=hollow(v);
    if (b.rushing>time) {
        v.look|=1;
        const Vec next=v.pos+front(v.yaw)*rushStep;
        if (!nav::horrorWalk(v.pos,next,bits,nav::body(v).lifted(v.jump))) {
            emit(Sound::HollowHit,id,v.pos,.75f);
            b.rushing=0;
            b.cd=1.65f;
            v.speed=0;
            return true;
        }
        v.pos=next;
        v.speed=rushStep/tick;
        for (int n=0;n<actors;n++) {
            const auto &q=a[n];
            if (q.hp<=0 || q.faction==v.faction || dist(q.pos,v.pos)>1.36f ||
                q.deck>1.f || Ray{q.pos,v.pos,q.eye(bits),v.eye(bits)}.loss(bits,true)>0) continue;
            emit(Sound::HollowHit,id,v.pos,1.1f);
            damage(n,44,id,b.shots%2?Zone::Chest:Zone::Abdomen);
            b.rushing=0;
            v.speed=0;
            return true;
        }
        return true;
    }
    if (b.rushing) {
        b.rushing=0;
        v.speed=0;
        return true;
    }
    if (kind==Rasp && time-b.land<15) {
        v.speed=0;
        return true;
    }
    if (b.release) {
        v.speed=0;
        v.look|=4;
        // Freeze the intended point well before release. The projectile,
        // dash or puddle never follows a player who moved after the tell.
        if (time>=b.release) {
            b.release=0;
            ++b.shots;
            b.cd=kind==Rasp?1.4f:kind==Halo?2.31f:1.92f;
            b.spent=time;
            v.look&=~4;
            if (kind==Rasp) {
                // Commit through the lane. A miss leaves the Rasp facing
                // away, with a planted landing before it can turn again.
                b.rushing=time+1+int(std::ceil((dist(v.pos,b.aim)+4.5f)/rushStep));
                v.look|=1;
            } else {
                b.circling=false;
                releaseBolt(id);
            }
            creatureCue(id,12,.93f);
        }
        return true;
    }
    if (b.target<0) return false;
    const auto &enemy=a[b.target];
    if (enemy.hp<=0) return false;
    float distance=dist(v.pos,b.goal);
    if (distance>attackReach[kind]) return false;
    if (b.cd>0) {
        if (kind!=Rasp && circle(*this,id,distance)) return true;
        if (distance>(kind==Rasp?1.45f:7.f)) return false;
        v.speed=0;
        Vec to=b.goal-v.pos;
        if (to.len()>.05f && time-b.spent>13)
            v.yaw+=clamp(std::remainder(std::atan2(to.x,-to.z)-v.yaw,2*pi),-7.f*tick,7.f*tick);
        return true;
    }
    if (!sight(id,b.target) || overlappingTell(*this,id,b.target)) return false;
    v.speed=0;
    const BodyPoint mark=bodyPoint(enemy,Zone::Chest,time);
    Vec fork;
    const Vec aimPoint=aimAt(kind,v.pos,b.track,kind==Rasp || kind==Canker ? enemy.view() : mark.pos,fork,bits.district);
    Vec delta=aimPoint-v.pos;
    const float turn=std::remainder(std::atan2(delta.x,-delta.z)-v.yaw,2*pi);
    v.yaw+=clamp(turn,-9.4f*tick,9.4f*tick);
    if (std::abs(turn)>9.4f*tick) return true;
    if (b.target>=clients && distance<1.6f) {
        // A collision with a non-player rival should not produce an
        // overlapping pair suspended in the middle of a long wind-up.
        damage(b.target,16,id,Zone::Chest);
        emit(Sound::HollowHit,id,v.pos,.9f);
        b.cd=.95f;
        return true;
    }
    b.aim=aimPoint;
    b.fork=fork;
    b.warned=time;
    b.warnedWho=b.target;
    b.aimHeight=elevation(b.aim,bits)+(kind==Canker?.07f:mark.y);
    b.release=time+tellTicks[kind];
    v.look|=4;
    emit(Sound(int(Sound::RushTell)+kind),id,v.pos,1.29f);
    return true;
}

// A scrape family shares the same positional treatment as the claws.
// 0..3 contact, 4..7 challenge, 8..11 listen, 12..15 launch, 16 touchdown.
void Game::creatureCue(int id,int group,float volume) {
    emit(Sound::Scrape,id,a[id].pos,volume);
    events.back().tone=uint8_t(group+hollow(a[id]));
}

void Game::perform(int id,const Actor &prior) {
    auto &v=a[id];
    if(v.leap || prior.leap)return;
    auto &b=bots[id];
    const auto form=hollow(v);
    const bool bound=v.look&2;
    const bool charging=b.release>time;
    const bool pouncing=form==Rasp && b.rushing>time;
    const bool sighted=!bound && b.target>=0 && time-b.seen<=4;
    const bool searching=!bound && b.alert && time<b.searchUntil;
    if (sighted) v.look|=quarrySeen;
    else if (searching) v.look|=orienting;

    // Use only the last observation. The eyes don't track an unseen
    // player through a wall, or transfer to a spectator's camera.
    const Vec delta=(charging || pouncing?b.aim:b.goal)-v.pos;
    const bool look=charging || sighted || searching;
    const float side=look && delta.len()>.08f ?
        std::remainder(std::atan2(delta.x,-delta.z)-v.yaw,2*pi) : 0;
    const float pitch=sighted ?
        std::atan2(b.sightHeight-v.floor(bits)-1.48f-v.jump,delta.len()) :
        searching ? -.19f : 0;
    auto follow=[](int prev,float angle,float gain,int limit) {
        int goal=int(clamp(angle*gain,-127.f,127.f));
        return int8_t(prev+clamp(goal-prev,-limit,limit));
    };
    v.glance=follow(prior.glance,side,104,36);
    v.focusHeight=follow(prior.focusHeight,pitch,146,27);

    v.rhythm=uint8_t(id);
    v.gesture=0;
    const float travelled=dist(v.pos,prior.pos);
    if (pouncing) {
        // Spring off the hind pair. Short lunges stay low. Collision
        // still uses the real swept movement in hunt() on every tick.
        const int flight=std::max(1,b.rushing-b.spent-1);
        const float u=clamp(float(time-b.spent)/flight,0.f,1.f);
        v.jump=nav::safeRise(v,std::min(.64f,flight*.017f)*4*u*(1-u),bits);
        v.animate(Gesture::Strike,u);
    } else {
        v.jump=std::max(0.f,prior.jump-.116f);
        v.look&=~1;
    }
    // A body contact can interrupt the rush above the floor. Play one
    // landing per launch, after the remaining fall has actually finished.
    if (form==Rasp && !v.jump && b.spent>b.land &&
        (prior.jump>0 || ((prior.look&1) && !pouncing))) {
        b.land=time;
        creatureCue(id,16,.94f);
    }
    if (!bound && !(pouncing && v.jump>0)) {
        if (charging) {
            if (form==Venin && b.fork.len()>.01f) {
                v.look|=1;
                if (time==b.release-17) creatureCue(id,8,.9f);
            }
            v.animate(Gesture::Coil,1.f-float(b.release-time)/tellTicks[form]);
        }
        else if (time-b.land<15) v.animate(Gesture::Land,(time-b.land)/15.f);
        else if (form!=Rasp && time-b.spent<24) v.animate(Gesture::Strike,(time-b.spent)/24.f);
        else if (b.door>=0) {
            int left=b.doorAt-time;
            int knock=left>=79?155-left:79-left;
            if (knock<24) v.animate(Gesture::Ram,knock/24.f);
        } else if (time-b.challenge<challengeTicks) v.animate(Gesture::Challenge,float(time-b.challenge)/challengeTicks);
        else if (time-b.noticed<22) v.animate(Gesture::Listen,(time-b.noticed)/22.f);
        else if (!v.speed && !b.alert && time-b.forage<91)
            v.animate(Gesture::Forage,(time-b.forage)/91.f);
    }
    // Integrate actual distance, including collision and detours. Turning
    // in place can lift a foot but never starts a second contact timer.
    if (!bound && v.jump<=0 && !pouncing) {
        const float pivot=std::abs(std::remainder(v.yaw-prior.yaw,2*pi))*.54f;
        const float advance=std::max(travelled,pivot);
        const bool back=b.bound.backing && b.bound.ready==time+1;
        const float phase=b.gait+(back?-advance:advance)/gaitTable[form].stride;
        if (std::floor(phase*2)!=std::floor(b.gait*2) && time-b.land>9)
            emit(Sound::Scrape,id,v.pos,travelled<pivot ? .30f : b.investigating() ? .46f : b.alert ? .74f : .5f);
        b.gait=phase-std::floor(phase);
        v.stride=uint8_t(int(b.gait*64)&63);
    }
}

void Game::hazards() {
    for (auto &s:beacons) {
        int left=s.until-time;
        if (left<=0) continue;
        if (s.kind==EchoLure && left%96==0) {
            emit(Sound::LurePing,-1,s.pos,.99f);
            hear(s.pos,23,-1,true);
        } else if (s.kind==TanglePad) {
            for (int n=clients;n<actors;n++) {
                if (a[n].hp<=0 || dist(s.pos,a[n].pos)>1.1f ||
                    std::abs(s.floor(bits)-a[n].floor(bits))>.5f || !clear(s.pos,a[n].pos,bits)) continue;
                disturb(n,215,true);
                s.until=time;
                break;
            }
        }
    }
    for (auto &shot:bolts) {
        if (!shot.live(time)) continue;
        if (shot.impact) {
            if (shot.kind==Canker && (time-shot.impact)%15==0) {
                // The fresh splash gives time to get out. Standing in it
                // burns, even after the creature dies. A wall or a jump
                // clears the surface and multiple pools cannot stack ticks.
                for (int i=0;i<actors;i++) {
                    auto &q=a[i];
                    if (q.hp<=0 || q.faction==2 || q.deck+q.jump>.21f || dist(q.pos,shot.end)>=poolRadius ||
                        !clear(shot.end,q.pos,bits)) continue;
                    if (i<clients) p[i].slick=std::max<uint16_t>(p[i].slick,66);
                    if (time-shot.impact>=bilePulse && time>=bileDue[i]) {
                        bileDue[i]=time+bilePulse;
                        damage(i,5,shot.owner,(time/bilePulse)%2 ? Zone::LeftLeg : Zone::RightLeg,
                               Impact::Standard,Harm::Bile);
                    }
                }
            }
            continue;
        }
        Vec next=shot.pos(time);
        float h=shot.height(time);
        Ray path{shot.pos(time-1),next,shot.height(time-1),h};
        int target=-1;
        Zone contact=Zone::Auto;
        float fraction=1;
        for (int n=0;n<actors;n++) {
            const auto &v=a[n];
            if (v.hp<=0 || v.faction==2 || dist(v.pos,next)>2.1f) continue;
            Zone struck=bodyHit(v,path,bits,fraction,time);
            if (struck==Zone::Auto) continue;
            target=n;
            contact=struck;
        }
        const Vec velocity=(path.b-path.a)*(1/tick);
        const float vertical=(path.h-path.y)/tick;
        path.b=next=path.a+(path.b-path.a)*fraction;
        path.h=h=path.y+(h-path.y)*fraction;
        bool stop=path.loss(bits)>0 || !inDistrict(next,-.05f,bits.district);
        if (stop) target=-1;
        if (!stop && target<0 && time<shot.arrival) continue;
        shot.impact=time;
        shot.end=stop?path.a:next;
        shot.h=stop?path.y:h;
        emit(Sound::HollowHit,shot.owner,shot.end,.87f);
        // The flight can end partway through the frame. Use the incoming
        // velocity before clipping and only impart it on direct contact.
        FallImpulse impulse{};
        if (target>=0) {
            const float gain=shot.kind==Halo?.089f:shot.kind==Canker?.073f:.051f;
            impulse=FallImpulse::contact(velocity,vertical,std::hypot(velocity.len(),vertical)*gain,
                                        contact,next-a[target].pos,h-a[target].floor(bits));
        }
        if (shot.kind==Canker) {
            shot.h=elevation(shot.end,bits)+.035f;
            for (int n=0;n<actors;n++) {
                if (a[n].hp<=0 || a[n].faction==2 || (n!=target && a[n].deck>.45f) || dist(a[n].pos,shot.end)>poolRadius ||
                    !clear(shot.end,a[n].pos,bits)) continue;
                bileDue[n]=time+bilePulse;
                if (n<clients) p[n].slick=231;
                Vec d=shot.end-a[n].pos,side=right(a[n].yaw);
                Zone leg=d.x*side.x+d.z*side.z>0 ? Zone::RightLeg : Zone::LeftLeg;
                damage(n,28,shot.owner,n==target ? contact : leg,Impact::Standard,Harm::Bile,
                       HeadPart::Crown,n==target?impulse:FallImpulse{});
            }
        } else if (target>=0) {
            if (shot.kind==Venin) {
                if (target<clients && !p[target].diet.has(Benefit::Purge)) {
                    p[target].venom=3300;
                    emit(Sound::Poisoned,target,a[target].pos,.94f);
                }
                damage(target,19,shot.owner,contact,Impact::Standard,Harm::Venom,HeadPart::Crown,impulse);
            } else {
                if (target<clients) p[target].stam=std::max(0.f,p[target].stam-38);
                damage(target,47,shot.owner,contact,Impact::Standard,Harm::Energy,HeadPart::Crown,impulse);
            }
        }
    }
}
} // namespace dc
