#pragma once
#include "render.hpp"

namespace dc {
// The travel value lives in the authority snapshot. All leaves move inside
// the 40 cm shell, so the jamb hides the retracting parts of the assembly.
inline void gateLeaves(Renderer &r,WorldState bits,int i,Vec camera) {
    const auto &district=world(bits);
    const auto &door=district.doors[i];
    const float gap=bits.aperture(i);
    if(gap>=1.f || dist(camera,door)>83.f) return;
    const bool wood=district.rooms[door.room].name==string("Tithe barn") ||
        (bits.district && (door.room==0 || door.room==4));
    const bool near=dist(camera,door)<25;
    const float ground=elevation(door,bits),scale=door.width/3.2f;
    const float at=door.z;
    const Color panel=wood?Color{.438f,.247f,.148f}:
        door.room==3?Color{.224f,.352f,.316f}:Color{.292f,.345f,.411f};
    const bool moving=bits.remaining(i)>0;
    const Color signal=moving?(open(bits,i)?mint:gold):orange;
    for(float side : {-1.f,1.f}){
        // Build every moving part at rest. The two leaves share a paint
        // projection when shut, then each carries its own half away.
        size_t first=r.data.size();
        auto place=[&](float jaw=0,float raise=0) {
            const float slide=(1.6f*gap+jaw)*side*scale;
            const V3 motion=door.crosswise?V3{0,raise,slide}:V3{slide,raise,0};
            for(;first<r.data.size();++first){
                auto &v=r.data[first];
                v.p.y+=ground;
                const float along=(v.p.x-door.x)*scale,deep=v.p.z-door.z;
                if(door.crosswise){
                    v.p.x=door.x-deep;v.p.z=door.z+along;
                    v.n={-v.n.z,v.n.y,v.n.x};
                }else v.p.x=door.x+along;
                v.slide(motion);
            }
        };
        const float edge=door.x;
        const float x=edge+side*.8f;
        r.box(x,0,at,1.6f,2.9f,.216f,ink);
        r.box(x,.066f,at,1.458f,2.749f,.238f,panel,wood?3:13);
        r.box(x,.108f,at,1.514f,.265f,.256f,ink);
        r.box(x,2.126f,at,1.528f,.167f,.251f,wood?steel:rust);
        r.box(edge+side*.051f,.02f,at,.098f,2.853f,.26f,ink);
        if (!near) {place();continue;}
        // The catch steps clear first. The two locking jaws return to
        // opposite sides of the seam as the motor settles.
        const float lift=std::min(1.f,gap*8.f);
        r.box(edge+side*.209f,1.04f,at,.185f,.785f,.273f,ink);
        place();
        r.box(edge+side*.209f,1.175f,at,.063f,.42f,.302f,signal,1);
        place(0,lift*.11f);
        for(float y:{.524f,2.458f}){
            r.box(edge+side*.201f,y,at,.347f,.274f,.264f,steel);
            r.box(edge+side*.126f,y+.097f,at,.181f,.074f,.283f,ink);
        }
        place(lift*.167f);
        if (wood) {
            for(float z:{at-.143f,at+.143f}){
                r.beam({x-side*.511f,.31f,z},{x+side*.683f,2.646f,z},.048f,ink);
                r.beam({x-side*.492f,.364f,z},{x+side*.673f,2.647f,z},.026f,rust);
            }
        } else {
            r.box(x+side*.084f,1.43f,at,.797f,.507f,.247f,ink);
            for(int k=0;k<4;++k)
                r.box(x+side*.084f,1.46f+k*.117f,at,.682f,.056f,.261f,steel);
            r.box(x+side*.03f,2.399f,at,.699f,.149f,.253f,ink);
            for(int k=0;k<3;++k) {
                bool lit=!moving || k==int(gap*3.99f)%3;
                r.box(x+side*(.22f*k-.19f),2.436f,at,.174f,.074f,.269f,
                      lit?(moving?signal:door.room==0?pink:gold):steel,lit?1:0);
            }
            for(float z:{at-.137f,at+.137f})
                for(int k=0;k<4;k++){
                    float u=edge+side*(.423f+k*.26f);
                    r.beam({u,.137f,z},{u+.119f*side,.332f,z},.037f,Color{.802f,.514f,.25f});
                }
        }
        place();
    }
}
} // namespace dc
