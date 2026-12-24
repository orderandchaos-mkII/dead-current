#pragma once
#include "game.hpp"

namespace dc::nav {
// Grounded travel envelopes, in metres. Include the widest stride, shoulders,
// crest and turning room. A reaching hand or a striking tine is articulated
// separately. These are independent of the attack and wound volumes.
struct Hull {
    float radius, height;
    constexpr Hull lifted(float rise) const {return {radius,height+rise};}
};
inline constexpr Hull hollowBodies[]={
    {1.87f,2.93f}, {1.84f,2.81f}, {1.90f,3.23f}, {1.83f,2.89f}
};
inline constexpr Hull visitorBodies[]={
    {.73f,2.51f},  // Operator
    {1.15f,2.72f}, // Listener
    {1.67f,2.88f}, // Hart, including the rack
    {1.38f,3.04f}, // Porter
    {1.45f,3.35f}, // Bell
    {3.16f,5.04f}, // Moth with wings out
    {1.10f,2.55f}, // Collector
    {2.13f,3.63f}, // Negative
    {2.33f,2.76f}  // Ox with a hind leg planted
};
inline constexpr Hull choirBody{1.86f,4.55f}, tideBody{3.24f,4.82f};
static_assert(std::size(visitorBodies)==visitorCount && std::size(hollowBodies)==Canker+1);
inline constexpr Hull body(Visitor kind) { return visitorBodies[int(kind)]; }
inline Hull body(const Actor &v) {
    return v.named()?body(v.visitor()):hollowBodies[hollow(v)];
}
// The footprint is swept continuously, even between two clear endpoints.
// Reserve the ground beneath a leap so that its landing is always possible.
bool horrorWalk(Vec from,Vec to,WorldState bits,Hull hull);
inline bool fits(Vec at,WorldState bits,Hull hull) {return horrorWalk(at,at,bits,hull);}
// A patrol also needs somewhere to take its first few steps.
Vec firstStride(Vec at,WorldState bits,Hull hull,int phase=0);
bool roamingStart(Vec at,WorldState bits,Hull hull);
void moveHorror(Actor &v,Vec delta,WorldState bits);
float safeRise(const Actor &v,float requested,WorldState bits);
} // namespace dc::nav
