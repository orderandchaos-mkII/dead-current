#pragma once
#include "district-cull.hpp"
#include "game.hpp"
#include <algorithm>

namespace dc {
// Only one overhead light has a live shadow tile. Let its contribution
// settle before handing that tile to its neighbour. The ordinary light
// and the cached street shadows remain present throughout the handoff.
struct LampHandoff {
    Vec lastEye{};
    float lastTime=0,phase=0;

    int select(int previous,int wanted,Vec eye,float now,bool reset) {
        const float dt=now-lastTime;
        const bool cut=reset || dt<0 || dt>.25f || dist(eye,lastEye)>3.f;
        lastEye=eye;
        lastTime=now;
        if(cut)phase=wanted<0?0.f:1.f;
        else if(previous>=0 && previous!=wanted) {
            phase=std::max(0.f,phase-dt*7.f);
            if(phase>0)return previous;
        } else if(wanted<0)phase=0;
        else {
            if(previous<0)phase=0;
            phase=std::min(1.f,phase+dt*7.f);
        }
        return wanted;
    }
    float weight() const {return phase*phase*(3-2*phase);}
};

// The camera chooses a neighbourhood, never a facing. An occluded bulb
// can still light the road visible beneath a truck or through a gate.
struct PoleLights {
    static constexpr int capacity=12, tiles=16;
    struct Tile { int id=0; unsigned used=0; };
    array<Tile,tiles> cache{};
    unsigned frame=0;
    array<float,4*capacity> bulb{}, aim{};
    array<float,4> overlap{};
    array<bool,capacity> dirty{};
    int count=0;

    // Keep the shadow tiles warm on turns. Only send the shader the
    // lights whose pool or column of illuminated air can reach a pixel.
    struct Batch {
        array<float,4*capacity> bulb{},aim{};
        int count=0;
        void append(const float *p,const float *a) {
            std::copy_n(p,4,bulb.data()+4*count);
            std::copy_n(a,4,aim.data()+4*count);
            ++count;
        }
    } surface,air;
    bool clip=true;

    void project(const DistrictRanges::Frustum &view) {
        surface.count=air.count=0;
        for(int k=0;k<count;k++) {
            const float *p=bulb.data()+4*k,*a=aim.data()+4*k;
            // scene.frag cuts the light below the fitting at r² = 238.
            // Never cull just the lens. A player can see the lit ground
            // cast by a pole several metres behind them.
            if(clip && !view({{p[0],p[1]-7.75f,p[2]},{15.6f,7.85f,15.6f}}))continue;
            surface.append(p,a);
            // roadMist uses a smaller volume offset along the beam.
            const float shift=3.49f*(a[2]>.5f?.78f:.38f);
            if(!clip || view({{p[0]+a[0]*shift,p[1]-3.65f,p[2]+a[1]*shift},{7.3f,3.8f,7.3f}}))
                air.append(p,a);
        }
    }

    void clearFrame() {
        count=surface.count=air.count=0;
        overlap.fill(0);
    }

#ifdef DC_FULL_DISTRICTS
    template<class Outage>
    void collect(const trial::Layout &map,Vec eye,int detail,const float *lights,Outage outage) {
        clearFrame();
        if(!detail || map.beams.empty())return;
        const int limit=6+2*detail;
        const float reach=38.f+7.f*detail;
        struct Pick {float d; int index;};
        array<Pick,capacity+1> near{};
        int n=0;
        for(int i=0;i<int(map.beams.size());i++) {
            const auto &l=map.lamps[map.streetlights[i]];
            if(std::abs(l.x-eye.x)>reach || std::abs(l.z-eye.z)>reach)continue;
            const float d=dist(l,eye);
            if(d>=reach || (n>limit && d>=near[limit].d))continue;
            int at=std::min(n,limit);
            while(at && near[at-1].d>d){near[at]=near[at-1];--at;}
            near[at]={d,i};
            if(n<=limit)++n;
        }
        // The first omitted pole controls the fade in a dense junction.
        // Two fittings exchanging the final slot both have zero energy.
        const float end=n>limit?near[limit].d:reach;
        if(++frame==0){cache={};frame=1;}
        for(int k=0;k<std::min(n,limit);k++){
            const auto [distance,i]=near[k];
            const int id=map.streetlights[i];
            const auto &l=map.lamps[id];
            if(outage(l))continue;
            const float f=clamp((end-distance)/std::min(14.f,end*.37f),0.f,1.f);
            const float gain=f*f*(3-2*f);
            if(gain<=.001f)continue;
            int slot=0;
            for(int t=0;t<tiles;t++){
                if(cache[t].id==id+1){slot=t;break;}
                if(cache[t].used<cache[slot].used)slot=t;
            }
            dirty[count]=cache[slot].id!=id+1;
            cache[slot]={id+1,frame};
            const auto &beam=map.beams[i];
            float *p=bulb.data()+4*count, *a=aim.data()+4*count;
            p[0]=l.x; p[1]=l.y; p[2]=l.z; p[3]=l.tint==3 ? gain : -gain;
            a[0]=beam.direction.x; a[1]=beam.direction.z;
            a[2]=beam.yard?1.f:0.f; a[3]=float(slot);
            // Keep a nearby pole eligible for live actor shadows and rain,
            // but never apply both the round and directional pool at once.
            for(int j=0;j<4;++j) {
                const float *q=lights+4*j;
                if(q[0]==l.x && q[1]==l.y && q[2]==l.z)overlap[j]=gain;
            }
            ++count;
        }
    }
#endif
};
}
