#pragma once
// Included inside namespace dc. Indexed by district like world(bits).
// The 2 m grid is shared by all clients and the server, including rewind.
namespace terrain {
#ifdef DC_FULL_DISTRICTS
inline constexpr int side=mapSize::half+1;
extern int16_t samples[districtCount][side*side];
#else
inline constexpr int side=101;
inline constexpr int16_t samples[][side*side]={
    {
#include "kestrel-heights.inc"
    },{
#include "silt-heights.inc"
    }
};
#endif
static_assert(std::size(samples)==districtCount);
// Every triangle touching the square must lie on one plane. Include
// both corners of the cells at the boundary, even on a district edge.
inline bool levelPatch(Vec centre,WorldState bits,float radius) {
    auto cell=[](float v){return clamp(int((v+(side-1))*.5f),0,side-2);};
    int x0=cell(centre.x-radius),x1=cell(centre.x+radius)+1;
    int z0=cell(centre.z-radius),z1=cell(centre.z+radius)+1;
    const auto &field=samples[bits.district<districtCount?bits.district:0];
    auto h=field[z0*side+x0];
    for(int j=z0;j<=z1;j++)for(int i=x0;i<=x1;i++)
        if(field[j*side+i]!=h)return false;
    return true;
}
} // namespace terrain

inline float elevation(Vec p, WorldState bits) {
    constexpr int last=terrain::side-1;
    // Clamp at the perimeter. The final vertex is the high corner of the
    // preceding cell. Keep the two planes identical to tools/terrain.cjs.
    const float u=clamp((p.x+last)*.5f,0.f,float(last));
    const float v=clamp((p.z+last)*.5f,0.f,float(last));
    const int i=std::min(int(u),last-1),j=std::min(int(v),last-1);
    const float dx=u-i,dz=v-j;
    const auto *cell=&terrain::samples[bits.district<districtCount?bits.district:0][j*terrain::side+i];
    const int a=cell[0],d=cell[terrain::side+1];
    if(dx>=dz){
        const int b=cell[1];
        return (a+(b-a)*dx+(d-b)*dz)*(1.f/256);
    }
    const int c=cell[terrain::side];
    return (a+(d-c)*dx+(c-a)*dz)*(1.f/256);
}
