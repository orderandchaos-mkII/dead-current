#include "rig-physics.hpp"

namespace dc {
namespace {
using namespace rig;
using T=Tumble;
static_assert(T::flight==Haunting::flight && T::flight==Choir::flight);
V3 at(Vec p,float h=0){return {p.x,h,p.z};}
float smooth(float u){u=clamp(u,0.f,1.f);return u*u*(3-2*u);}
float travelStep(bool choir,float u) {
    return (choir?(1.36f-.72f*u)*5.65f:(1.4f-.8f*u)*3.6f)/T::flight;
}
void capture(Actor &v,const ThrowBody &b,int age) {
    auto component=[](float x) {return int8_t(std::round(clamp(x*64,-127.f,127.f)));};
    v.fall.frame=uint8_t(age+1);
    for(int i=0;i<CountNodes;++i) {
        auto p=b.joints[i]-b.root;
        v.fall.joints[i]={component(p.x),component(p.y-1.5f),component(p.z)};
    }
}
// The launch starts at the actual animated hips. Copy the same forward
// rotation as the last carry frame, including the still-kicking legs.
Pose released(const Actor &v,int frame,float tilt,V3 root) {
    const float time=frame*tick;
    HumanPose pose(v,time,true,tilt);
    Pose p=jointsOf(v,pose);
    V3 f=at(front(v.yaw)),l=at(right(v.yaw))*(-1);
    const float flip=tilt*(1.29f+.078f*std::sin(time*13));
    const float c=std::cos(flip),s=std::sin(flip);
    for(auto &v:p) {
        v=v-V3{-pose.hip.x,pose.hip.y,pose.hip.z};
        v=root+l*v.x+Y*(.91f+.163f*tilt+c*v.y-s*v.z)+f*(s*v.y+c*v.z-.32f*tilt);
    }
    return p;
}
// A palm under the shoulder, one planted boot and the opposite knee.
// Drive the actual joints toward these supports. The same length limits
// and walls apply throughout the get-up, including on a sloped floor.
Pose brace(const Actor &v,const ThrowBody &b,int age,WorldState bits) {
    const float recover=smooth((age-T::flight-T::ground-T::brace)/float(T::rise-3));
    const float roll=smooth((age-T::flight-T::ground)/float(T::brace));
    const float shoulder=smooth((age-T::flight-T::ground-3)/float(T::brace));
    const float push=smooth((age-T::flight-T::ground-T::brace-5)/float(T::rise-7));
    const auto f=at(front(v.yaw)),x=at(right(v.yaw)),y=Y;
    const float side=b.turn,lean=(1-recover)*side;
    const float angle=b.lean*(1-shoulder)+.588f*(1-recover)*shoulder;
    V3 axis=unit(y*std::cos(angle)+f*std::sin(angle)+x*(lean*(.317f+.224f*std::sin(pi*roll))));
    V3 across=unit(cross(axis,f));
    V3 ahead=unit(cross(across,axis));
    V3 hip=b.root+y*(.247f+.081f*roll+.572f*recover)-f*(.186f*(1-roll)+.068f)+x*(lean*.105f);
    Pose target{};
    target[Skull]=hip+axis*.726f+ahead*(.116f-.066f*recover);
    target[Front]=hip+axis*.316f+ahead*.139f;
    target[SpinePad]=hip+axis*.35f-ahead*.107f;
    auto floor=[&](V3 p,float height) {
        p.y=elevation(xz(p),bits)+height;
        return p;
    };
    for(int i=0;i<2;++i) {
        float s=i?1.f:-1.f;
        bool support=side==s;
        V3 leg=target[HipL+i]=hip-across*(s*.1f);
        V3 foot=floor(b.root+x*(s*(.146f+.137f*(1-recover)))+
                      f*((support?-.423f:.292f)*(1-recover)),.104f);
        V3 shin=unit(leg-foot);
        V3 pole=unit(f+x*(.31f*s)-shin*dot(f+x*(.31f*s),shin));
        float flex=std::sqrt(std::max(0.f,.414f*.414f-.25f*sq(leg-foot)));
        V3 bent=mid(leg,foot)+pole*flex;
        if(support)bent=bent*recover+floor(leg+f*.163f+x*(s*.129f),.115f)*(1-recover);
        target[KneeL+i]=bent;
        target[AnkleL+i]=foot;
        target[ToeL+i]=floor(foot+f*(support?.151f*(2*recover-1):.151f),.057f);
        V3 arm=target[ShoulderL+i]=hip+axis*.465f+ahead*.031f-across*(s*.186f);
        V3 palm=floor(b.root+x*(s*.46f)+f*(.682f+.58f*std::min(angle,0.f)),.084f);
        if(!support)palm=target[KneeL+i]+y*.108f;
        float free=support?push:recover;
        V3 hand=arm+f*(i?.213f:.411f)-y*.342f;
        target[HandL+i]=palm*(1-free)+hand*free;
        target[ElbowL+i]=mid(arm,target[HandL+i])+x*(s*.161f)-f*.149f;
    }
    return target;
}

ContactSound material(Vec p,WorldState bits) {
    const auto &doors=world(bits).barriers();
    for(int i=0;i<int(doors.size());++i)
        if(gateContact(bits,i,doors[i],[&](const Block &leaf){return inside(p,leaf,.39f);}))
            return ContactSound::Metal;
    for(auto b:spatial(bits).get(p).solid)
        if(b->stopsWalk() && inside(p,*b,.39f))return b->masonry()?ContactSound::Hard:ContactSound::Metal;
    return ContactSound::Dirt;
}
void impact(Game &g,int id,Vec p,ContactSound kind,float volume) {
    g.emit(Sound::Contact,id,p,volume);
    auto &e=g.events.back();
    e.tone=uint8_t(kind);
    g.hear(p,volume*13.f,id,false,Game::Noise::Gear);
}
} // namespace

bool Tumble::valid() const {
    if(!active() || frame>duration || wall>flight || wall>age())return false;
    // Sanity check incoming positions before they can drive a camera.
    for(int i=0;i<rig::CountNodes;i++) {
        auto v=point(i);
        if(v.y<-.39f || v.x*v.x+v.z*v.z>3.88f)return false;
    }
    return point(rig::Skull).y>-.08f;
}

void Game::launch(int id,Vec direction,bool cantor) {
    auto &v=a[id];
    auto &b=thrown[int(cantor)];
    if(b.actor>=0 || v.hp<=0 || v.faction==2 || v.fall.active())return;
    b={};
    b.actor=id;
    b.started=time;
    b.root=at(v.pos,v.floor(bits));
    b.direction=at(direction);
    b.turn=(unsigned(id+time+raidSeed)&1)?-1.f:1.f;
    v.braced=false;v.duck=v.speed=v.lean=0;
    v.pose=0;
    v.bearing=v.ascent=0;
    if(v.faction)v.look&=~(listeningWalk|scavSearch);
    v.jump=cantor?1.22f:.8f;
    v.vault={};v.onCover=false;
    bots[id].crossing={};
    v.fall={};
    b.joints=released(v,time,cantor?.28f:1.f,b.root+rig::Y*v.jump);
    auto &p=b.joints;
    const auto hips=rig::mid(p[rig::HipL],p[rig::HipR]);
    V3 axis=at(right(v.yaw)),ahead=at(front(v.yaw));
    for(int i=0;i<rig::CountNodes;i++) {
        p[i]=rig::spread(v.pos,p[i],rig::radius[i],bits);
        const auto r=p[i]-hips;
        V3 angular=rig::cross(axis*(cantor?3.84f:-.78f)+ahead*(b.turn*1.31f),r);
        if(i>=rig::ElbowL)angular=angular+axis*((i%2?1:-1)*1.58f);
        b.previous[i]=p[i]-(angular+rig::Y*(cantor?-.46f:.26f))*tick;
    }
    capture(v,b,0);
}

// Preserve the flight across a lethal hit. Use the reliable death event's
// existing motion fields, leaving locomotion and footsteps at rest. The
// corpse solver caps momentum. Never reapply a wall's cancelled shove.
Actor Game::impactPose(int id) const {
    Actor v=a[id];
    if(!v.fall.active() || v.fall.wall || v.fall.age()>=T::flight)return v;
    for(int i=0;i<2;++i) {
        const auto &b=thrown[i];
        if(b.actor!=id || b.landed)continue;
        const Vec delta=rig::xz(b.direction)*travelStep(i!=0,v.fall.age()/float(T::flight));
        float dy=0;
        for(int hip:{rig::HipL,rig::HipR})dy+=.5f*(b.joints[hip].y-b.previous[hip].y);
        v.speed=delta.len()/tick;
        v.rememberMotion(v.pos-delta,std::min(0.f,dy/tick));
    }
    return v;
}

// A raid can finish between two physics steps. Clear the controller
// immediately so it cannot keep moving a dead actor or a reused slot.
void Game::clearMotion(int id) {
    auto &v=a[id];
    // The fall event owns the final pose. Never keep sending the last
    // airborne frame, or leave a lane booked by a vacated slot.
    if(v.vault.active() || v.leap)v.jump=0;
    v.vault={};v.leap=0;v.overRail=v.onCover=false;
    bots[id].crossing={};bots[id].bound={};
    if(!v.fall.active())return;
    for(auto &body:thrown)if(body.actor==id)body.actor=-1;
    a[id].fall={};
    a[id].jump=0;
}

void Game::advanceThrow(bool cantor) {
    using namespace rig;
    auto &b=thrown[int(cantor)];
    const int id=b.actor;
    if(id<0)return;
    auto &v=a[id];
    const int age=time-b.started;
    if(age>=T::duration || v.hp<=0 || !v.fall.active()) {
        if(v.fall.active()) {
            v.fall={};v.jump=0;
            if(id<clients) {
                p[id].walk=p[id].vy=0;
                // A held trigger or an old unacknowledged input must
                // not fire the weapon at the instant the player stands.
                input[id].fire=0;
            }
        }
        b.actor=-1;
        return;
    }
    if(age<=v.fall.age())return;

    // Sweep the guaranteed landing footprint in 5 cm increments. A blocked
    // cast loses its forward momentum once, even if that door opens again.
    Vec start=v.pos;
    const Vec dir=xz(b.direction);
    const float u=std::min(1.f,age/float(T::flight));
    const float travel=travelStep(cantor,u);
    if(age<=T::flight && !v.fall.wall) {
        int n=1+int(travel/.05f);
        for(int j=0;j<n;j++) {
            Vec next=v.pos+dir*(travel/n);
            if(blocked(next,bits) || std::abs(elevation(next,bits)-v.floor(bits))>.225f) {
                v.fall.wall=uint8_t(age);
                impact(*this,id,v.pos,material(next,bits),clamp(.54f+travel*4.2f,.68f,1.39f));
                break;
            }
            v.pos=next;
        }
    }
    const int wallAge=v.fall.wall?age-v.fall.wall:-1;
    if(wallAge>=1 && wallAge<9) {
        const float speed=std::min(.073f,.39f*travel)*(1-wallAge/9.f);
        Vec rebound=v.pos-dir*speed;
        if(!blocked(rebound,bits) && std::abs(elevation(rebound,bits)-v.floor(bits))<.16f)
            v.pos=rebound;
    }
    v.jump=(cantor?1.22f:.8f)*(1-u)+(cantor?1.86f:1.64f)*u*(1-u);
    if(wallAge>=0)v.jump*=1-smooth(wallAge/19.f);
    v.speed=v.lean=0;
    v.ascent=v.bearing=0;
    if(id<clients && age>T::flight) {
        // Follow the look input as control comes back. The body turns
        // with the feet underneath it, never on impact.
        float delta=std::remainder(input[id].yaw-v.yaw,2*pi);
        float speed=.143f*smooth((age-T::flight-11)/14.f);
        v.yaw=std::remainder(v.yaw+clamp(delta,-speed,speed),2*pi);
    }
    auto &joints=b.joints;
    const V3 slide=at(v.pos-start);
    b.root=at(v.pos,v.floor(bits));
    Contacts solids(bits,v.pos,2.81f,0);
    int rest=age-T::flight;
    if(rest==T::ground) {
        auto axis=torso(joints).y;
        b.lean=std::atan2(dot(axis,at(front(v.yaw))),std::max(.041f,axis.y));
    }
    float drive=smooth((rest-T::ground)/14.f);
    const Pose target=drive>0?brace(v,b,age,bits):Pose{};
    const bool pack=v.look&4 || v.faction==scavFaction;
    const int steps=3;
    // Lateral transport and joint momentum remain separate. Substeps
    // keep a fast cast from tunnelling through thin sheet metal.
    Pose delta{};
    for(int i=0;i<CountNodes;i++) {
        V3 d=(joints[i]-b.previous[i])*(drive>0?.37f:.988f);
        if(wallAge==0) {
            // The skull and shoulders recoil before the boots swing down.
            const float loss=i<=Skull?.53f:.17f;
            d=d-b.direction*(travel*loss)-Y*(.04f*loss);
        }
        if(sq(d)>.114f*.114f)d=unit(d)*.114f;
        delta[i]=d;
    }
    bool floorHit=false;
    for(int k=0;k<steps;k++) {
        Pose prior=joints,normal{};
        V3 offset=mid(joints[HipL],joints[HipR])-b.root+slide*((steps-k)/float(steps));
        V3 error=V3{offset.x,0,offset.z};
        float correction=std::max(0.f,std::sqrt(sq(error))-.217f);
        for(int i=0;i<CountNodes;i++) {
            delta[i].y-=(wallAge>=0?13.91f:10.74f)*tick*tick/steps;
            V3 p=joints[i]+(delta[i]+slide)*(1.f/steps);
            if(i<=SpinePad)p=p-unit(error,X)*(.183f*correction);
            if(drive>0) {
                V3 shaft=target[i]-p;
                const float grip=i>=HandL || (i>=AnkleL && i<=ToeR)?.61f:.386f;
                p=p+unit(shaft,X)*std::min(.048f,drive*grip*std::sqrt(sq(shaft)));
            }
            joints[i]=p;
        }
        for(int pass=0;pass<4;pass++) {
            constrain(joints,age+8);
            for(int i=0;i<CountNodes;i++) {
                float pad=pack && i==SpinePad?.212f:radius[i];
                solids.project(joints[i],prior[i],pad,normal[i]);
                if(i<=Skull && normal[i].y>0)floorHit=true;
            }
        }
        for(int i=0;i<CountNodes;i++) {
            // Project out forbidden velocity. Never let the movement of
            // the anchor or an expanding door spring-load a bent joint.
            V3 d=(joints[i]-prior[i])*float(steps)-slide;
            if(normal[i].x)d.x=0;
            if(normal[i].z)d.z=0;
            if(normal[i].y) {
                d.y=std::max(0.f,-.085f*delta[i].y);
                d.x*=.6f;d.z*=.6f;
            }
            float limit=std::min(.118f,std::sqrt(sq(delta[i]))+.008f);
            delta[i]=sq(d)>limit*limit?unit(d)*limit:d;
        }
    }
    for(int i=0;i<CountNodes;i++)b.previous[i]=joints[i]-delta[i];
    if(!b.landed && floorHit) {
        b.landed=true;
        emit(Sound::Step,id,v.pos,1.26f,18,false,true);
        hear(v.pos,14,id,false,Noise::Step);
    }
    if(rest==T::ground+7)emit(Sound::Clink,id,v.pos,.53f);
    if(rest==T::ground+T::brace+8)emit(Sound::Step,id,v.pos,.62f,6);
    capture(v,b,age);
}
} // namespace dc
