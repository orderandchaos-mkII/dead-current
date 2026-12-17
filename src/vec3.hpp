#pragma once
#include <algorithm>
#include <cmath>
namespace dc {
struct V3 {
    float x, y, z;
    V3 operator*(float s) const { return {x * s, y * s, z * s}; }
    V3 operator-(V3 b) const { return {x-b.x,y-b.y,z-b.z}; }
    V3 operator+(V3 b) const { return {x + b.x, y + b.y, z + b.z}; }
    static V3 cross(V3 a,V3 b) {
        return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
    }
    static V3 unit(V3 d) {
        return d*(1/std::sqrt(std::max(1.e-14f,d.x*d.x+d.y*d.y+d.z*d.z)));
    }
};
} // namespace dc
