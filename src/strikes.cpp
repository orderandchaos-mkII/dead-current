#include "game.hpp"

namespace dc {
namespace {
float dot(Vec a, Vec b) { return a.x * b.x + a.z * b.z; }
unsigned strokeSeed(int frame, int actor, int salt) {
    return (unsigned(frame) * 2654435761u) ^ (unsigned(actor+1) * 19349663u) ^ (1237u * unsigned(salt+1));
}
bool bounded(Vec v) {
    // A miss can end beyond a perimeter wall.
    constexpr int reach=mapSize::full ? mapSize::half+160 : 180;
    return std::abs(v.x)<reach && std::abs(v.z)<reach;
}
} // namespace

Zone region(const Actor &actor, Vec at, float y) {
    Vec p = at - actor.view();
    float across = dot(p, right(actor.yaw));
    bool left = across < 0;
    float h = actor.pose == 2 ? .58f + .78f * dot(p, front(actor.yaw))
                              : (y - actor.jump) / (actor.eye() - actor.jump + .23f);
    if (h > .82f && std::abs(across) < .205f) return Zone::Head;
    if (h < (actor.pose == 1 ? .32f : .46f)) return left ? Zone::LeftLeg : Zone::RightLeg;
    if (std::abs(across) > .225f) return left ? Zone::LeftArm : Zone::RightArm;
    return h > .6f ? Zone::Chest : Zone::Abdomen;
}
bool FallImpulse::valid() const {
    if (!active()) return !(x||y||z||dx||dz) && rise>=-256 && rise<=6*256;
    const int speed=x*x+y*y+z*z;
    return namedZone(int(zone)) && speed>0 && speed<=120*120 &&
           dx*dx+dz*dz<=125*125 && rise>=-64 && rise<=6*256;
}
FallImpulse FallImpulse::contact(Vec axis,float slope,float amount,Zone zone,Vec offset,float height) {
    const float length=std::hypot(axis.len(),slope);
    if (!(length>1.e-5f && amount>0 && std::isfinite(length+amount+offset.len()+height))) return {};
    // Only the fraction accepted by the solver is encoded. Keep room for
    // the body's own running speed. Never feed raw projectile travel into it.
    const float scale=std::min(amount,3.68f)*32/length;
    auto pack=[](float f){return int8_t(std::round(clamp(f,-124.f,124.f)));};
    FallImpulse result{pack(axis.x*scale),pack(slope*scale),pack(axis.z*scale),zone,
                       pack(offset.x*64),pack(offset.z*64),int16_t(std::round(clamp(height,-.25f,6.f)*256))};
    return result.valid() ? result : FallImpulse{};
}
bool Strike::valid() const {
    if (kind > Fx::Glass || owner < 0 || owner >= actors || index < -1 || index >= lootLimit ||
        !(lift>=0 && lift<=8) || (kind>Fx::Contact && lift!=0) ||
        frame < 0 || frame > limit || round < 0 || !bounded(from) || !bounded(to) ||
        !(std::abs(y) < 80 && std::abs(h) < 80 && std::abs(ny) <= 1 && normal.len() <= 1.001f))
        return false;
    if (kind == Fx::Surface && std::abs(dot(normal,normal) + ny*ny - 1) > .02f) return false;
    if (!impulse.valid() || strength>118 || (kind>Fx::Contact && strength)) return false;
    if (kind == Fx::Glass) return index>=0 && unsigned(index)<Glazing::capacity && !impulse.active();
    if (kind != Fx::Fall) return index == -1 && !impulse.active();
    if(body.fall.active() && (body.faction==2 || !body.fall.valid()))return false;
    return body.pose <= 2 && body.stride < 64 && body.faction <= scavFaction && dist(body.pos,to) < .9f &&
           std::abs(body.yaw) < 4096 && std::abs(body.lean) <= .31f && std::abs(body.pitch) < 2 &&
           body.deck>=0 && body.deck<=64 && body.jump >= 0 && body.jump <= 3 && body.speed >= 0 && body.speed < 30;
}

// Split only as far as the curvature requires. No per-tick projectile list,
// separate client simulation or random disagreement with a rewound pose.
Flight Game::sweep(int id,Ray line,PulseProfile profile,WorldState state,int target,
                   const History *rewind) const {
    Flight out;
    auto &s=out.trail;
    s.owner=int8_t(id);
    s.seed=strokeSeed(time,id,int(effects.size()));
    s.round=round;
    s.frame=time;
    s.kind=Fx::Flight;
    s.from=line.a;
    s.y=line.y;
    const Vec axis=line.b-line.a;
    const float fall=profile.drop(axis.len());
    // The maximum error between a segment and the curve is fall/(4*N*N).
    // Keep it under 4 mm for all legal profiles in both districts.
    const int steps=clamp(int(std::ceil(std::sqrt(fall/.016f))),1,40);
    const auto &d=world(state);
    const int start=target==AllTargets ? 0 : target;
    const int end=target==AllTargets ? actors : target==NoTarget ? start : start+1;
    Ray r{line.a,line.a,line.y,line.y};
    for (int i=1;i<=steps;i++) {
        const float t=float(i)/steps;
        r.a=r.b;
        r.y=r.h;
        r.b=line.a+axis*t;
        r.h=line.y+(line.h-line.y)*t-fall*t*t;
        float closest=1;
        int actor=-1;
        Zone part=Zone::Auto;
        for (int n=start;n<end;n++) {
            if (n==id || a[n].hp<=0) continue;
            const auto &q=rewind ? rewind->pose[n] : a[n];
            if (q.hp<=0 || (rewind && n<clients && rewind->life[n]!=user[n].runs)) continue;
            Zone zone=bodyHit(q,r,state,closest,rewind ? rewind->frame : time);
            if (zone!=Zone::Auto) {actor=n;part=zone;}
        }
        // Test the moving manifestation in the same historical pose and
        // respect nearer bodies and solids. No fake actor index escapes.
        const auto &voice=rewind ? rewind->choir : choir;
        const bool choirHit=target==AllTargets && choir.alive() && voice.alive() &&
                            voice.contact(r,state,closest,rewind ? rewind->frame : time);
        r.b=r.a+(r.b-r.a)*closest;
        r.h=r.y+(r.h-r.y)*closest;
        // A sheet can leave an entry mark and still allow a later contact.
        // Test only up to the nearest body, and accumulate sheet thickness
        // across segment boundaries without counting the overlap twice.
        float nearest=s.kind==Fx::Surface ? -1.f : 1.f;
        auto surface=[&](float u,Vec normal,float ny) {
            if (u<0 || u>nearest) return;
            nearest=u;
            s.normal=normal;
            s.ny=ny;
            s.kind=Fx::Surface;
            s.to=r.a+(r.b-r.a)*u;
            s.h=r.y+(r.h-r.y)*u;
        };
        auto hit=[&](const Block &block) {
            float lo,hi;
            if (!r.intersectWorld(block,state,lo,hi)) return;
            if (!block.penetrable()) out.loss=1;
            else out.loss=std::min(1.f,out.loss+(hi-lo)*std::hypot(dist(r.a,r.b),r.h-r.y)*1.42f);
            if (lo>nearest) return;
            Vec p=r.a+(r.b-r.a)*lo-Vec{block.x,block.z};
            float y=r.y+(r.h-r.y)*lo-block.y-elevation(block,state)-block.h*.5f;
            float dx=std::abs(std::abs(p.x)-block.w*.5f),dz=std::abs(std::abs(p.z)-block.d*.5f);
            if (std::abs(std::abs(y)-block.h*.5f)<std::min(dx,dz)) surface(lo,{},y>0?1.f:-1.f);
            else if (dx<dz) surface(lo,{p.x>0?1.f:-1.f,0},0);
            else surface(lo,{0,p.z>0?1.f:-1.f},0);
        };
        spatial(state).visitSolids(r.a,r.b,hit);
#ifdef DC_FULL_DISTRICTS
        if(state.liftTravel<44)hit(state.shutter());
#endif
        for (int k=0;k<int(d.barriers().size());k++)
            gateContact(state,k,d.barriers()[k],[&](const Block &leaf){ hit(leaf); return false; });
        const float terrain=r.terrainHit(state);
        if (terrain<1) {surface(terrain,{},1);out.loss=1;}
        if (r.y>=.028f && r.h<r.y && r.h<=.028f) {
            const float u=(r.y-.028f)/(r.y-r.h);
            if (room(r.a+(r.b-r.a)*u,state)>=0) {surface(u,{},1);out.loss=1;}
        }
        if (out.loss>=1) break;
        if (s.kind!=Fx::Surface) {
            s.to=r.b;
            s.h=r.h;
            if (actor>=0 || choirHit) s.kind=Fx::Contact;
        }
        if (choirHit) {
            out.song=true;
            out.distance=dist(line.a,r.b);
            break;
        }
        if (actor>=0) {
            out.target=actor;
            out.zone=part;
            const Actor &body=rewind?rewind->pose[actor]:a[actor];
            if(body.named())out.visitorScale=throughbornScale(body,part);
            else if (part==Zone::Head) out.part=headContact(body,r.b,r.h,state);
            out.distance=dist(line.a,r.b);
            // Follow the tangent at the actual contact. The trail can stop
            // earlier on glass and the shooter can move after a rewind.
            const float dy=(line.h-line.y)-2*fall*(i-1+closest)/steps;
            const float transfer=profile.transfer(out.distance)*(1-out.loss);
            out.impulse=FallImpulse::contact(axis,dy,transfer,part,r.b-body.pos,r.h-body.floor(state));
            break;
        }
    }
    const float range=dist(s.from,s.to);
    s.lift=profile.drop(range)*.25f;
    s.strength=uint8_t(std::round(clamp(profile.transfer(range)*32,0.f,118.f)));
    return out;
}

void Game::pulseDamage(int source,const Flight &hit,float power,Impact impact,Harm cause) {
    if (hit.song) {
        hurtChoir(source,power*(1-hit.loss));
        return;
    }
    if (hit.target<0 || hit.target>=actors || hit.loss>=1 || power<=0) return;
    // A weak direct head hit is critical to an unprotected runner. Stronger
    // rounds can empty the full head region, even before a second hit.
    // A grazing hit through a sheet still loses its energy first.
    if (hit.zone==Zone::Head) power=std::max(power,53.f+.23f*(power-14.f));
    damage(hit.target,power*(1-hit.loss),source,hit.zone,impact,cause,hit.part,hit.impulse,hit.visitorScale,source>=clients && hit.distance>6);
}

// Only a committed attack can break a pane. Aim prediction, laser sights
// and visibility probes also call sweep(), which must stay read-only.
bool Game::shatter(const Strike &trail,bool melee) {
#ifdef DC_FULL_DISTRICTS
    if(trail.kind>Fx::Contact)return false;
    const auto &panes=trial::layout(bits.district).panes;
    const Vec path=trail.to-trail.from;
    float nearest=2;
    Strike hit{};
    for(unsigned i=0;i<panes.size() && i<Glazing::capacity;++i) {
        const auto &w=panes[i];
        const Vec d=w.pos-trail.from;
        if(std::abs(d.x)>std::abs(path.x)+w.width*.5f ||
           std::abs(d.z)>std::abs(path.z)+w.width*.5f || glazing.broken(i))continue;
        const float speed=dot(path,w.normal);
        if(std::abs(speed)<1e-5f)continue;
        const float t=dot(d,w.normal)/speed;
        if(t<0 || t>1 || (melee && t>=nearest))continue;
        const float y=trail.height(t);
        const Vec p=trail.from+path*t;
        if(y<w.sill || y>w.sill+w.height || std::abs(dot(p-w.pos,w.axis()))>w.width*.5f)continue;
        hit.kind=Fx::Glass;
        hit.index=int16_t(i);
        hit.owner=trail.owner;
        hit.seed=strokeSeed(time,trail.owner,int(i));
        hit.round=round;
        hit.frame=time;
        hit.from=trail.from; hit.y=trail.y;
        hit.to=p; hit.h=y;
        nearest=t;
        if(!melee) {
            glazing.breakPane(i);
            effect(hit);
        }
    }
    if(nearest>1)return false;
    if(melee) {
        glazing.breakPane(unsigned(hit.index));
        effect(hit);
    }
    // One noise report even when a shot traverses opposite windows.
    hear(hit.to,21.f,trail.owner,false,Noise::Gear);
    return true;
#else
    (void)trail;(void)melee;
    return false;
#endif
}

void Game::trace(int id, Ray r, bool contact, WorldState state) {
    auto s=sweep(id,r,{},state,NoTarget).trail;
    if (contact && s.kind==Fx::Flight) s.kind=Fx::Contact;
    fireTrail(s);
}

void Game::spill(int who, int source, const Actor &before, Zone zone, int firstDrop, bool lethal, FallImpulse impulse) {
    Strike s{};
    s.owner = int8_t(who);
    s.round = round;
    s.frame = time;
    s.seed = strokeSeed(time, who, source);
    s.kind = lethal ? Fx::Fall : Fx::Blood;
    s.from = source==choirSource ? choir.pos : source==tideSource ? haunt.shell(time-haunt.breachAt) :
             who == source ? before.pos - front(before.yaw) : a[source].pos;
    // A hit on an outstretched wing or a moving lens bleeds from the
    // actual impact, not the actor's centre or a new animation frame.
    const bool strike=(before.named() || before.fall.active() || before.vault.active() || before.leap)
        && impulse.active() && impulse.valid();
    auto at=strike?BodyPoint{before.pos+impulse.offset(),impulse.height()}:bodyPoint(before,zone,time);
    s.to=lethal ? before.pos : at.pos;
    s.h=at.y;
    if (lethal) {
        s.body = before;
        if (impulse.active() && impulse.valid()) {
            s.impulse=impulse;
            s.h=impulse.height();
        }
        if (firstDrop < int(loot.size()) && firstDrop < lootLimit) {
            s.index = int16_t(firstDrop);
            loot[firstDrop].outfit = remains(before);
            loot[firstDrop].appearance=FallenLook::capture(before);
        }
    }
    effect(s);
}

void Game::npcAttack(int source, int victim, int amount, bool distant) {
    const Actor &one = a[source], &two = a[victim];
    const unsigned roll = strokeSeed(time / 10, source, victim);
    constexpr Zone zones[] = {Zone::LeftLeg,Zone::Chest,Zone::RightArm,Zone::Abdomen,
                              Zone::Head,Zone::RightLeg,Zone::LeftArm,Zone::Chest};
    Zone zone = zones[(roll >> 11) & 7];
    FallImpulse impulse{};
    if (!distant && (std::abs(one.floor(bits)-two.floor(bits))>1.8f ||
        Ray{one.view(),two.view(),one.eye(bits),two.eye(bits)}.loss(bits,true)))return;
    if (distant) {
        const Ray sight{one.view(),two.view(),one.eye(bits),two.eye(bits)};
        if (smoke(sight) || sight.loss(bits)>0) return;
        auto point=bodyPoint(two,zone,time);
        const Ray ray{one.view(),point.pos,one.eye(bits)-.12f,two.floor(bits)+point.y};
        // A visual surface strike must not also wound a hidden actor.
        // Use the same world geometry as the regular guard firing path.
        auto result=sweep(source,ray,{},bits,NoTarget);
        if (result.trail.kind==Fx::Flight) result.trail.kind=Fx::Contact;
        fireTrail(result.trail);
        if (result.loss>0) return;
        impulse=FallImpulse::contact(ray.b-ray.a,ray.h-ray.y,.067f*amount,zone,point.pos-two.pos,point.y);
    }
    damage(victim,float(amount),source,zone,one.faction==1 && distant ? Impact::Militia : Impact::Standard,
           distant && one.faction==1 ? chargeHarm(bots[source].issued.ammo()) :
           distant && one.faction==scavFaction ? Harm::Spark : Harm::Blow,HeadPart::Crown,impulse);
}
} // namespace dc
