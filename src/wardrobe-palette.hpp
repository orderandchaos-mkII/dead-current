#pragma once
#include "wardrobe.hpp"
#include "vec3.hpp"

namespace dc::wear {
inline constexpr V3 swatches[Dyes]={
    {},{.126f,.137f,.181f},{.91f,.86f,.69f},{.67f,.105f,.145f},{.98f,.59f,.094f},
    {.32f,.415f,.237f},{.093f,.54f,.57f},{.19f,.315f,.72f},{.544f,.265f,.734f},{.95f,.167f,.423f}
};
struct Palette {V3 fabric,contrast,trim,glass;};
inline constexpr Palette palettes[Lines]={
    {{.144f,.385f,.414f},{.14f,.149f,.24f},{.94f,.204f,.31f},{.125f,.92f,.91f}},
    {{.95f,.315f,.123f},{.136f,.169f,.244f},{.95f,.78f,.47f},{.37f,.95f,.87f}},
    {{.056f,.515f,.535f},{.117f,.236f,.269f},{.828f,.945f,.815f},{1.f,.572f,.158f}},
    {{.224f,.278f,.512f},{.129f,.138f,.215f},{.934f,.17f,.262f},{.23f,.66f,1.f}},
    {{.612f,.314f,.68f},{.28f,.203f,.399f},{.26f,.984f,.862f},{.988f,.25f,.551f}},
    {{.833f,.466f,.106f},{.366f,.201f,.157f},{.994f,.764f,.234f},{.95f,.31f,.084f}},
    {{.756f,.821f,.844f},{.123f,.142f,.207f},{.9f,.121f,.471f},{.47f,.993f,.946f}}
};
inline V3 dye(int line,int part,int colour) {
    if(colour)return swatches[colour];
    const auto &p=palettes[line];
    if(part==Goggles)return p.glass;
    if(part==Boots || part==Trousers || part==Mask)return p.contrast;
    return p.fabric;
}
inline V3 dyed(const Outfit &s,int part){return dye(s.line(part),part,s.dye(part));}
inline constexpr V3 issueCloth[raiderCount]={
    {.108f,.48f,.46f},{.806f,.324f,.448f},{.94f,.567f,.089f},
    {.34f,.318f,.734f},{.417f,.671f,.527f}
};
// Satchel, Courier, Survey, Hauler. The far ragdoll uses the same
// dimensions and colours as the fitted model.
struct PackShape {float level,half,width,depth;V3 cloth;};
inline constexpr PackShape bags[]={
    {.315f,.135f,.151f,.065f,{.609f,.355f,.18f}},
    {.51f,.202f,.18f,.098f,{.334f,.404f,.213f}},
    {.564f,.23f,.184f,.114f,{.205f,.413f,.493f}},
    {.493f,.277f,.21f,.137f,{.362f,.274f,.259f}}
};
inline constexpr V3 trouserCloth[raiderCount]={
    {.122f,.136f,.245f},{.386f,.284f,.451f},{.115f,.102f,.148f},{.478f,.428f,.329f},{.293f,.473f,.379f}
};
inline constexpr V3 bootCloth[raiderCount]={
    {.137f,.124f,.18f},{.284f,.206f,.212f},{.163f,.223f,.204f},{.501f,.334f,.198f},{.235f,.18f,.209f}
};
// Resolve the chosen garment independently of the face or voice. The
// same cut and colour feed both third-person arms and the view weapon.
struct Sleeves {
    int cut,jacket,issue,armwear;
    V3 cloth;
    Sleeves(const Outfit &style={},int npc=-1):
        cut(style.line(Coat)),jacket(style.line(Jacket)),issue(npc<0?style.torso():npc),
        armwear(style.choice(Armwear)),
        cloth(cut?dyed(style,Coat):jacket?dyed(style,Jacket):issueCloth[issue]) {}
};
} // namespace dc::wear
