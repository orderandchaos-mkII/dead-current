#pragma once
#include "game.hpp"

namespace dc::orders {
using Duty=Bot::Order;
inline constexpr float postPace=2.98f, quietPace=.87f, approachRadius=6.f;

// Choices are stable for the whole manoeuvre. Rolling combat, loot, or the
// voice deck never changes the route taken in response to a given report.
inline unsigned decision(unsigned seed,int id,int serial) {
    unsigned x=seed+0x9e3779b9u*unsigned(id+1)+0x45d9f3bu*unsigned(serial);
    x=(x^(x>>16))*0x7feb352du;
    x=(x^(x>>15))*0x846ca68bu;
    return x^(x>>16);
}
inline void face(Actor &v,Vec point,float rate) {
    Vec d=point-v.pos;
    if (d.len()>.02f) v.yaw+=clamp(std::remainder(std::atan2(d.x,-d.z)-v.yaw,2*pi),-rate*tick,rate*tick);
}
} // namespace dc::orders
