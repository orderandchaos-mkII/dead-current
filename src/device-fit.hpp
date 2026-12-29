#pragma once
#include "device-pose.hpp"

namespace dc::fit {
// Local drawing coordinates. Positive Z points towards the emitter. The
// body, optional layers and animated hands all use these same landmarks.
struct FrameMount {
    float tip, thread, muzzle, fore, trigger, slide, feed, heelY, bolt, rail, deck;
    float tail=0; // extra body behind the feed, including the display and stock sockets
};
inline constexpr FrameMount mounts[frameCount]={
    // post  nose  end  fore  grip  stroke  magazine   bolt  side  top
    { 418,   502,  502, 352,  -16,    53,  184,-226,  224,  281,  56}, // Lumen
    { 398,   490,  490, 350,  -16,    45,  182,-222,  218,  281,  54}, // Vesper
    { 221,   309,  309,   0,    0,    38,    0,-222,   43,   94,  51}, // Kite
    { 650,   738,  738, 383,  -16,   104,  187,-206,  274,  334,  59}, // Keel
    { 427,   516,  516, 389,  160,    44,   10,-222,  232,  291,  60,67}, // Shrike
    { 298,   355,  355,   0,    0,    65,    0,-222,   54,  120,  58}, // Morrow
    { 557,   651,  651, 440,  -16,   108,    0,   0,  206,  293,  59}, // Breaker
    { 342,   431,  431, 313,  -16,     0,    0,   0,    0,  241,  56}  // Toll
};
constexpr const FrameMount &layout(Item frame) {return mounts[frameIndex(frame)];}
// All four receivers take the same 154 mm cartridge between two fixed collars.
constexpr float coilStart(Item frame) {
    return frame==Lumen?226.f:frame==Vesper?194.f:frame==Keel?270.f:282.f;
}
constexpr float coilLength=154.f;
constexpr float railTop=81, railBottom=-100, laserGlass=141, extension=156;
constexpr V3 laserMount(Item frame) {
    const float z=layout(frame).rail;
    return isSidearm(frame)?V3{-103,-21,z}:V3{-114,13,z};
}
constexpr float chargerX(Item frame) {return isSidearm(frame)?-79.f:-95.f;}
// Shoulder in the emitter artwork. All six long frames use the same
// stepped sleeve, including the wide pair of emitters on the Toll.
constexpr V3 stubSeat(Item frame) {
    switch(frame) {
        case Lumen:   return {0,0,477};
        case Vesper:  return {0,0,469};
        case Keel:    return {0,-8,712};
        case Shrike:  return {0,0,488};
        case Breaker: return {0,-7.5f,626};
        case Toll:    return {0,0,405};
        default:      return {};
    }
}

// The rail is fixed to the part being held. A tilted Rake and a straight
// Post have the same rail shoe but a different wrist and finger basis.
inline WeaponJoint foreJoint(const Kit &kit) {
    const bool angled=kit.has(Rake);
    return WeaponJoint::pose({0,railBottom-12,layout(kit.frame).fore+(angled?27.f:0.f)},0,angled?.425f:0);
}
inline WeaponJoint handleJoint() {
    return WeaponJoint::pose({0,-53,33},0,cellPitch);
}
inline WeaponJoint heel(const Kit &kit) {
    const auto &m=layout(kit.frame);
    // Every removable pack ends on a level plate. Each extension has
    // a different shoulder above its own origin.
    const float inset=kit.has(QuickMag)?19:kit.has(WellMag)?18:kit.has(SpineMag)?30:kit.has(HeelMag)?10:0;
    if(isSidearm(kit.frame))
        return WeaponJoint::pose({0,m.heelY-inset,33+(m.heelY+53)*std::tan(cellPitch)});
    return WeaponJoint::pose({0,m.heelY-inset,m.feed});
}
// Ranges in the native triangle stream. Attachment ranges use Kit::parts
// indices. The art exporter and fit checks can inspect a live pose without
// storing any extra data on the draw vertices.
enum Group { Body=partCount, Feed, Right, Left, Groups };
struct Range {size_t first=0,last=0;};
struct Sections : std::array<Range,Groups> {
    std::array<Range,2> jaws{}; // subranges of the upper and lower shoes
};
Sections inspect(Renderer &,const Kit &,const DevicePose &,const Gait &gait={},bool hands=true);

constexpr float wellMouth=-111, wellRoof=-76;
constexpr float pistolMouth=-148, pistolRoof=-15;
} // namespace dc::fit
