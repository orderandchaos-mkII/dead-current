// Compiled beside the generated layouts for both native and WebAssembly.
// Keep the protocol slots and mutable studio slot without linking archived geometry.
#include "game.hpp"
#include "locks.hpp"
#include "blackpine-ground.inc"

namespace dc {
namespace {
#include "highcross-footing.inc"
#include "blackpine-footing.inc"

Floor stepOn(const uint32_t *rows,const uint16_t *spans,int x,int z,Floor fallback) {
    auto a=rows[z],b=rows[z+1];
    if(a==b)return fallback;
    const auto end=b;
    while(a<b){
        auto i=a+(b-a)/2;
        if((spans[i]&4095)<=x)a=i+1;
        else b=i;
    }
    int value=a<end?spans[a]>>12:0;
    return value?Floor(value-1):fallback;
}
} // namespace

Floor propertySurface(Vec p,int district,Floor fallback) {
    static_assert(Road==0 && Metal==1 && Earth==3 && Timber==4);
    int x=int(p.x*2+1024),z=int(p.z*2+1024);
    if(x<0||x>=2048||z<0||z>=2048)return fallback;
    return district==mapSize::highcross?
        stepOn(highcrossFooting::rows,highcrossFooting::spans,x,z,fallback):
        stepOn(blackpineFooting::rows,blackpineFooting::spans,x,z,fallback);
}
}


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
            locks::fit(m,mapSize::highcross);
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
            locks::fit(m,mapSize::blackpine);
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
