#pragma once
#include <algorithm>
#include <cstdint>

namespace dc {
// The six Hollow nests keep their own slots. Each territory, the exchange
// and the luggage ambush have separate visitor slots.
enum class Visitor : uint8_t { Operator, Listener, Hart, Porter, Bell, Moth, Collector, Negative, Kiln, None };
enum class Call : uint8_t { Idle, Search, Alert, Wind, Strike, Land, Pain, Death, Foot, Count };
constexpr int visitorCount=int(Visitor::None), residents=mapSize::full?3:2, visitors=residents+2;
struct Species {
    const char *name;
    int folio;
    float height, width, depth, stride, pace, charge, range, radius, resistance;
    int wind, rush, recovery;
};
// Dimensions in metres. One stride is a complete cycle, including both
// contacts. Wind-up and recovery use the fixed 60 Hz simulation clock.
inline constexpr Species species[]={
    {"Night Operator",18, 2.31f,.69f,.53f,1.47f,1.71f,7.8f,12.f,.37f,.79f,48,19,73},
    {"The Listener",11, 2.72f,.83f,.74f,2.08f,1.88f,7.5f,14.f,.38f,.76f,43,22,75},
    {"Relay Hart",12, 2.61f,.91f,1.98f,2.42f,2.35f,8.6f,11.8f,.46f,.68f,34,35,63},
    {"Lost Property Man",13, 3.02f,1.43f,1.15f,1.93f,1.22f,5.7f,6.3f,.59f,.15f,36,63,79},
    {"Night Bell",14, 3.23f,1.56f,1.44f,2.72f,1.48f,5.1f,12.4f,.56f,.51f,51,80,93},
    {"Transformer Moth",16, 3.61f,.42f,.58f,2.3f,2.54f,9.4f,13.3f,.37f,.91f,32,39,68},
    {"Toll Collector",17, 2.54f,.78f,.58f,1.68f,1.91f,7.3f,8.6f,.38f,.69f,31,27,62},
    {"The Negative",19, 3.58f,.87f,1.26f,2.33f,1.96f,7.4f,18.f,.4f,.74f,50,15,88},
    {"Kiln Ox",20, 2.57f,1.98f,2.64f,2.88f,1.44f,6.2f,13.5f,.71f,.37f,45,42,110}
};
static_assert(sizeof(species)/sizeof(*species)==visitorCount);
constexpr const Species &profile(Visitor kind){return species[int(kind)];}
// The damaging front and the visible pressure crest must agree, including
// on a remote client with only the packed attack gesture.
namespace threat {
namespace moth {
constexpr float pool=4.f, altitude=1.14f;
constexpr int bask=300; // Five seconds to get out of sight under a new lamp.
}
constexpr float blackout=12.f, negative=1.42f, song=15.f, ring=13.f;
constexpr float songWidth(float deep) {return .45f+deep*.19f;}
constexpr int bellPeriod=profile(Visitor::Bell).rush/2;
constexpr float toll(int age) {
    return age>0 ? ring*((age-1)%bellPeriod+1)/bellPeriod : 0;
}
constexpr float ventReach=5.1f,ventCos=.71f;
constexpr int ventAt=23;
constexpr float kilnContact=.83f,kilnImpact=3.15f;
// A near attack starts at frame 0. At range he omits both arm swings
// and starts at the crouch. The same clock drives fists, contact and dust.
namespace porter {
constexpr int cross=29, crouch=61, launch=69, impact=102, finish=124;
constexpr float reach=3.13f, radius=3.17f, height=1.107f;
constexpr int impactLength=16;
constexpr int beat(int age,bool both) {return age+(both?0:crouch);}
constexpr float flight(float t){return std::clamp((t-launch)/float(impact-launch),0.f,1.f);}
constexpr float rise(float t){float u=flight(t);return height*4*u*(1-u);}
constexpr float wave(int age){return radius*std::clamp((age+1)/float(impactLength),0.f,1.f);}
static_assert(finish-crouch==profile(Visitor::Porter).rush && finish<=127);
}
}
constexpr float visitorArc(Visitor k,bool close) {
    switch(k) {
    case Visitor::Hart:return close?.22f:1.21f;
    case Visitor::Kiln:return .39f;
    case Visitor::Moth:return 1.29f;
    case Visitor::Collector:return .44f;
    case Visitor::Porter:return threat::porter::height;
    default:return close?.22f:0;
    }
}
constexpr int visitorIndex(int folio) {
    for(int i=0;i<visitorCount;++i) if(species[i].folio==folio)return i;
    return -1;
}
} // namespace dc
