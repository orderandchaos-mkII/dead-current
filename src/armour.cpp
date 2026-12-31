#include "visitor-pose.hpp"
#include "hollow.hpp"
#include "rig-physics.hpp"

namespace dc {
namespace {
// Seven volumes in the model's local right / forward frame. The head is at
// the eye and the prone legs trail behind it. A broad sideways body box can
// incorrectly turn an arm hit into a chest hit when looked at from the side.
struct Volume {
    float x,y,z, width,height,depth;
};
constexpr Volume poses[3][zoneCount]={
    { {0,1.625f, 0,    .35f,.38f,.35f}, {0,1.27f,-.04f,.42f,.35f,.36f},
      {0,.98f,  -.06f, .39f,.23f,.34f},
      {-.28f,1.23f,.07f,.16f,.46f,.40f},{.28f,1.23f,.07f,.16f,.46f,.40f},
      {-.113f,.44f,-.05f,.22f,.88f,.33f},{.113f,.44f,-.05f,.22f,.88f,.33f} },
    { {0,1.04f, 0,   .35f,.38f,.35f}, {0,.752f,-.16f,.42f,.224f,.38f},
      {0,.54f,-.26f, .39f,.20f,.34f},
      {-.28f,.717f,.025f,.16f,.35f,.49f},{.28f,.717f,.025f,.16f,.35f,.49f},
      {-.13f,.225f,-.12f,.23f,.45f,.62f},{.13f,.225f,-.12f,.23f,.45f,.62f} },
    { {0,.39f,0, .35f,.36f,.38f}, {0,.29f,-.36f,.42f,.34f,.37f},
      {0,.245f,-.66f,.39f,.32f,.24f},
      {-.29f,.23f,-.18f,.17f,.30f,.59f},{.29f,.23f,-.18f,.17f,.30f,.59f},
      {-.146f,.147f,-1.17f,.222f,.26f,.83f},{.146f,.147f,-1.17f,.222f,.26f,.83f} }
};
Volume part(const Actor &v,int index) {
    const bool lowering=v.braced && v.pose!=2;
    auto p=poses[lowering?0:v.pose][index];
    if (lowering) {
        const auto &low=poses[1][index];
        p.x+=v.duck*(low.x-p.x);
        p.y+=v.duck*(low.y-p.y);
        p.z+=v.duck*(low.z-p.z);
        p.width+=v.duck*(low.width-p.width);
        p.height+=v.duck*(low.height-p.height);
        p.depth+=v.duck*(low.depth-p.depth);
    }
    // Searchers are between the standing and low crouch silhouettes.
    if (v.creeping()) {
        const auto &low=poses[1][index];
        p.y+=.4f*(low.y-p.y);
        p.z+=.4f*(low.z-p.z);
        p.height+=.4f*(low.height-p.height);
        p.depth+=.4f*(low.depth-p.depth);
    }
    const float hip=v.creeping() ? .72f : .9f-.447f*v.crouch();
    const float bend=v.pose==2 ? (p.z+.766f)/.766f : (p.y-hip)/(v.eye()-v.jump-hip);
    p.x+=v.lean*clamp(bend,0.f,1.f);
    p.y+=v.jump;
    if (v.faction==1 && ((v.look>>4)&3)==0 && index==1) p.width=.472f;
    return p;
}
// The caller owns the nearest fraction across all bodies in a segment.
// A gap must leave that fraction untouched for the next body or wall.
struct CapsuleTrace {
    V3 start,d;
    float &nearest;
    Zone best=Zone::Auto;
    void operator()(Zone zone,V3 a,V3 b,float radius) {
        const auto dot=VisitorPose::dot;
        V3 along=V3::unit(b-a),offset=start-a;
        float len=dot(b-a,along),proj=dot(offset,along),speed=dot(d,along);
        auto test=[&](V3 r,V3 v,bool tube) {
            float qa=dot(v,v),qb=dot(r,v),qc=dot(r,r)-radius*radius;
            float disc=qb*qb-qa*qc;
            if(disc<0 || (qc>0 && (qb>=0 || qa<1.e-11f)))return;
            float t=qc<=0?0:(-qb-std::sqrt(disc))/qa;
            if(t<0 || t>=nearest || (tube && (proj+speed*t<0 || proj+speed*t>len)))return;
            best=zone;
            nearest=t;
        };
        test(offset,d,false);
        if(len>.001f) {
            test(start-b,d,false);
            test(offset-along*proj,d-along*speed,true);
        }
    }
};

// Both throws and vaults move the head and limbs away from the standing
// boxes. Use the posed joint capsules for the exact frame in shot history.
struct RigTarget {
    rig::Pose points{};
    RigTarget(const Actor &a,int frame=0) {
        if(a.fall.active()) {
            for(int i=0;i<rig::CountNodes;++i)points[i]=a.fall.point(i);
        } else {
            points=rig::jointsOf(a,HumanPose(a,frame*tick,true));
            const auto f=front(a.travelYaw()),l=right(a.travelYaw())*-1;
            for(auto &p:points)p={l.x*p.x+f.x*p.z,p.y+a.jump,l.z*p.x+f.z*p.z};
        }
    }
    V3 p(int joint)const{return points[joint];}
    V3 hips()const{return (p(rig::HipL)+p(rig::HipR))*.5f;}
    V3 shoulders()const{return (p(rig::ShoulderL)+p(rig::ShoulderR))*.5f;}
    V3 aim(Zone z)const {
        using namespace rig;
        switch(z) {
        case Zone::Head:return p(Skull);
        case Zone::Abdomen:return hips();
        case Zone::LeftArm:return p(ElbowL);
        case Zone::RightArm:return p(ElbowR);
        case Zone::LeftLeg:return p(KneeL);
        case Zone::RightLeg:return p(KneeR);
        default:return shoulders()*.69f+hips()*.31f;
        }
    }
    HeadPart helmet(V3 point)const {
        V3 offset=point-p(rig::Skull);
        V3 up=V3::unit(p(rig::Skull)-shoulders());
        V3 front=V3::unit(V3::cross(p(rig::ShoulderL)-p(rig::ShoulderR),up));
        V3 side=V3::cross(up,front);
        float depth=VisitorPose::dot(offset,front),across=std::abs(VisitorPose::dot(offset,side));
        float rise=VisitorPose::dot(offset,up);
        if(depth>.086f && across<.114f && rise>-.124f && rise<.069f)return HeadPart::Face;
        if(across>.109f && std::abs(rise+.016f)<.079f && std::abs(depth)<.096f)return HeadPart::Ear;
        return HeadPart::Crown;
    }
    Zone trace(V3 start,V3 end,float &nearest)const {
        using namespace rig;
        CapsuleTrace part{start,end-start,nearest};
        part(Zone::Head,p(Skull),p(Skull),.179f);
        part(Zone::Chest,shoulders(),aim(Zone::Chest),.186f);
        part(Zone::Abdomen,hips(),hips()*.69f+shoulders()*.31f,.171f);
        for(int i=0;i<2;i++) {
            auto arm=i?Zone::RightArm:Zone::LeftArm;
            auto leg=i?Zone::RightLeg:Zone::LeftLeg;
            part(arm,p(ShoulderL+i),p(ElbowL+i),.093f);
            part(arm,p(ElbowL+i),p(HandL+i),.082f);
            part(leg,p(HipL+i),p(KneeL+i),.121f);
            part(leg,p(KneeL+i),p(AnkleL+i),.098f);
            part(leg,p(AnkleL+i),p(ToeL+i),.088f);
        }
        return part.best;
    }
};
#include "visitor-hit.inc"
#include "hollow-hit.inc"
} // namespace
BodyPoint bodyPoint(const Actor &actor,Zone zone,int frame) {
    if(actor.named()) {
        VisitorContact c(actor,frame);
        c.aim=zone==Zone::Auto?Zone::Chest:zone;
        c.test();
        return {actor.pos+c.left*c.mark.x+c.ahead*c.mark.z,actor.jump+c.mark.y};
    }
    if(actor.faction==2) {
        // Give guards a real point on the rim, even when they would
        // ordinarily aim at the centre of a human chest.
        const HollowRagdoll::Gait gait(actor,frame*tick);
        const int socket=zone==Zone::Head ? 3 : zone==Zone::LeftArm ? 6 :
            zone==Zone::RightArm ? 0 : zone==Zone::LeftLeg ? 8 : zone==Zone::RightLeg ? 10 :
            zone==Zone::Abdomen ? 9 : (actor.rhythm&1 ? 1 : 5);
        const auto p=gait.frame.place(gait.socket(socket));
        return {{p.x,p.z},p.y};
    }
    if(actor.fall.active() || actor.vault.active()) {
        auto p=RigTarget(actor,frame).aim(zone);
        return {actor.pos+Vec{p.x,p.z},p.y};
    }
    const auto p=part(actor,namedZone(int(zone)) ? zoneIndex(zone) : 1);
    return {actor.pos+right(actor.yaw)*p.x+front(actor.yaw)*p.z,p.y};
}
HeadPart headContact(const Actor &actor,Vec hit,float height,WorldState state) {
    if(actor.fall.active() || actor.vault.active())return RigTarget(actor).helmet(
        {hit.x-actor.pos.x,height-actor.floor(state),hit.z-actor.pos.z});
    const Volume p=part(actor,0);
    const Vec delta=hit-actor.pos;
    const Vec forward=front(actor.yaw),side=right(actor.yaw);
    const float across=std::abs(delta.x*side.x+delta.z*side.z-p.x)/p.width;
    const float depth=(delta.x*forward.x+delta.z*forward.z-p.z)/p.depth;
    const float rise=(height-actor.floor(state)-p.y)/p.height;
    // Resolve the actual first contact, including angled hits on the rim.
    // The brow and cheek rails leave a window in the front of the Shell.
    if (depth>.495f && across<.389f && rise<.196f && rise>-.474f) return HeadPart::Face;
    if (across>.43f && std::abs(rise+.05f)<.29f && std::abs(depth)<.365f) return HeadPart::Ear;
    return HeadPart::Crown;
}
Zone bodyHit(const Actor &actor,const Ray &ray,WorldState state,float &nearest,int frame) {
    float lo,hi;
    const float base=actor.floor(state);
    if(actor.named()) {
        // Reject distant arc segments before evaluating any joint angles.
        const bool wings=actor.visitor()==Visitor::Moth;
        const float extent=wings?7.4f:5.f;
        if(!ray.intersect({actor.pos,extent,extent,wings?5.06f:4.2f,base+actor.jump-.3f},lo,hi) || lo>=nearest)
            return Zone::Auto;
        VisitorContact c(actor,frame);
        c.pose.shelter(actor,state);
        c.from=c.local(ray.a,ray.y-base);
        c.to=c.local(ray.b,ray.h-base);
        c.nearest=nearest;
        c.test();
        nearest=c.nearest;
        return c.hit;
    }
    if(actor.faction==2) {
        // The travel hull still blocks movement. Only use this larger
        // box to reject distant shots before posing the feet and crown.
        if(!ray.intersect({actor.view(),4.8f,4.8f,4.6f,base+actor.jump-.46f},lo,hi) || lo>=nearest)
            return Zone::Auto;
        return hollowHit(actor,ray,state,base,nearest,frame);
    }
    if(actor.fall.active() || actor.vault.active()) {
        if(!ray.intersect({actor.pos,4.5f,4.5f,4.46f,base-.65f},lo,hi) || lo>=nearest)return Zone::Auto;
        auto relative=[&](Vec p,float h) {return V3{p.x-actor.pos.x,h-base,p.z-actor.pos.z};};
        return RigTarget(actor,frame).trace(relative(ray.a,ray.y),relative(ray.b,ray.h),nearest);
    }
    if (!ray.intersect({actor.pos,actor.pose==2?3.6f:1.65f,actor.pose==2?3.6f:1.65f,
                        actor.eye()-actor.jump+.25f,base+actor.jump},lo,hi) || lo>=nearest) return Zone::Auto;
    const Vec x=right(actor.yaw), z=front(actor.yaw);
    auto local=[&](Vec p){
        Vec offset=p-actor.pos;
        return Vec{offset.x*x.x+offset.z*x.z,offset.x*z.x+offset.z*z.z};
    };
    Ray r{local(ray.a),local(ray.b),ray.y-base,ray.h-base};
    Zone best=Zone::Auto;
    for (int i=0;i<zoneCount;++i) {
        auto p=part(actor,i);
        if (r.intersect({{p.x,p.z},p.width,p.depth,p.height,p.y-p.height*.5f},lo,hi) && lo<nearest) {
            best=zoneAt(i);
            nearest=lo;
        }
    }
    return best;
}
int armourSlot(Item body,Zone zone) {
    if (zone==Zone::Head) return Head;
    if (zone==Zone::Chest || (body==Carapace && zone==Zone::Abdomen)) return Body;
    return -1;
}
int protection(Item piece,int loss,bool lined,Impact impact) {
    if (!isArmour(piece) || loss>=100) return 0;
    const bool low=impact==Impact::Militia;
    const bool heavy=piece==Visor || piece==Carapace;
    int rating=low ? (heavy ? 91 : 82) : guard(piece);
    if (lined && fits(piece)==Body) rating+=guard(Liner);
    if(impact==Impact::Piercing)rating=(rating*2+2)/5;
    // A sound vest can stop a weak pulse consistently. As it wears, the
    // remaining protection drops rapidly and predictably to zero.
    const int threshold=low ? (heavy ? 25 : 42) : 0;
    const int remaining=std::min(100-threshold,100-loss);
    return std::min(95,rating)*remaining/(100-threshold);
}
float absorb(Item helmet,Item body,bool lined,array<uint8_t,2> &loss,Zone zone,Impact impact,float amount) {
    const int slot=armourSlot(body,zone);
    if (slot<0) return amount;
    const Item piece=slot==Body ? body : helmet;
    if (fits(piece)!=slot) return amount;
    auto &wear=loss[slot-Head];
    const int block=protection(piece,wear,lined,impact);
    if (wear>=100) return amount;
    const bool heavy=piece==Visor || piece==Carapace;
    const float strain=(3.f+std::min(180.f,amount)*.61f)*(heavy?.64f:1.f);
    wear=uint8_t(std::min(100,int(wear)+std::max(1,int(std::round(strain)))));
    return amount*(100-block)*.01f;
}
} // namespace dc
