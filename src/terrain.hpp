#pragma once
// Included inside namespace dc. Indexed by district like world(bits).
// The 2 m grid is shared by all clients and the server, including rewind.
namespace terrain {
inline constexpr int side=101;
inline constexpr int16_t samples[][side*side]={
    {
#include "kestrel-heights.inc"
    },{
#include "silt-heights.inc"
    }
};
static_assert(std::size(samples)==districtCount);
} // namespace terrain

inline float elevation(Vec p, WorldState bits) {
    constexpr int last=terrain::side-1;
    // Clamp at the perimeter. The final vertex is the high corner of the
    // preceding cell. Keep the two planes identical to tools/terrain.cjs.
    const float u=clamp((p.x+100.f)*.5f,0.f,float(last));
    const float v=clamp((p.z+100.f)*.5f,0.f,float(last));
    const int i=std::min(int(u),last-1),j=std::min(int(v),last-1);
    const float dx=u-i,dz=v-j;
    const auto *cell=&terrain::samples[bits.district==1][j*terrain::side+i];
    const int a=cell[0],d=cell[terrain::side+1];
    if(dx>=dz){
        const int b=cell[1];
        return (a+(b-a)*dx+(d-b)*dz)*(1.f/256);
    }
    const int c=cell[terrain::side];
    return (a+(d-c)*dx+(c-a)*dz)*(1.f/256);
}
