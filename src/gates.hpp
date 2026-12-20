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
    const auto first=r.data.size();
    const float at=door.z;
    const Color panel=wood?Color{.438f,.247f,.148f}:
        door.room==3?Color{.224f,.352f,.316f}:Color{.292f,.345f,.411f};
    const bool moving=bits.remaining(i)>0;
    const Color signal=moving?(open(bits,i)?mint:gold):orange;
    for(float side : {-1.f,1.f}){
        const float edge=door.x+1.6f*gap*side;
        const float x=edge+side*.8f;
        r.box(x,0,at,1.6f,2.9f,.216f,ink);
        r.box(x,.066f,at,1.458f,2.749f,.238f,panel,wood?3:13);
        r.box(x,.108f,at,1.514f,.265f,.256f,ink);
        r.box(x,2.126f,at,1.528f,.167f,.251f,wood?steel:rust);
        r.box(edge+side*.051f,.02f,at,.098f,2.853f,.26f,ink);
        if (!near) continue;
        // The catch steps clear first. The two locking jaws return to
        // opposite sides of the seam as the motor settles.
        const float lift=std::min(1.f,gap*8.f);
        r.box(edge+side*.209f,1.04f,at,.185f,.785f,.273f,ink);
        r.box(edge+side*.209f,1.175f+lift*.11f,at,.063f,.42f,.302f,signal,1);
        for(float y:{.524f,2.458f}){
            r.box(edge+side*(.201f+lift*.167f),y,at,.347f,.274f,.264f,steel);
            r.box(edge+side*(.126f+lift*.167f),y+.097f,at,.181f,.074f,.283f,ink);
        }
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
    }
    // Build the mechanism in its reference frame and turn both leaves
    // together. The aperture and collision share this exact opening width.
    const float ground=elevation(door,bits);
    for(size_t i=first;i<r.data.size();++i){
        auto &v=r.data[i];
        v.p.y+=ground;
        const float along=(v.p.x-door.x)*(door.width/3.2f),deep=v.p.z-door.z;
        if(door.crosswise){
            v.p.x=door.x-deep;v.p.z=door.z+along;
            v.n={-v.n.z,v.n.y,v.n.x};
        }else v.p.x=door.x+along;
    }
}
} // namespace dc
