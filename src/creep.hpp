#pragma once
#include "game.hpp"

namespace dc {
// Local metres, positive Z forward. The foot on the ground recedes by
// exactly the distance travelled. A short double support overlaps each
// contact, then the rear boot arcs forward with zero lift at both ends.
struct Creep {
    struct Boot { float z, lift; };
    float u, length, shift, sink, swing, scan, nod;
    Creep()=default;
    Creep(const Actor &a,float seconds) : u(a.stride/64.f), length(a.strideLength()) {
        const bool guard=a.faction==1;
        const bool moving=a.speed>.035f;
        const float phase=u*2*pi;
        const float look=seconds*(guard ? 1.61f : 1.97f)+.89f*((a.look>>4)&3);
        const float turn=std::sin(look)+.23f*std::sin(2.31f*look+.73f);
        // Load the supporting leg before the other knee comes forward.
        // Looking around continues even when the feet go still.
        shift=.034f*std::sin(phase-.14f);
        sink=.014f*std::cos(2*phase)+.004f*std::sin(2*look);
        swing=std::cos(phase);
        scan=(guard ? .28f : .36f)*turn*(moving ? 1.f : 1.45f);
        nod=-.074f+.057f*std::sin(look*.73f)+.023f*std::sin(2*phase);
    }
    Boot boot(float side,bool moving) const {
        float t=u+(side<0 ? .5f : 0);
        if (t>=1) t-=1;
        const float f=clamp((t-.56f)/.44f,0.f,1.f);
        const float lift=std::pow(f,.55f)*std::pow(1-f,2.2f)*4.2f;
        return {-.115f+length*(.28f-t+f*f*(3-2*f)),moving ? .034f*lift : 0.f};
    }
};
} // namespace dc
