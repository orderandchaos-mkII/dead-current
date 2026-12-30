#pragma once
#include "rooms.hpp"

namespace dc::acoustic {
struct Portal {
    Vec at;
    float width;
    int gate;
    Vec outward{};
    float opening(WorldState bits) const {return gate<0 ? 1.f : bits.aperture(gate);}
};
struct Space {
    Vec centre,axis[2];
    float radius[2],height;
    int first,count,paired;
    float local(Vec at,int i) const {
        Vec d=at-centre;
        return d.x*axis[i].x+d.z*axis[i].z;
    }
};
struct Plan {
    vector<Space> spaces;
    vector<Portal> portals;
    // A coarse lookup suffices for a point query. Rooms spanning more
    // than one cell only appear once in any one listener's candidate list.
    static constexpr int side=mapSize::half/16;
    static int cell(float x){return clamp(int((x+mapSize::half)/32),0,side-1);}
    array<vector<int>,side*side> nearby;
    explicit Plan(WorldState bits);
};
const Plan &plan(WorldState bits);
void reset(int area);

// Always traverse in the same direction. Both endpoints then agree even
// when the ray grazes a thin wall or coincides with a terrain grid edge.
inline Ray segment(Vec a,Vec b,WorldState bits,float deckA=0,float deckB=0) {
    if(a.z>b.z || (a.z==b.z && (a.x>b.x || (a.x==b.x && deckA>deckB)))) {
        std::swap(a,b);
        std::swap(deckA,deckB);
    }
    return {a,b,elevation(a,bits)+deckA+1.55f,elevation(b,bits)+deckB+1.55f};
}
// A long diagonal's bounding rectangle can cover an entire district.
// Visit the short horizontal span crossed in each 8 m row instead. Count
// a wall in the row of its entry and the first column it overlaps there.
inline int structures(const Ray &ray,WorldState bits,bool stop=false) {
    auto &grid=spatial(bits);
    int walls=0;
    const int first=Index::at(ray.a.z),last=Index::at(ray.b.z);
    float lo,hi,begin=0,start=ray.a.x;
    for(int z=first;z<=last;z++) {
        float end=z==last ? 1.f : ((z+1)*8-mapSize::half-ray.a.z)/(ray.b.z-ray.a.z);
        float finish=z==last ? ray.b.x : ray.a.x+(ray.b.x-ray.a.x)*end;
        int x0=Index::at(std::min(start,finish)),x1=Index::at(std::max(start,finish));
        for(int x=x0;x<=x1;x++) {
            const auto &c=grid.cells[z*Index::side+x];
            for(size_t i=0;i<c.structures;i++) {
                auto &r=*c.solid[i];
                if(x0!=x1 && x!=std::max(x0,Index::at(r.x-r.w*.5f)))continue;
                if(ray.intersectWorld(r,bits,lo,hi) && lo>=begin && lo<end) {
                    if(stop)return 1;
                    ++walls;
                }
            }
        }
        begin=end;
        start=finish;
    }
#ifdef DC_FULL_DISTRICTS
    if(bits.liftTravel<44 && ray.intersectWorld(bits.shutter(),bits,lo,hi))++walls;
#endif
    return walls;
}
inline bool audible(Vec a,Vec b,WorldState bits,float deckA=0,float deckB=0) {
    Ray ray=segment(a,b,bits,deckA,deckB);
    if(structures(ray,bits,true))return false;
    const auto &doors=world(bits).barriers();
    float lo,hi;
    for(int i=0;i<int(doors.size());i++)
        if(gateContact(bits,i,doors[i],[&](const Block &leaf) {
            return ray.intersectWorld(leaf,bits,lo,hi);
        }))return false;
    return ray.terrainHit(bits)>=1;
}
} // namespace dc::acoustic
