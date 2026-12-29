#include "horror-space.hpp"

namespace dc {
namespace {
// The basement and upper floors occupy an isolated strip to the east of
// the street grid. Keep a miss on its own floor, including in a rewind.
Ray shotRay(Vec from,float eye,float yaw,float pitch,PulseProfile profile,int area) {
    const bool other=mapSize::remoteFloor(area,from.x);
    const Vec center=other?Vec{408,0}:Vec{};
    const Vec bounds=other?Vec{58,486}:Vec{mapSize::widthLimit(area)+2.35f,mapSize::depthLimit(area)+2.35f};
    auto end=[](float offset,float step,float bound) {
        return std::abs(step)<.0001f?1.e5f:(std::copysign(bound,step)-offset)/step;
    };
    pitch=clamp(pitch,-1.55f,1.55f);
    const float h=std::cos(pitch),rise=std::sin(pitch);
    const Vec axis=front(yaw)*h;
    // Cap drop at 25 m. This keeps sweep's chord error under 4 mm and
    // prevents low-energy rounds from overflowing the trail's lift field.
    float curvature=profile.arc>0 ? 5*profile.range/std::sqrt(profile.arc)/h : 1000.f;
    float reach=std::max(0.f,std::min({end(from.x-center.x,axis.x,bounds.x),
                                   end(from.z,axis.z,bounds.z), curvature,
                                   end(eye,rise,rise<0 ? 53.f:76.f)}));
    return {from,from+axis*reach,eye,eye+rise*reach};
}
uint32_t shotSeed(int frame,int id,uint32_t raid) {
    uint32_t v=(uint32_t(frame)*0x61c88647u)^((id+1)*0x9e3779b9u)^raid;
    v^=v>>16;
    v*=0x7feb352du;
    return v^(v>>15);
}
// Sample in the bore's tangent plane so that steep shots keep a circular
// pattern. Domain-separate both draws from pellet rotation and recoil.
Vec spreadAxis(float yaw,float pitch,float cone,int time,int id,uint32_t raid) {
    if(cone<=0)return {yaw,pitch};
    const float r=cone*std::sqrt(float(shotSeed(time,id,raid^0xd54683f5u)>>8)*0x1p-24f);
    const float a=float(shotSeed(time,id,raid^0x17fd9b41u)>>8)*(2*pi*0x1p-24f);
    const float x=r*std::cos(a),z=r*std::sin(a),c=std::cos(pitch),s=std::sin(pitch);
    const Vec v=front(yaw)*(c-z*s)+right(yaw)*x;
    return {std::atan2(v.x,-v.z),std::atan2(s+z*c,v.len())};
}
}
void Player::steady(const Actor &a,bool raised) {
    shoulder=kit().raise(shoulder,raised,tick);
    // Actual travel, including sprint braking. Landing and stopping leave
    // a short tail. No benefit from tapping ADS or walking into a wall.
    const float target=a.jump>0 || a.vault.active()?1.f:clamp(a.speed/6.f,0.f,1.f);
    unsettled=std::max(target,unsettled-6.f*tick);
    if(bloom>0 && shotAge>(Dispersion::hold+.5f)*tick) {
        // A rounding remainder on the final tick must not reseed the shot.
        bloom-=kit().dispersion().decay*tick;
        if(bloom<.00005f)bloom=0;
    }
}
float Player::spread(int pose) const {
    if(grip()==Grip::Fists)return 0;
    // Invert the presentation ease to recover elapsed raise time. A
    // stationary first shot reaches the sight at the advertised ADS time.
    const float t=shoulder>=.95f?1.f:-std::log(1.f-shoulder)/2.9957323f;
    const float aligned=t*t*(3-2*t);
    const float base=kit().dispersion().hip;
    const float move=unsettled*(.55f+unsettled);
    const float cone=base*((1-aligned)+move*(1-.78f*aligned))+bloom*(1-.55f*aligned);
    return .001f*cone*(pose==2?.57f:pose?.78f:1.f);
}
void Kick::fire(const Kit &kit,float ads,int pose,uint32_t sequence) {
    // Gun travel lags the muzzle flash by two simulation steps. Residual
    // rise matters on repeat fire. Stance and aim only modify the new kick.
    const float rise=kit.kickDegrees()*(pi/180)*(1-.24f*ads)*(pose==2?.56f:pose?.81f:1);
    const float side=(float(sequence&255)/127.5f-1)*.24f+.037f;
    Vec impulse={rise*side,rise};
    spring=spring+impulse;
    shift=shift+impulse*.22f;
}
void Game::shotgunImpact(const Flight &hit,Vec direction,float power) {
    const int target=hit.target;
    if(target<0 || a[target].hp<=0 || held(target) || a[target].fall.active())return;
    const float footing=a[target].faction==2?(a[target].named()?.22f:.54f):a[target].pose==2?.44f:1;
    // Horizontal only, per-victim and bounded even under simultaneous fire.
    const float push=footing*power*.073f/(1+hit.distance*.053f);
    auto &v=knock[target];
    v=v+direction*push;
    if(v.len()>7.8f)v=v*(7.8f/v.len());
}
void Game::displace() {
    for(int id=0;id<actors;++id) {
        auto &v=knock[id];
        if(!v.x && !v.z)continue;
        if(a[id].hp<=0 || held(id) || a[id].fall.active() || a[id].vault.active() || a[id].leap) {v={};continue;}
        Vec &p=a[id].pos;
        const Vec past=p;
        if(a[id].faction==2)nav::moveHorror(a[id],v*tick,bits);
        else move(p,v*tick,bits);
        // A blocked component stops at the wall. It must not build up
        // behind the door or throw the body when the door opens.
        if(p.x==past.x)v.x=0;
        if(p.z==past.z)v.z=0;
        v=v*knockDecay;
        if(v.len()<.08f)v={};
    }
}
void Game::scatter(int id,Vec start,float y,float yaw,float pitch,const Kit &kit,
                   WorldState state,const History *past,bool &hit) {
    constexpr int pellets=8;
    auto profile=kit.pulse();
    profile.power/=pellets;
    const float cone=kit.scatterRadius(1);
    const float twist=(shotSeed(time,id,raidSeed)&4095)*(2*pi/4096);
    const float c=std::cos(pitch),s=std::sin(pitch);
    const Vec dir=front(yaw),across=right(yaw);
    array<Flight,pellets> rays{};
    int closest=0;
    // Resolve all paths before applying the first wound. One pellet
    // killing an actor cannot expose the next actor to its siblings.
    for(int i=0;i<pellets;i++) {
        float r=cone*std::sqrt((i+.36f)/pellets),theta=twist+i*2.39996323f;
        float x=r*std::cos(theta),z=r*std::sin(theta);
        Vec v=dir*(c-z*s)+across*x;
        auto line=shotRay(start,y,std::atan2(v.x,-v.z),std::atan2(s+z*c,v.len()),profile,state.district);
        auto &f=rays[i];
        f=sweep(id,line,profile,state,AllTargets,past);
        // sweep uses the effect count for visual variation.
        fireTrail(f.trail);
        if(f.target>=0 || f.song) {hit=true;closest=i;}
    }
    flyby(id,rays[closest]);
    // Group same-zone contacts, respecting face vs helmet, penetration,
    // and focused weak spots. A stray pellet isn't a full round to the head.
    for(int i=0;i<pellets;++i) {
        auto &f=rays[i];
        if(f.target<0 && !f.song)continue;
        float power=0;
        for(int j=i;j<pellets;j++) {
            auto &g=rays[j];
            if(j!=i && (g.target!=f.target || g.song!=f.song || g.zone!=f.zone ||
                        g.part!=f.part || g.visitorScale!=f.visitorScale))continue;
            power+=profile.power*profile.retained(g.distance)*(1-g.loss);
            if(j!=i){g.target=-1;g.song=false;}
        }
        if(f.song) {hurtChoir(id,power);continue;}
        if(f.impulse.active())
            f.impulse=FallImpulse::contact(dir*c,s,power*.067f,f.zone,f.impulse.offset(),f.impulse.height());
        damage(f.target,power,id,f.zone,loadImpact(kit.ammo()),chargeHarm(kit.ammo()),
               f.part,f.impulse,f.visitorScale);
        shotgunImpact(f,dir,power*c);
    }
}
void Game::magazine(int id,Item frame,float duration,int amount) {
    emit(Sound::Mag,id,a[id].pos,1.f,std::round(duration*20));
    events.back().tone=uint8_t(frameIndex(frame));
    events.back().hit=uint8_t(amount);
    hear(a[id].pos,7.f,id,false,Noise::Gear);
}
void Game::handling(int id,Item frame,float before,float after,int count) {
    if(!isFrame(frame))return;
    auto cue=[&](float at,Handle action) {
        if(before>=at || after<at)return;
        emit(Sound::Handling,id,a[id].pos);
        events.back().tone=uint8_t(handlingTone(frame,action));
    };
    if (frame==Breaker) {
        for (int i=0;i<count;i++)
            cue(.16f+.70f*(i+.5f)/count,Handle::Feed);
        cue(.92f,Handle::Lock);
    } else if (frame==Toll) {
        cue(.19f,Handle::Hinge);
        cue(.58f,Handle::Feed);
        cue(.84f,Handle::Lock);
    } else {
        cue(.23f,Handle::Release);
        cue(.67f,Handle::Seat);
        cue(.84f,Handle::Rack);
    }
}
void Game::reloadNPCs() {
    for(int i=clients;i<actors;i++) {
        auto &b=bots[i];
        const auto &actor=a[i];
        if(!b.firedRounds || actor.hp<=0 || actor.faction==2 || held(i))continue;
        const auto &kit=i<firstScav ? b.issued : scavs[i-firstScav].gear.arms[scavs[i-firstScav].gear.active];
        if (!isFrame(kit.frame) || b.firedRounds<kit.fullShots())continue;
        const float duration=kit.reloadSeconds(kit.capacity());
        if(b.magAt<0) {
            if(b.cd>0 || b.dazed>time)continue;
            b.magAt=time;
            if ((b.target>=0 || time-b.seen<105) && !coverReload(i,int(duration*60)))
                bark(i,dialogue::Bark::Reload);
            magazine(i,kit.frame,duration,kit.capacity());
        } else {
            const float span=60.f*duration;
            const float elapsed=time-b.magAt;
            handling(i,kit.frame,(elapsed-1)/span,elapsed/span,kit.capacity());
            if(elapsed>=span) {b.firedRounds=0;b.magAt=-1;}
        }
    }
}
void Game::pulse(int id) {
    auto &b=p[id];
    auto &shooter=a[id];
    const auto &kit=b.kit();
    if(switchboard.carried(id,time) || b.cd>0 || b.reload>0 || b.holstered ||
       shooter.heave || shooter.swing.frame || shooter.vault.active() || !isFrame(kit.frame))return;
    if(!b.gear.arms[b.gear.active].drawShot())return;
    b.cd=kit.cycleTicks()*tick;
    b.shotAge=0;
    const Vec angle=shooterAngles(b,time,shooter.pose);
    const auto [yaw,pitch]=spreadAxis(shooter.yaw+angle.x,input[id].pitch+angle.z,
                                      b.spread(shooter.pose),time,id,raidSeed);
    const Vec start=shooter.view();
    const float y=shooter.eye(bits);
    // An authoritative, bounded window. All fragments use the same frame.
    const int back=clamp(rewindTicks[id],0,9),when=time-back;
    const auto &past=history[std::max(0,when)%history.size()];
    const History *rewind=back && when>=0 && past.frame==when && past.life[id]==user[id].runs ? &past:nullptr;
    const auto state=rewind?past.bits:bits;
    bool hit=false;
    if(scatterLoad(kit.ammo()))scatter(id,start,y,yaw,pitch,kit,state,rewind,hit);
    else {
        auto profile=kit.pulse();
        auto result=sweep(id,shotRay(start,y,yaw,pitch,profile,state.district),profile,state,AllTargets,rewind);
        hit=result.target>=0 || result.song;
        flyby(id,result);
        if(hit) {
            float power=profile.power*profile.retained(result.distance);
            pulseDamage(id,result,power,loadImpact(kit.ammo()),chargeHarm(kit.ammo()));
            if(isShotgun(kit.frame))
                shotgunImpact(result,front(yaw),power*(1-result.loss)*std::max(0.f,std::cos(pitch)));
        }
        fireTrail(result.trail);
    }
    b.bloom=std::min(24.f,b.bloom+kit.dispersion().impulse);
    b.kick.fire(kit,b.shoulder,shooter.pose,shotSeed(time,id,raidSeed));
    emit(Sound::Pulse,id,shooter.pos,kit.reportGain(),shooter.pose,hit);
    reportShot(id,kit);
}
} // namespace dc
