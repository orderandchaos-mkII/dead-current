#pragma once
#include "game.hpp"
#include "vec3.hpp"

namespace dc::mist {
inline float dot(Vec a,Vec b){return a.x*b.x+a.z*b.z;}
inline Vec xz(V3 p){return {p.x,p.z};}
inline V3 point(Vec p,float y){return {p.x,y,p.z};}
inline bool exposed(V3 from,V3 to,WorldState bits) {
    return Ray{xz(from),xz(to),from.y,to.y}.loss(bits)==0;
}
}
