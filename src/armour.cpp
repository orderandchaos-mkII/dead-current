#include "game.hpp"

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
} // namespace
BodyPoint bodyPoint(const Actor &actor,Zone zone) {
    const auto p=part(actor,namedZone(int(zone)) ? zoneIndex(zone) : 1);
    return {actor.pos+right(actor.yaw)*p.x+front(actor.yaw)*p.z,p.y};
}
HeadPart headContact(const Actor &actor,Vec hit,float height,WorldState state) {
    const Volume p=part(actor,0);
    const Vec delta=hit-actor.pos;
    const Vec forward=front(actor.yaw),side=right(actor.yaw);
    const float across=std::abs(delta.x*side.x+delta.z*side.z-p.x)/p.width;
    const float depth=(delta.x*forward.x+delta.z*forward.z-p.z)/p.depth;
    const float rise=(height-elevation(actor.pos,state)-p.y)/p.height;
    // Resolve the actual first contact, including angled hits on the rim.
    // The brow and cheek rails leave a window in the front of the Shell.
    if (depth>.495f && across<.389f && rise<.196f && rise>-.474f) return HeadPart::Face;
    if (across>.43f && std::abs(rise+.05f)<.29f && std::abs(depth)<.365f) return HeadPart::Ear;
    return HeadPart::Crown;
}
Zone bodyHit(const Actor &actor,const Ray &ray,WorldState state,float &nearest) {
    float lo,hi;
    const float base=elevation(actor.pos,state);
    if (actor.faction==2) {
        if (!ray.intersect({actor.view(),.99f,.99f,actor.eye()-actor.jump+.23f,base+actor.jump},lo,hi)
            || lo>=nearest) return Zone::Auto;
        nearest=lo;
        return Zone::Chest;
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
