#include "orders.hpp"
#include "navigation.hpp"

namespace dc {
using namespace orders;
namespace {
float dot(Vec a,Vec b) { return a.x*b.x+a.z*b.z; }
Vec normal(Vec a) {return a*(1.f/std::max(.01f,a.len()));}

struct Option {
    Vec dest{},edge{};
    float value=-1e5f;
    bool low=false;
};

// Sample short, walkable spokes only at decision time. A shelter must stop
// both a head and a torso trace near the actor. A hedge, a sheet, or a
// distant wall across the street is not enough. An adjacent opening must
// expose an actual view back to the last sighting.
struct Choices {
    Game &g;
    int id;
    const Actor &v;
    Bot &b;
    Vec ahead,side;
    bool rival;
    float range,eye,gap;
    Option cover,move;
    Choices(Game &game,int i):g(game),id(i),v(g.a[id]),b(g.bots[id]),
        ahead(normal(b.goal-v.pos)),side{-ahead.z,ahead.x},rival(v.faction==scavFaction),
        range(dist(b.goal,v.pos)),eye(b.sightHeight>0?b.sightHeight:elevation(b.goal,g.bits)+1.55f),
        gap(std::min(10.75f,g.nestDistance(v.pos))) {
        if(range<.1f){ahead=front(v.yaw);side=right(v.yaw);}
    }

    float space(Vec point) const {
        float room=5.f;
        for (int i=clients;i<actors;++i) {
            if (i==id || g.a[i].hp<=0 || !v.allied(g.a[i])) continue;
            const auto &m=g.bots[i];
            room=std::min(room,dist(point,g.a[i].pos));
            if (!m.approach.empty()) room=std::min(room,dist(point,m.approach.back()));
            if (m.usingCover()) room=std::min(room,dist(point,m.shelter));
        }
        return room;
    }
    bool screened(Vec p,float height) const {
        const float reach=dist(p,b.goal);
        if (reach<1.f) return false;
        const float y=elevation(p,g.bits)+height;
        auto covered=[&](Vec from) {
            const Ray view{from,b.goal,y,eye};
            bool safe=false;
            spatial(g.bits).visitSolids(from,from+normal(b.goal-from)*std::min(4.2f,reach),[&](const Block &r) {
                if (safe || r.y || !r.masonry() || r.h<1) return;
                float near,far;
                safe=view.intersectWorld(r,g.bits,near,far) && near*reach<4.2f;
            });
            return safe;
        };
        if(!covered(p))return false;
        // A masonry pier may be split into two jambs or thin collision
        // slices. Check the silhouette against their union. This also
        // rules out a single post that only covers the centre ray.
        Vec across=normal(b.goal-p);
        Vec shoulder=Vec{-across.z,across.x}*.225f;
        return covered(p+shoulder) && covered(p-shoulder);
    }
    bool view(Vec p) const {
        return !Ray{p,b.goal,elevation(p,g.bits)+1.6f,eye}.loss(g.bits);
    }
    // Use the actual surface height. Standing up behind a waist-high barrier
    // and taking a step past a corner are different actions.
    void shelter(Vec p,Vec step,float travel,float utility) {
        if (utility<cover.value || (g.time<b.avoidUntil && dist(b.avoided,p)<1.65f)) return;
        if (!screened(p,1.24f) || !screened(p,.79f)) return;
        bool low=!screened(p,1.77f);
        if (low && view(p)) {cover={p,p,utility,true};return;}
        if (!screened(p,1.61f)) return;
        for (float back=.55f;back<travel+.36f && back<2.01f;back+=.34f) {
            Vec edge=p-step*std::min(back,travel);
            if (space(edge)<.86f || !view(edge)) continue;
            cover={p,edge,utility,false};
            return;
        }
    }
    void scan(Duty job,bool seek,bool urgent,unsigned roll) {
        const float sign=roll&1 ? 1.f:-1.f;
        const float limit=job==Duty::Rush ? std::min(8.35f,range-2.4f) :
                          job==Duty::Close ? 5.3f : 4.65f;
        const bool mobile=job==Duty::Rush || job==Duty::Close;
        // Visit the preferred side first. Short steps let a cornered guard
        // reverse out through the narrow part of a doorway.
        for (int i=0;i<16;i++) {
            const float angle=i*pi/8.f;
            const Vec step=ahead*std::cos(angle)+side*(sign*std::sin(angle));
            float progress=dot(step,ahead),cross=dot(step,side);
            float desire=job==Duty::Retreat ? -.91f*progress+.52f*std::abs(cross) :
                         job==Duty::Rush ? progress+.22f*std::abs(cross) :
                         job==Duty::Close ? .78f*progress+.68f*std::abs(cross) :
                         std::abs(cross)-.27f*std::abs(progress);
            desire+=.15f*cross*sign;
            if (!seek && desire<-.01f && move.value>0) continue;
            float last=0;
            for (float reach:{.65f,1.15f,1.85f,2.65f,3.55f,4.6f,5.3f,6.7f,8.3f}) {
                if (reach>limit) break;
                bool stop=false;
                for (float at=last+.18f;at<reach+.18f;at+=.18f)
                    if (blocked(v.pos+step*std::min(at,reach),g.bits,.38f)){stop=true;break;}
                if (stop) break;
                last=reach;
                const Vec p=v.pos+step*reach;
                if (g.nestDistance(p)+.01f<gap || (range>1.8f && dist(p,b.goal)<1.8f)) break;
                if (!rival && b.post>=0 && dist(p,b.station)>std::max(22.f,dist(v.pos,b.station)) &&
                    !b.responding(g.time) && job!=Duty::Retreat) break;
                const float spaceLeft=space(p);
                if(spaceLeft<.79f)break;
                const float spacing=.47f*spaceLeft;
                if (seek && reach<5) {
                    float value=spacing-(urgent?1.32f:.70f)*reach-.44f*progress+.36f*cross*sign;
                    shelter(p,step,reach,value);
                }
                float cost=std::abs(reach-(mobile?limit:urgent?3.65f:2.8f));
                float value=desire*3.f+spacing-.82f*cost+.14f*reach;
                if (value<move.value || (!urgent && !view(p)))continue;
                move={p,{},value,false};
            }
        }
    }
};

void plan(Game &g,int id) {
    Actor &v=g.a[id];
    auto &b=g.bots[id];
    const unsigned roll=decision(g.raidSeed,id,++b.choices);
    const bool watch=v.faction==1;
    const bool beast=b.target>=clients && g.a[b.target].faction==2;
    const bool hit=g.time<b.rattled;
    // Rivals commit to a crossing. A near miss alone makes them change
    // angle, rather than surrendering the whole street.
    const bool urgent=(watch && (g.time<b.underFire || hit)) || v.hp<28 || beast ||
                      (!watch && (b.target<0 || (hit && v.hp<43)));
    const float distance=dist(v.pos,b.goal);
    const auto style=decision(g.raidSeed,id,0);
    bool rushing=false, support=false;
    for(int i=clients;i<firstScav && watch;i++) {
        const Bot &m=g.bots[i];
        if(i==id || g.a[i].hp<=0 || g.a[i].faction!=1 || dist(g.a[i].pos,v.pos)>21 ||
           (m.post!=b.post && dist(m.goal,b.goal)>5)) continue;
        rushing|=m.order==Duty::Rush && m.planAt>g.time;
        support|=m.order==Duty::Hold || m.order==Duty::Peek;
    }
    const bool held=b.order==Duty::Hold;
    const bool defensive=watch && (b.sentry || style%5==0);
    const int choice=int((roll>>2)%100);
    bool wait=!urgent && !held && !support && choice<(defensive?26:watch?10:5);
    bool rush=!urgent && !rushing && !b.sentry && distance>7 && distance<27 && g.time>=b.chargeAt &&
               choice>=(defensive?96:watch?81:75);
    Duty job=urgent || distance<4.1f ? Duty::Retreat : rush ? Duty::Rush :
             choice>=(defensive?68:watch?48:35) && distance>7 ? Duty::Close : Duty::Cross;
    bool seek=urgent || (!rush && ((roll>>12)%100 < (defensive?83u:watch?47u:hit?42u:19u)));
    b.standDown();
    b.order=Duty::Hold;
    b.planAt=g.time+14+int((roll>>9)%22);
    if (wait) return;
    Choices options(g,id);
    options.scan(job,seek,urgent,roll);
    if(options.cover.value>-1e4f) {
        const auto &p=options.cover;
        b.shelter=p.dest;b.edge=p.edge;b.lowCover=p.low;
        b.shoulder=p.low?0:clamp(dot(normal(p.edge-p.dest),options.side)*.275f,-.245f,.245f);
        b.approach.push_back(p.dest);
        b.order=Duty::TakeCover;
    } else if (options.move.value>-1e4f) {
        Vec dest=options.move.dest;
        float progress=dot(dest-v.pos,options.ahead);
        if (job==Duty::Rush && progress<3.2f) job=Duty::Cross;
        if (job==Duty::Rush) b.chargeAt=g.time+294;
        b.order=job;
        b.approach.push_back(dest);
    } else {
        // No room to move. Lower the silhouette and retry promptly.
        b.planAt=g.time+10;
        v.pose=1;
        return;
    }
    b.planAt=g.time+36+int(dist(v.pos,b.approach.back())*29/std::max(.35f,b.injury.pace()));
}
} // namespace

// The same hard-cover and peek tests used in a firefight also work when
// watching an approximate sound. No visible target means no return fire.
void Game::watchFromCover(int id) {
    auto &b=bots[id];
    b.sightHeight=elevation(b.goal,bits)+1.55f;
    Choices options(*this,id);
    options.scan(Duty::Retreat,true,true,decision(raidSeed,id,time));
    if (options.cover.value<=-1e4f) return;
    const auto &p=options.cover;
    b.shelter=p.dest;
    b.edge=p.edge;
    b.lowCover=p.low;
    b.shoulder=p.low?0:clamp(dot(normal(p.edge-p.dest),options.side)*.275f,-.245f,.245f);
    b.approach.push_back(p.dest);
    b.order=Duty::TakeCover;
    b.planAt=time+36+int(dist(a[id].pos,p.dest)*29/std::max(.35f,b.injury.pace()));
}

// A near pass is a direction to react to, never a sighting. A second impact
// can invalidate a peek. Repeated hits cannot restart a retreat every tick.
void Game::react(int id,Vec origin,bool hit) {
    auto &v=a[id];auto &b=bots[id];
    if (b.fleeing() || b.dazed>time || b.trapped>time || b.distracted>time || time<b.breakAt) return;
    b.underFire=time+(hit?52:33);
    if (b.assignment!=Directive::None) {
        b.leader=-1;
        b.assignment=Directive::None;
    }
    b.breakAt=time+(hit?11:19);
    if (b.target<0) {
        if (time-b.seen>32) {
            const Vec back=origin-v.pos;
            const float distance=std::min(14.f,back.len());
            const Vec mark=v.pos+normal(back)*distance;
            respond(id,mark,218);
            b.sightHeight=elevation(mark,bits)+1.38f;
        }
        b.response=Bot::Response::None;
        b.alert=true;
        b.searchUntil=std::max(b.searchUntil,time+201);
    }
    if (b.order==Duty::TakeCover || (b.order==Duty::Retreat && !b.approach.empty()))return;
    if (!hit && !b.approach.empty() && b.order!=Duty::Peek)return;
    if (b.usingCover()) {
        b.avoided=b.shelter;
        b.avoidUntil=time+225;
    }
    b.standDown();
    b.until=0;
}

void Game::flyby(int source,const Flight &shot) {
    const auto &s=shot.trail;
    Vec axis=s.to-s.from;
    const float length2=dot(axis,axis);
    if (length2<.01f) return;
    for (int id=clients;id<actors;id++) {
        auto &v=a[id];
        if (v.hp<=0 || id==shot.target || v.faction==2 || v.allied(a[source]) ||
            held(id) || bots[id].breakAt>time) continue;
        const float t=clamp(dot(v.view()-s.from,axis)/length2,0.f,1.f);
        const Vec p=s.from+axis*t;
        Vec delta=v.view()-p;
        if (dot(delta,delta)>1.46f) continue;
        const float y=s.height(t);
        if (y>v.eye(bits)+.84f || y<v.floor(bits)-.08f)continue;
        // A strike on the other side of a wall only produces ordinary sound.
        if (Ray{p-axis*(.015f/std::sqrt(length2)),v.view(),y,v.eye(bits)}.loss(bits)>0)continue;
        const bool pinned=v.faction==1 && bots[id].usingCover() && time<bots[id].underFire;
        react(id,s.from,false);
        if ((source+id+raidSeed)%3==0 || pinned)bark(id,pinned ? dialogue::Bark::Pinned : dialogue::Bark::Incoming);
    }
}

bool Game::fight(int id) {
    auto &b=bots[id];auto &v=a[id];
    const bool rival=v.faction==scavFaction;
    const bool seen=b.target>=0;
    if (!seen && !b.usingCover() && time>=b.underFire) return false;
    const unsigned roll=decision(raidSeed,id,b.choices);
    face(v,b.goal,rival?8.35f:7.9f);
    v.braced=true;
    if (b.sightHeight!=0) v.pitch=clamp(std::atan2(b.sightHeight-v.eye(bits),
                                           std::max(1.f,dist(v.pos,b.goal))),-.6f,.6f);
    v.duck=clamp(v.duck+(b.order==Duty::Hide?.145f:-.13f),0.f,1.f);
    v.speed=0;
    v.pose=0;
    v.lean=0;
    if (b.order==Duty::Hide) {
        // A new contact that can see around the cover invalidates the hide.
        if (time<b.planAt && (!seen || v.duck<.99f || !sight(id,b.target))) {
            v.pose=1;
            return true;
        }
        if (seen) {
            b.avoided=b.shelter;
            b.avoidUntil=time+161;
            b.standDown();
        } else {
            b.order=Duty::Peek;
            b.planAt=time+82;
            b.exposeUntil=0;
            if(!b.lowCover)b.approach.push_back(b.edge);
        }
    }
    if (b.order==Duty::Peek && b.exposeUntil && time>=b.exposeUntil) {
        b.avoided=b.shelter;
        b.avoidUntil=time+121;
        b.standDown();
    }
    if (b.order==Duty::None || time>=b.planAt) {
        if (!seen && time>=b.underFire) {
            b.standDown();
            v.braced=false;
            return false;
        }
        plan(*this,id);
    }
    if (b.order==Duty::Hold && time<b.underFire) v.pose=1;
    if(seen && (b.order==Duty::Rush || (b.order==Duty::Close && time>=b.underFire)) &&
       nav::shortcut(*this,id,b.approach,b.goal,b.order==Duty::Rush?(rival?5.62f:5.12f):rival?3.56f:2.93f,
                     nav::Intent::Attack))return true;
    if (!b.approach.empty()) {
        const Vec dest=b.approach.back(),old=v.pos;
        const float pace=b.order==Duty::Rush ? (rival?5.62f:5.12f) :
                         b.order==Duty::TakeCover || b.order==Duty::Retreat ? (rival?4.88f:4.15f) :
                         b.order==Duty::Peek ? 2.54f : rival?3.56f:2.93f;
        const Vec delta=dest-old;
        walkNpc(id,normal(delta)*std::min(delta.len(),pace*tick));
        const float travel=dist(old,v.pos);
        v.speed=travel/tick;
        if (!v.limp) {
            // Advance the feet by distance, including a slower cross-step.
            const float cycle=pace>4.9f?2.31f:pace>4?1.85f:1.53f;
            b.gait=std::fmod(b.gait+travel/cycle,1.f);
            v.stride=uint8_t(int(64*b.gait)&63);
        }
        b.walk+=travel;
        if(b.walk>(pace>4?.98f:1.12f)){
            b.walk=0;
            const float weight=rival ? scavs[id-firstScav].gear.weight() : 14;
            emit(Sound::Step,id,v.pos,pace>4?1.f:.81f,weight);
        }
        if(dist(v.pos,dest)<.055f) {
            b.approach.clear();
            if(b.order==Duty::TakeCover){
                b.order=Duty::Hide;
                b.planAt=time+(rival?14:21)+int(roll%24);
                // Don't retain a lock while stepping behind hard cover.
                v.pose=1;
                if (seen && !sight(id,b.target)) {
                    b.target=-1;
                    b.recognition=0;
                    b.shots=0;
                }
                return true;
            }
            b.planAt=time+10+int(roll%16);
        } else if (travel<.0001f) {
            b.standDown();
            v.pose=1;
            return true;
        }
    }
    if (b.order==Duty::Peek && b.approach.empty()) {
        if (!b.exposeUntil) {
            b.exposeUntil=time+(rival?25:32)+int(roll%25);
            b.planAt=b.exposeUntil;
        }
        const float tilt=b.shoulder*clamp((time+int(roll%25)+(rival?26:33)-b.exposeUntil)/9.f,0.f,1.f);
        if (!blocked(v.pos+right(v.yaw)*tilt,bits,.11f)) v.lean=tilt;
    }
    if (seen && b.target>=0) fireGuard(id,b.target,rival?17:14);
    return true;
}
} // namespace dc
