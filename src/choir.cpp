#include "game.hpp"
#include "navigation.hpp"
#include "choir-pose.hpp"
#include "district-fog.hpp"

namespace dc {
namespace {
using C=Choir;
using H=Haunting;

Vec unit(Vec v,Vec fallback={0,1}) {
    return v.len()>.001f ? v*(1/v.len()) : fallback;
}
int16_t yaw(Vec d) {
    return int16_t(std::round(std::atan2(d.x,d.z)*10000));
}
void enter(Game &g,C::Stage stage) {
    g.choir.enter(stage,g.time);
}
void call(Game &g,int take,int key,float volume,int singer=0) {
    auto &c=g.choir;
    const Vec mouth=c.pos+c.side()*(singer*.42f);
    // A side mouth cannot be heard on the other side of a wall.
    g.emit(Sound::Choir,-1,clear(c.pos,mouth,g.bits)?mouth:c.pos,volume,float(key));
    g.events.back().take=uint8_t(take);
    c.solo=int8_t(singer);
    c.callAt=g.time;
}
void sob(Game &g,int take,float gain) {
    const float sign=(g.time/7)%2 ? -.34f : .36f;
    g.emit(Sound::Choir,-1,g.choir.pos+g.choir.side()*sign,gain,15);
    g.events.back().tone=1;
    g.events.back().take=uint8_t(take);
}
void gather(Game &g,bool first) {
    auto &c=g.choir;
    for(int j=clients;j<actors;++j) {
        auto &v=g.a[j];
        if(v.faction!=2 || v.hp<=0)continue;
        auto &bot=g.bots[j];
        // Send the source of the call. No tracking information about the
        // person who touched the curse travels to another creature.
        g.respond(j,c.pos,1440);
        if(first) {
            bot.answerAt=g.time+13+(j*17+g.raidSeed)%47;
            bot.interval=22+(j%4)*4;
        }
    }
    g.pursuit.callAt=g.time+144;
}
bool sees(const Game &g,int id,float range) {
    if(id<0 || id>=actors || g.held(id))return false;
    const auto &v=g.a[id];
    const auto p=g.choir.pos;
    if(v.hp<=0 || v.faction==2 || dist(p,v.pos)>range)return false;
    const float y=elevation(p,g.bits)+2.12f, end=v.eye(g.bits);
    const Ray ray{p,v.view(),y,end};
    return fog::sight(g.bits,g.time,p,v.view(),y,end)>0 && !g.smoke(ray) && !ray.loss(g.bits,true);
}
void look(Game &g) {
    auto &h=g.pursuit;
    auto &c=g.choir;
    if(g.time>=h.scanAt) {
        h.scanAt=g.time+4;
        h.visible=sees(g,h.quarry,36.f);
        if(!h.visible) {
            // Check the last sighting for a second before abandoning it
            // for a bystander. A lost trail doesn't follow through walls.
            float best=g.time-h.seen<63 ? 3.7f : 16.f;
            for(int j=0;j<actors;++j) if(sees(g,j,best)) {
                h.quarry=j;
                h.visible=true;
                best=dist(c.pos,g.a[j].pos);
            }
        }
        if(h.visible) {
            h.seen=g.time;
            h.goal=g.a[h.quarry].pos;
        }
    }
    const Vec delta=h.goal-c.pos;
    if(delta.len()>.08f) {
        const float target=std::atan2(delta.x,delta.z);
        const float turn=clamp(std::remainder(target-c.yaw(),2*pi),-.102f,.102f);
        c.bearing=int16_t(10000*std::remainder(c.yaw()+turn,2*pi));
    }
    auto &gaze=g.haunt.voices;
    gaze.attention=uint8_t(clamp(int(gaze.attention)+(h.visible?18:-5),0,255));
    gaze.tilt=int8_t(clamp(-100.f*std::atan2(2.f,std::max(1.f,delta.len())),-68.f,0.f));
    gaze.bearing=int16_t(clamp(std::remainder(std::atan2(delta.x,delta.z)-c.yaw(),2*pi),-.72f,.72f)*10000);
}
// A closed gate buys time. Only batter a gate that actually interrupts
// the short route to a recent sighting. Never query the hidden runner.
bool atGate(Game &g) {
    auto &h=g.pursuit;
    auto &c=g.choir;
    int door=-1;
    const auto &doors=world(g.bits).doors;
    if(c.stage==C::Hunt && !h.visible) {
        for(int i=0;i<int(doors.size());++i) {
            const auto &leaf=doors[i];
            if(open(g.bits,i) || g.bits.remaining(i) || dist(c.pos,leaf)>2.32f ||
               (h.goal.z-leaf.z)*(c.pos.z-leaf.z)>=0)continue;
            auto openGate=g.bits;
            openGate.doors|=uint16_t(1u<<i);
            if(!nav::walkable(c.pos,h.goal,openGate) || nav::walkable(c.pos,h.goal,g.bits))continue;
            door=i;
            break;
        }
    }
    if(h.door!=door) {
        h.door=door;
        h.pathAt=0;
        if(door>=0) {
            h.batterUntil=g.time+144;
            g.emit(Sound::DoorBatter,-1,doors[door],1.f);
        }
    }
    if(door<0)return false;
    if(h.batterUntil-g.time==66)g.emit(Sound::DoorBatter,-1,doors[door],1.14f);
    if(g.time>=h.batterUntil) {
        g.shiftDoor(door,-1,1.1f);
        h.door=-1;
        h.pathAt=h.scanAt=0;
    }
    return true;
}
void pursue(Game &g) {
    auto &c=g.choir;
    auto &h=g.pursuit;
    const float distance=dist(h.goal,c.pos);
    if(distance<(h.visible?1.32f:.18f))return;
    if((c.stage==C::Hunt || g.time<h.interestUntil) && nav::crossBarrier(g,choirSource))return;
    if(g.time>=h.pathAt) {
        h.pathAt=g.time+17;
        h.path.clear();
        if(!nav::horrorWalk(c.pos,h.goal,g.bits,nav::choirBody))
            nav::approach(c.pos,h.goal,g.bits,nav::choirBody,h.path);
    }
    nav::nextCorner(c.pos,g.bits,nav::choirBody,h.path);
    const Vec delta=(h.path.empty()?h.goal:h.path.back())-c.pos;
    const Vec prev=c.pos;
    float speed=h.visible?5.31f+(7-c.mouths())*.11f:3.85f;
    if(c.stage==C::Roam)speed=g.time<h.interestUntil ? 3.65f : 1.74f;
    if(c.stage==C::Rising)speed=3.45f;
    const Vec next=c.pos+unit(delta)*std::min(delta.len(),speed*tick);
    if(nav::horrorWalk(c.pos,next,g.bits,nav::choirBody))c.pos=next;
    const float travel=dist(prev,c.pos);
    h.bound.step(g.time,travel);
    c.gait=uint16_t(c.gait+int(travel*24966));
    c.pace=uint8_t(std::min(255.f,std::round(c.pace*.75f+travel*762)));
}
void song(Game &g) {
    auto &c=g.choir;
    auto &h=g.pursuit;
    if(g.time<h.singAt)return;
    // Onslaught. Breaths overlap, pitches pass across one another. The
    // first two calls wait in the distance. Only the attack gets a downbeat.
    constexpr int gaps[]{34,44,33,37,26,38,31,44,34,34,32,32,29,39};
    constexpr int takes[]{2,1,1,2,3,1,2,1,2,1,2,1,2,1};
    constexpr int order[]{0,-2,1,-3,2,-1,3};
    const int n=h.phrase++%int(std::size(gaps));
    int mouth=order[n%7];
    if(!c.singing(mouth))mouth=0;
    const bool gripping=c.stage==C::Hold;
    call(g,gripping?2:takes[n],n,(gripping?1.31f:1.18f)*(.59f+.41f*c.mouths()/7.f),mouth);
    h.singAt=g.time+gaps[n];
    if(n%3==1)sob(g,n%2?2:3,.93f);
    if(!gripping && g.time>=h.pulseAt && (!c.waveAt || g.time-c.waveAt>=60)) {
        c.waveAt=g.time;
        c.origin=c.pos;
        h.struck.reset();
    }
    if(g.time>=h.callAt)gather(g,false);
}
void frontHit(Game &g) {
    auto &c=g.choir;
    auto &h=g.pursuit;
    const float ring=c.ring(g.time);
    if(ring<0)return;
    for(int j=0;j<actors;++j) {
        const auto &v=g.a[j];
        if(v.hp<=0 || v.faction==2 || h.struck[j] || g.held(j))continue;
        const float d=dist(v.pos,c.origin);
        if(d>ring+.29f || d<ring-.60f || d>C::radius)continue;
        if(Ray{c.origin,v.pos,elevation(c.origin,g.bits)+1.55f,v.eye(g.bits)}.loss(g.bits)>0)continue;
        h.struck.set(j);
        const float factor=1-d/C::radius;
        if(j<clients)g.p[j].stam=std::max(0.f,g.p[j].stam-(5+5*factor));
        g.damage(j,5+factor*(4+c.mouths()*.48f),choirSource,
                 h.phrase%4<2?Zone::Abdomen:Zone::Chest,Impact::Standard,Harm::Song);
    }
}
bool snatch(Game &g) {
    auto &c=g.choir;
    auto &h=g.pursuit;
    // The hands commit to the wind-up direction. A lateral dodge works.
    float best=C::arm+.31f;
    int id=-1;
    for(int j=0;j<actors;++j) {
        const auto &v=g.a[j];
        Vec d=v.pos-c.pos;
        if(v.deck>1.f || d.len()>best || d.x*h.aim.x+d.z*h.aim.z<.54f*d.len() ||
           !sees(g,j,best) || !clear(c.pos,v.pos,g.bits))continue;
        id=j;
        best=d.len();
    }
    if(id<0 && c.stage==C::Rush)return false;
    g.emit(Sound::HollowHit,-1,c.pos+h.aim*1.2f,1.04f);
    h.swingAt=g.time+68;
    if(id<0) {
        enter(g,C::Hunt);
        return false;
    }
    auto &v=g.a[id];
    g.damage(id,12,choirSource,Zone::RightArm,Impact::Standard,Harm::Blow);
    if(v.hp<=0) {enter(g,C::Recover);return true;}
    c.bearing=yaw(v.pos-c.pos);
    c.captive=int8_t(id);
    v.vault={};v.onCover=false;
    g.bots[id].crossing={};
    v.pose=v.stride=0;
    v.speed=v.jump=v.lean=0;
    v.braced=false;
    v.ascent=v.bearing=0;
    if(id<clients) {
        auto &p=g.p[id];
        v.swing={p.grip()};
        p.vy=p.walk=p.reload=0;
        p.portal.cancel();
        p.reloadSpan=0;
        p.reloadCount=p.changeLoad=0;
        g.input[id]={};
        g.closeSearch(id);
    } else g.bots[id].standDown();
    h.quarry=id;
    h.visible=true;
    h.singAt=g.time+10;
    enter(g,C::Hold);
    g.scream(id,false);
    return true;
}
void carry(Game &g) {
    auto &c=g.choir;
    auto &h=g.pursuit;
    const int age=c.age(g.time),id=c.captive;
    if(id<0 || id>=actors || g.a[id].hp<=0) {g.releaseChoir();return;}
    auto &v=g.a[id];
    Vec face=c.pos-v.pos;
    if(c.stage==C::Hold)v.yaw=std::atan2(face.x,-face.z);
    v.lean=v.speed=0;
    v.ascent=v.bearing=0;
    if(c.stage==C::Hold) {
        Vec at=c.pos+c.forward()*1.52f;
        Vec shift=at-v.pos;
        Vec next=v.pos+unit(shift)*std::min(.096f,shift.len());
        if(!blocked(next,g.bits) && std::abs(elevation(next,g.bits)-elevation(v.pos,g.bits))<.22f)v.pos=next;
        v.jump=H::curve(age/21.f)*(1.22f+.047f*std::sin(age*.43f));
        g.haunt.voices={0,-42,255};
        if(age<C::grip-12)song(g);
        if(age>=18 && (age-18)%16==0) {
            g.damage(id,8,choirSource,age%32==18?Zone::Chest:Zone::Abdomen,Impact::Standard,Harm::Song);
            if(v.hp<=0)return;
        }
        if(age<C::grip)return;
        // Aim towards the nearest living Hollow with a clear lane. Commit
        // once. The throw can't home on it or push anyone through a door.
        float best=40;
        h.cast=unit(v.pos-c.pos,c.forward());
        for(int j=clients;j<actors;++j) {
            auto &q=g.a[j];
            if(q.faction!=2 || q.hp<=0)continue;
            const Vec d=q.pos-v.pos;
            if(d.len()>=best || d.len()<.05f || !clear(v.pos,q.pos,g.bits))continue;
            best=d.len();
            h.cast=unit(d);
        }
        enter(g,C::Toss);
        g.launch(id,h.cast,true);
        g.emit(Sound::HollowHit,-1,v.pos,1.17f);
        return;
    }
    if(age>=C::flight)g.releaseChoir();
}
} // namespace

namespace {
bool available(Game &g,Vec p,int except) {
    if(!nav::fits(p,g.bits,nav::choirBody))return false;
    for(int j=0;j<actors;++j) if(j!=except && g.a[j].hp>0 && dist(g.a[j].pos,p)<1.62f)return false;
    return true;
}
Vec entrance(Game &g,int id,bool phone) {
    auto &actor=g.a[id];
    // Prefer the space just outside the player's view. Never use the
    // opposite side of a solid wall to manufacture a surprise.
    float best=-1e6f;
    Vec selected=actor.pos;
    float offset=.001f*(g.raidSeed%5300);
    // The mask fan needs clearance on both sides of the receiver.
    // Try a second ring inside arm's reach before moving down the street.
    for(int k=0;k<(phone?168:84);++k) {
        int n=k%84;
        float angle=phone? (n%2?-1:1)*.038f*(n/2) : offset+2.39996f*k;
        float r=phone? (k<84?1.87f+.17f*(n%3):C::arm-.005f) : 7.f+(k*13%18)*.27f;
        Vec point=actor.pos-front(actor.yaw+angle)*r;
        if(!available(g,point,id) || !clear(point,actor.pos,g.bits))continue;
        if(phone)return point;
        float score=1.8f*std::cos(angle)+(nav::horrorWalk(point,actor.pos,g.bits,nav::choirBody)?3.1f:0.f);
        if(score>best) {best=score;selected=point;}
        if(best>4.76f)break;
    }
    if(best>-1e6f)return selected;
    for(int k=0;k<192;++k) {
        Vec point=actor.pos+front(offset+2.39996f*k)*(2.f+.12f*k);
        if(!available(g,point,id))continue;
        if(nav::walkable(point,actor.pos,g.bits) || nav::path(point,actor.pos,g.bits,g.pursuit.path))
            return point;
    }
    return selected;
}
void winded(Game &g) {
    enter(g,C::Winded);
    g.pursuit.rushAt=g.time+C::fatigue+162;
    g.pursuit.singAt=g.time+C::fatigue;
    g.pursuit.weepAt=g.time+40;
    g.pursuit.scanAt=g.time;
    sob(g,2,1.1f);
}
void rush(Game &g) {
    auto &c=g.choir;
    auto &h=g.pursuit;
    c.pace=255;
    // Sweep the locked line in short steps. Terrain, a newly closed gate or
    // a missed target all end in real recovery at the last legal position.
    for(int i=0;i<3;++i) {
        auto next=c.pos+h.aim*(C::dash*tick/3);
        if(!nav::horrorWalk(c.pos,next,g.bits,nav::choirBody) ||
           std::abs(elevation(next,g.bits)-elevation(c.pos,g.bits))>.23f) {
            winded(g);
            return;
        }
        c.pos=next;
        c.gait=uint16_t(c.gait+int(C::dash*tick*65536/13.62f));
        for(int j=0;j<actors;++j) {
            auto &v=g.a[j];
            if(v.hp<=0 || v.faction==2 || g.held(j))continue;
            const Vec d=v.pos-c.pos;
            const float across=std::abs(d.x*h.aim.z-d.z*h.aim.x);
            const float along=d.x*h.aim.x+d.z*h.aim.z;
            if(across<.99f && along>0 && along<2.11f && snatch(g))return;
        }
    }
    song(g);
    if(c.age(g.time)>=C::charge)winded(g);
}
void roam(Game &g) {
    auto &c=g.choir;
    auto &h=g.pursuit;
    // Go to physical sites on the navigation graph, even when no one
    // carries the relic. No read of a hidden player's current position.
    if(g.time>=h.wanderAt || dist(c.pos,h.goal)<.9f) {
        const auto &sites=world(g.bits).sites;
        unsigned first=g.raidSeed+unsigned(g.time)*73;
        h.wanderAt=g.time+610;
        h.pathAt=0;
        for(unsigned j=0;j<7;++j) {
            Vec goal=sites[(first+j*37)%sites.size()];
            if(dist(c.pos,goal)<9 || blocked(goal,g.bits))continue;
            if(nav::horrorWalk(c.pos,goal,g.bits,nav::choirBody) || nav::approach(c.pos,goal,g.bits,nav::choirBody,h.path)) {
                h.goal=goal;
                break;
            }
        }
    }
    look(g);
    if(h.visible) {
        enter(g,C::Hunt);
        h.singAt=g.time;
        h.swingAt=g.time+18;
        h.rushAt=g.time+34;
        h.phrase=0;
        gather(g,true);
        song(g);
        return;
    }
    if(g.time>=h.weepAt) {
        sob(g,(g.time+g.raidSeed)%2,.50f);
        h.weepAt=g.time+140+(g.time*23u+g.raidSeed)%177;
    }
    pursue(g);
}
} // namespace

bool Choir::valid(int now,int start,int area) const {
    auto point=[area](Vec p){return inDistrict(p,.01f,area);};
    if(stage<=Quiet || stage>Gone || prior>Gone || lostAt<0 || hitAt<0 || waveAt<0 || callAt<0 ||
       lostAt>now || severed< -3 || severed>4 || !point(pos) || !point(origin) || std::abs(bearing)>31417 ||
       start<0 || start>now+1 || since<start || since>now+1 || hitAt>now || callAt>now ||
       waveAt>now || health>strength || solo< -3 || solo>3 || captive< -1 || captive>=actors ||
       ((stage==Hold || stage==Toss)!=(captive>=0)))return false;
    if(stage!=Rising && stage!=Waiting && age(now)<0)return false;
    if(stage==Hold && age(now)>=grip)return false;
    if(stage==Toss && age(now)>=flight)return false;
    if(!crossing.valid(leap::profile(leap::choir,crossing.rail(),crossing.running).duration()) || (crossing.phase &&
       stage!=Hunt && stage!=Roam && stage!=Collapse && stage!=Appeased))return false;
    return (health==0)==(stage==Gone || stage==Collapse || stage==Appeased);
}
bool Choir::contact(const Ray &r,WorldState bits,float &closest,int now) const {
    if(!alive())return false;
    const ChoirPose pose(*this,now,bits);
    const float lift=-pose.drop;
    const float ground=pose.floor;
    const Vec f=forward(),lateral=side();
    const Vec a=r.a-pos,d=r.b-r.a;
    const float x=a.x*lateral.x+a.z*lateral.z,z=a.x*f.x+a.z*f.z;
    const float dx=d.x*lateral.x+d.z*lateral.z,dz=d.x*f.x+d.z*f.z;
    bool hit=false;
    auto lobe=[&](float cx,float cy,float cz,float rx,float ry,float rz) {
        float ox=(x-cx)/rx,oy=(r.y-ground-lift-cy)/ry,oz=(z-cz)/rz;
        float vx=dx/rx,vy=(r.h-r.y)/ry,vz=dz/rz;
        float aa=vx*vx+vy*vy+vz*vz,bb=ox*vx+oy*vy+oz*vz,cc=ox*ox+oy*oy+oz*oz-1;
        float disc=bb*bb-aa*cc;
        if(disc<0 || aa<1e-10f)return;
        float u=cc<=0 ? 0.f : (-bb-std::sqrt(disc))/aa;
        if(u>=0 && u<closest && r.y+(r.h-r.y)*u>=ground) {closest=u;hit=true;}
    };
    lobe(0,1.14f,0,.56f,1.13f,.41f);
    lobe(pose.sway,pose.trunkY(2.54f)-lift,.06f+pose.trunkZ(2.54f),.69f,.91f,.55f);
    for(int k=-3;k<=3;++k) {
        const float slack=pose.slack(*this,k,now);
        lobe(pose.cheek(k)+pose.sway,pose.height(k,slack),pose.lead(k,slack),
             k?.223f:.29f,k?.343f:.545f,k?.239f:.304f);
    }
    return hit;
}

void Game::summon(int id,bool phone) {
    if(id<0 || id>=actors || a[id].hp<=0 || choir.stage!=C::Quiet)return;
    const auto living=std::count_if(a.begin(),a.end(),[](const Actor &v){return v.hp>0;});
    if(loot.size()+living>=lootCeiling())return;
    auto &c=choir;
    auto &h=pursuit;
    h={};
    c={};
    c.pos=entrance(*this,id,phone);
    if(!available(*this,c.pos,id) || dist(c.pos,a[id].pos)<1.5f){c={};return;}
    c.health=C::strength;
    c.bearing=yaw(a[id].pos-c.pos);
    c.stage=phone?C::Waiting:C::Rising;
    haunt.choirAt=time+1;
    c.since=haunt.choirAt;
    haunt.voices={};
    h.goal=a[id].pos;
    h.quarry=id;
    h.seen=time;
    h.singAt=time+117+int((raidSeed+id)%28);
    h.rushAt=h.singAt+45;
    h.swingAt=h.singAt+18;
    h.weepAt=time+2;
}
bool Game::recall(int id) {
    auto &c=choir;
    if(id<0 || id>=actors || a[id].hp<=0 || (c.stage!=C::Roam && c.stage!=C::Hunt) ||
       dist(a[id].pos,c.pos)<32 || (c.waveAt && c.ring(time)>=0))return false;
    for(int j=0;j<clients;++j)
        if(a[j].hp>0 && (dist(a[j].pos,c.pos)<16 || (dist(a[j].pos,c.pos)<65 &&
            clear(a[j].pos,c.pos,bits))))return false;
    for(int k=0;k<10;++k) {
        Vec dest=a[id].pos+front(a[id].yaw+(k%2?-1:1)*.069f*k)*(5.3f+k*.48f);
        if(!available(*this,dest,id) || !nav::walkable(dest,a[id].pos,bits))continue;
        c.pos=dest;
        c.bearing=yaw(a[id].pos-dest);
        c.waveAt=0;
        enter(*this,C::Hunt);
        auto &h=pursuit;
        h.goal=a[id].pos;
        h.quarry=id;
        h.seen=h.singAt=h.scanAt=time;
        h.pathAt=0;
        h.pulseAt=time+18;
        h.swingAt=time+44;
        h.rushAt=time+55;
        h.phrase=0;
        h.visible=true;
        gather(*this,true);
        song(*this);
        return true;
    }
    return false;
}
void Game::releaseChoir() {
    auto &c=choir;
    const int id=c.captive;
    if(id>=0 && id<actors) {
        auto &v=a[id];
        v.jump=v.speed=v.lean=0;
        v.ascent=v.bearing=0;
        if(id<clients) {
            p[id].vy=p[id].walk=p[id].tired=0;
            p[id].stam=std::max(p[id].stam,48.f);
        } else bots[id].cd=std::max(.55f,bots[id].cd);
    }
    c.captive=-1;
    c.waveAt=0;
    enter(*this,C::Recover);
    pursuit.weepAt=time+24;
    pursuit.singAt=time+C::respite;
    pursuit.scanAt=0;
    pursuit.rushAt=time+C::respite+105;
    pursuit.swingAt=time+C::respite+30;
}
void Game::hurtChoir(int id,float amount) {
    auto &c=choir;
    if(!c.alive() || c.age(time)<0 || id<0 || id>=actors || !std::isfinite(amount) || amount<=0)return;
    const int mouths=c.mouths();
    c.hitAt=time;
    c.health=uint16_t(std::max(0.f,c.health-std::round(amount)));
    if(c.health) {
        if(mouths>c.mouths()) {
            c.lostAt=time;
            c.severed=int8_t((mouths%2 ? 1 : -1)*(mouths/2));
            if(c.stage==C::Gather || c.stage==C::Rush)winded(*this);
            else sob(*this,2,.96f);
        }
        if(c.stage==C::Roam || c.stage==C::Waiting) {
            enter(*this,C::Hunt);
            pursuit.singAt=time+6;
            pursuit.quarry=id;
            pursuit.goal=a[id].pos;
            pursuit.seen=time;
            pursuit.pathAt=0;
        }
        return;
    }
    if(c.captive>=0)releaseChoir();
    c.waveAt=0;
    enter(*this,C::Collapse);
    invocation.active=Manifestation::None;
    rite={};
    if(id<clients)++p[id].kills;
    creditHorror(id,HorrorKind::Choir);
    call(*this,3,14,1.11f);
    // Collapse frees the slot reserved by lootCeiling(). A kill above
    // a fence should leave the body on reachable ground, even when empty.
    const auto form=leap::profile(leap::choir,c.crossing.rail(),c.crossing.running);
    Loot body{c.crossing.frame()>form.load?pursuit.bound.landing():c.pos,2};
    rollRemains(body.bag,HorrorKind::Choir);
    body.bag.arrange();
    loot.push_back(std::move(body));
}
void Game::updateChoir() {
    advanceThrow(true);
    auto &c=choir;
    auto &h=pursuit;
    int age=c.age(time);
    if(age<0 || !c.present())return;
    c.pace=uint8_t(c.pace*.88f);
    if(c.stage!=C::Hunt)h.door=-1;
    if(c.crossing.phase) {
        // Any wave emitted before takeoff keeps travelling, but a jump
        // cannot start a new attack. Carry momentum through a fatal hit.
        if(c.alive())frontHit(*this);
        if(!c.alive() && c.crossing.frame()<=leap::profile(leap::choir,c.crossing.rail(),c.crossing.running).load)
            c.crossing={};
        else nav::crossBarrier(*this,choirSource);
        return;
    }
    if(c.stage==C::Collapse || c.stage==C::Appeased) {
        if(age>=C::decay)enter(*this,C::Gone);
        return;
    }
    if(c.stage==C::Waiting) {
        // Let the listener reveal it first. Ignoring the room for 1.2 s
        // also releases the ambush, without touching the player's view.
        const auto &v=a[h.quarry];
        const Vec towards=unit(c.pos-v.pos);
        const Vec gaze=front(v.yaw);
        if(age<C::turnGrace && v.hp>0 && dist(v.pos,c.pos)<3.9f &&
           gaze.x*towards.x+gaze.z*towards.z<.72f)return;
        enter(*this,C::Stare);
        h.swingAt=time+41;
        h.rushAt=time+80;
        h.singAt=time+C::firstCry;
        h.seen=time;
        return;
    }
    if(c.stage==C::Stare) {
        // The first quarter second is still. Movement remains free, so a
        // listener who looks, then bolts, can beat the first reach.
        if(age<C::firstCry)return;
        if(age==C::firstCry)gather(*this,true);
        song(*this);
        // When the listener doesn't look back the first scream doubles
        // as the reach. The hands still have to connect after the wind-up.
        if(age==C::firstCry && c.prior==C::Waiting && c.priorAge>=C::turnGrace &&
           sees(*this,h.quarry,C::arm)) {
            h.aim=unit(a[h.quarry].pos-c.pos,c.forward());
            c.bearing=yaw(h.aim);
            enter(*this,C::Swipe);
            return;
        }
        if(age<38) {frontHit(*this);return;}
        enter(*this,C::Hunt);
        h.scanAt=0;
    }
    frontHit(*this);
    if(c.stage==C::Hold || c.stage==C::Toss) {carry(*this);return;}
    if(c.stage==C::Rising) {
        if(age==0) {
            gather(*this,true);
            call(*this,0,15,.81f);
        }
        if(age==43)call(*this,0,1,.61f,1);
        if(age<C::wake)return;
        enter(*this,C::Hunt);
    }
    if(c.stage==C::Winded || c.stage==C::Recover) {
        if(time>=h.weepAt) {
            sob(*this,2+(age/46)%2,.94f);
            h.weepAt=time+65;
        }
        if(age<(c.stage==C::Winded?C::fatigue:C::respite))return;
        enter(*this,C::Hunt);
        h.scanAt=0;
        h.singAt=time+16;
    }
    if(c.stage==C::Roam) {roam(*this);return;}
    if(c.stage==C::Rush) {rush(*this);return;}
    if(c.stage==C::Gather) {
        song(*this);
        if(age>=C::windup) {
            enter(*this,C::Rush);
            h.singAt=time;
        }
        return;
    }
    if(c.stage==C::Swipe) {
        song(*this);
        if(age>=C::reach)snatch(*this);
        return;
    }
    look(*this);
    if(!h.visible && time-h.seen>290) {
        enter(*this,C::Roam);
        h.quarry=-1;
        h.weepAt=time+21;
        h.wanderAt=0;
        return;
    }
    if(h.visible || time-h.seen<119)song(*this);
    if(atGate(*this))return;
    const float d=dist(c.pos,h.goal);
    if(h.visible && d<=C::arm && time>=h.swingAt) {
        enter(*this,C::Swipe);
        h.aim=unit(h.goal-c.pos,c.forward());
        c.bearing=yaw(h.aim);
    } else if(h.visible && d>=4.52f && d<14.4f && time>=h.rushAt && nav::horrorWalk(c.pos,h.goal,bits,nav::choirBody)) {
        enter(*this,C::Gather);
        h.aim=unit(h.goal-c.pos,c.forward());
        c.bearing=yaw(h.aim);
        sob(*this,3,.85f);
    } else pursue(*this);
}
} // namespace dc
