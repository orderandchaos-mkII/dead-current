#pragma once
#include "game.hpp"
#include <stdexcept>

namespace dc {
// Share the actual camera and the independent packed-mesh test. A clear
// place to stand does not imply the screen in front of it is visible.
inline Ray screenLens(const trial::Fixture &set,WorldState bits) {
    const Vec side{set.facing.z,-set.facing.x};
    const float face=elevation(set.pos,bits)+set.height;
    for (float x:{0.f,.24f,-.24f,.5f,-.5f})
        for (float d:{1.92f,1.65f,1.42f,1.21f,1.04f,.88f}) {
            const Vec p=set.pos+set.facing*d+side*x;
            if (blocked(p,bits))continue;
            Ray lens{p,set.pos+set.facing*.06f,elevation(p,bits)+1.62f,face};
            if (!lens.loss(bits,true))return lens;
        }
    throw std::runtime_error("Blocked television at "+std::to_string(set.pos.x)+", "+std::to_string(set.pos.z));
}
} // namespace dc
