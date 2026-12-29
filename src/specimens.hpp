#pragma once
#include "gear.hpp"

namespace dc {
// A specimen may be sold, retained for research, or risked immediately.
// These definitions drive both inventory text and fixed-step simulation.
enum class Benefit : uint8_t {
    Mend, Clot, Purge, Pace, Wind, Focus, Sight, Strength, Guard, Heat, Echo, Count
};
constexpr int benefits=int(Benefit::Count);
struct Dose {
    Benefit benefit=Benefit::Count;
    int seconds=0;
};
struct BenefitInfo {
    const char *name;
    const char *use;
};
inline constexpr BenefitInfo benefitInfo[]={
    {"MEND",     "Repairs injured tissue over time"},
    {"CLOT",     "No bleed loss, then double for 20s"},
    {"PURGE",    "Clears venom and blocks new venom"},
    {"PACE",     "Move 18% faster on foot"},
    {"WIND",     "Half sprint drain, faster recovery"},
    {"FOCUS",    "Cuts weapon sway by 70%"},
    {"SIGHT",    "Extra zoom through iron sights"},
    {"STRENGTH", "Carry 120 kg at half the load"},
    {"GUARD",    "20% less direct impact damage"},
    {"HEAT",     "See exposed body heat in the dark"},
    {"ECHO",     "Pulses mark nearby moving enemies"}
};
static_assert(std::size(benefitInfo)==benefits);
constexpr Dose doseFor(int k) {
    using B=Benefit;
    switch(k) {
    case SplitJaw:       return {B::Pace,30};
    case RaspHock:       return {B::Wind,75};
    case GallBladder:    return {B::Clot,40};
    case VeninFang:      return {B::Purge,90};
    case HaloEye:        return {B::Sight,75};
    case HaloFilament:   return {B::Focus,60};
    case SumpMucus:      return {B::Mend,15};
    case CankerBladder:  return {B::Clot,75};
    case ChoirLarynx:    return {B::Mend,40};
    case ChoirReed:      return {B::Echo,16};
    case OperatorCord:   return {B::Focus,75};
    case OperatorNode:   return {B::Heat,30};
    case ListenerHorn:   return {B::Echo, 8};
    case ListenerDrum:   return {B::Focus,90};
    case HartAntler:     return {B::Pace,45};
    case HartHeart:      return {B::Wind,120};
    case PorterTendon:   return {B::Strength,180};
    case PorterDisc:     return {B::Guard,40};
    case BellClapper:    return {B::Guard,25};
    case BellYoke:       return {B::Strength,210};
    case MothWing:       return {B::Heat,20};
    case MothAntenna:    return {B::Sight,120};
    case TollThumb:      return {B::Clot,60};
    case TollGland:      return {B::Pace,60};
    case NegativeLens:   return {B::Echo,12};
    case NegativePetal:  return {B::Heat,35};
    case KilnRib:        return {B::Guard,30};
    case KilnLung:       return {B::Wind,90};
    case NerveWhorl:     return {B::Focus,45};
    default:             return {};
    }
}
constexpr bool completeDoses() {
    for(int k=0;k<Count;++k)
        if(specimen(k)!=(doseFor(k).seconds>0 && doseFor(k).benefit<Benefit::Count))return false;
    return true;
}
static_assert(completeDoses());
// Frame zero is idle. The two contractions share their timing with the
// mouth jet, impact sounds and the player's first-person weapon motion.
constexpr int scentDelaySeconds=20;
constexpr int heaveFrames=168, firstHeave=34, secondHeave=88;
struct Metabolism {
    std::array<uint16_t,benefits> remaining{}; // Fixed 60 Hz clocks, local player only.
    uint16_t rebound=0;
    uint8_t pause=0, odour=0; // 1..100 is live, 101 means delayed.
    int left(Benefit b) const {return remaining[int(b)];}
    bool has(Benefit b) const {return left(b)>0;}
    bool valid() const {
        if(pause>heaveFrames || odour>101 || rebound>20*60 || (rebound && has(Benefit::Clot)))return false;
        for(auto n:remaining)if(n>210*60)return false;
        return true;
    }
    bool accepts(Benefit b) const {return b<Benefit::Count && !has(b) && !(b==Benefit::Clot && rebound);}
    int blockedFor(Benefit b) const {
        return std::max({int(pause),left(b),b==Benefit::Clot ? int(rebound) : 0});
    }
    void start(Dose d) {remaining[int(d.benefit)]=uint16_t(d.seconds*60);}
    void tick() {
        if(pause)--pause;
        if(rebound)--rebound;
        if(left(Benefit::Clot)==1)rebound=20*60;
        for(auto &n:remaining)if(n)--n;
    }
};
} // namespace dc
