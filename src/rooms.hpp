#pragma once
#include "game.hpp"

namespace dc {
namespace acoustic {
// Includes street premises and ungated landmark halls in both districts.
// Gameplay's room() indexes only the seven buildings with moving gates.
int roomAt(Vec position,WorldState bits);
// Resolve the rendered finish for playback only. The host still owns
// the weather, noise radius and terrain for gameplay.
Floor stepFloor(Vec position,WorldState bits,Floor surface,float deck=0);
}
// Low-order image sources precede an inexpensive diffuse field. Reflections
// are resolved at event onset. The callback only reads prepared coefficients.
struct Reflection {
    float pan=0, gain=0, cutoff=0, delay=0;
    Vec point{};
    bool ceiling=false;
    float unshaded=0;
};
struct Echoes {
    array<Reflection,3> echo{};
    int count=0;
};
Echoes earlyReturns(Vec ear,float yaw,Vec emitter,WorldState bits,Sound kind,float deck=0);
struct RoomTail {
    // Keep effects, ambience and voice separate through the return. A muted
    // bus cannot leak audible speech or thunder through another bus.
    enum Bus { Effects, Weather, Speech, Buses };
    static constexpr array<int,4> length={1373,1601,1933,2357};
    struct Tank {
        array<array<float,2357>,4> delay{};
        array<float,4> low{};
        array<int,4> cursor{};
        array<float,251> spread{};
        int tap=0, active=0;
        array<float,2> tick(float excitation,const array<float,4> &loss,float damping);
    };
    array<Tank,Buses> tank{};
    array<float,4> coefficient{},target{};
    float rt60=0,damping=.32f,targetDamping=.32f;
    int lastZone=-100;
    void select(Vec listener,WorldState bits);
    void configure(float seconds,float cutoff);
    array<float,2> render(const array<float,Buses> &input,const array<float,Buses> &level);
};
} // namespace dc
