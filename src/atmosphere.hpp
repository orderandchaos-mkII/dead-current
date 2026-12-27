#pragma once
#include "storm.hpp"
#include "vec3.hpp"
#include <memory>

namespace dc {
struct Renderer;
struct View;
struct Gunfire;
namespace atmosphere {
enum Layer { Mist=1, Wake=2, Litter=4, Smoke=8, Glass=16, All=31 };
struct CanSound {
    Vec can{};
    float rollSpeed=0,impact=0;
    unsigned contacts=0;
};
// Local to one camera. No game RNG, entity, network or AI sound events.
// The capture tool can lock a few parameters to compare the same shot.
struct Scene : CanSound {
    int layers=All,count=384;
    bool directed=false,calm=false,canShot=false;
    float seconds=0,wind=0;
    int emitted=0,wakes=0;
    int settled=0,moving=0,organic=0,dust=0,loose=0,visible=0;
    bool wet=false;
    float elapsed=0;
    struct Field;
    std::shared_ptr<Field> field;
    void expose(Renderer &r,const Game &game,int viewer,const View &v,V3 eye,float focal,
                float cant,const Gunfire &firing,const storm::Weather &weather);
    void composite(Renderer &r,const View &v,V3 eye,float focal,float cant);
    void dispose();
};
}
}
