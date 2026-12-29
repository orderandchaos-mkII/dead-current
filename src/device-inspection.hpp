#pragma once
#include "device-fit.hpp"

namespace dc::fit {
// The workbench and the web rig exporter both read these landmarks. Travel
// is measured in model units before conversion to the viewer's axes.
inline const char *seat(Item frame,int slot) {
    constexpr const char *names[partCount]={"Upper rail","Core socket","Muzzle ring","Chip port",
        "Side rail","Grip panels","Lower rail","Stock socket","Barrel sleeve","Front well","Induction chamber"};
    if(slot==9) {
        if(isSidearm(frame))return "Grip well";
        if(frame==Shrike)return "Rear well";
    }
    return names[slot];
}
inline constexpr const char *standard[partCount]={
    "Iron sights","Integral core","Bare muzzle","No chip","Clear rail",
    "Factory grip","Handguard","No stock","Standard barrel","Standard mag","Standard coil"
};
inline V3 pin(Item frame,int slot) {
    const auto &m=layout(frame);
    switch(slot) {
        case 0: return {0,railTop,62};
        case 1: return {-84,-4,68};
        case 2: return {0,0,m.thread};
        case 3: return {isSidearm(frame)?-72.f:-85.f,4,-33};
        case 4: return laserMount(frame)+V3{36,0,54};
        case 5: return handleJoint().at({-33,-78,0})+V3{0,0,m.trigger};
        case 6: return {0,railBottom,m.fore};
        case 7: return {-36,-40,-72-m.tail};
        case 8: return stubSeat(frame);
        case 9: return heel(Kit{frame}).origin;
        case coilSlot: return {0,0,coilStart(frame)+coilLength*.5f};
        default:return {};
    }
}
// On a rail, both jaws must release before the shoe can lift. The lower
// shoe is upside down. Use each face's actual side for both orientations.
constexpr float release=.22f, jawOpening=14;
inline V3 travel(Item frame,int slot) {
    switch(slot) {
        case 0: return {0,165,0};
        case 1: return {-158,0,0};
        case 2: return {0,0,210};
        case 3: return {-152,114,-45};
        case 4: return {-170,97,60};
        case 5: return {-110,-68,-32};
        case 6: return {0,-146,0};
        case 7: return {0,0,-165};
        case 8: return {0,0,100};
        case 9: return feedTravel(frame)+V3{0,-85,0};
        case coilSlot: return {192,0,0}; // Straight out through the open side.
        case Feed: return feedTravel(frame);
        default: return {};
    }
}
// Separate whole faces, keeping local paint and normals intact. The iron
// sights stay on an unscoped frame and shells stay in their chambers.
template<class Vertices>
void separate(Vertices &data,const Kit &kit,const Sections &parts,float amount) {
    if(amount<=0)return;
    for(int s=0;s<=Feed;s++) {
        if(s==Body || (s==Feed ? isShotgun(kit.frame) : kit.parts[s]==None && s!=coilSlot))continue;
        const auto range=parts[s];
        const bool paired=s==5 || (s==1 && (kit.has(Drum)||kit.has(Reservoir)));
        const bool rail=s==0 || s==6;
        const auto jaw=parts.jaws[s==6];
        const float lift=rail?std::max(0.f,(amount-release)/(1-release)):amount;
        const auto delta=travel(kit.frame,s)*(.001f*lift);
        const float open=.001f*jawOpening*std::min(1.f,amount/release);
        for(size_t i=range.first;i<range.last;i+=3) {
            auto d=delta;
            if(paired && data[i].p.x>0)d.x=-d.x;
            if(rail && i>=jaw.first && i<jaw.last)d.x+=data[i].p.x>0?open:-open;
            for(int j=0;j<3;j++)data[i+j].p=data[i+j].p+d;
        }
    }
}
} // namespace dc::fit
