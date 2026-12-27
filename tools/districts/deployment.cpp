// Compiled beside the generated layouts for both native and WebAssembly.
// Keep the protocol slots and mutable studio slot without linking archived geometry.
#include "game.hpp"
#include "blackpine-ground.inc"

namespace dc::terrain {
int16_t samples[districtCount][side*side]={
    {}, {}, {},
#define DC_K2_EMIT_HEIGHTS
#include "highcross_layout.inc"
    ,
#include "blackpine_layout.inc"
#undef DC_K2_EMIT_HEIGHTS
};
}

namespace dc::trial {
#define DC_K2_EMIT_LAYOUT
#include "highcross_layout.inc"
#include "blackpine_layout.inc"
#undef DC_K2_EMIT_LAYOUT

Layout &mutableLayout(int area) {
    static_assert(mapSize::highcross==3 && mapSize::blackpine==4 && districtCount==5);
    if(area==mapSize::highcross) {
        static Layout city=[](){
            auto m=makeH();
#ifdef DC_DISTRICT_TRIAL
            m.views={
#include "highcross-tour.inc"
            };
#endif
            m.cordon.build(m.perimeter);
            return m;
        }();
        return city;
    }
    if(area==mapSize::blackpine) {
        static Layout works=[](){
            auto m=makeP();
#ifdef DC_DISTRICT_TRIAL
            m.views={
#include "blackpine-tour.inc"
            };
#endif
            m.cordon.build(m.perimeter);
            return m;
        }();
        return works;
    }
    static Layout reserved[mapSize::highcross];
    return reserved[area>=0 && area<mapSize::highcross?area:0];
}
const Layout &layout(int area) {return mutableLayout(area);}
}
