#pragma once
#include "health.hpp"

namespace dc {
// Only injuries and the owner’s species counts reach the after-action
// record. No attacker names, gear data or coordinates.
enum class Harm : uint8_t { Shard, Ribbon, Spark, Blow, Lash, Bite, Energy, Bile,
                           Venom, Fall, Light, Heavy, Exhaustion, Cinder, Lace, Wisp, Song, Fist, Grip, Stock, Strain, Portal, Count };
inline constexpr const char *harmNames[]={
    "Shard","Ribbon","Spark","Impact","Lash","Bite","Energy","Bile",
    "Venom","Fall","Light bleed","Heavy bleed","Depletion","Cinder","Lace","Wisp","Choir","Fist","Pistol butt","Stock","Jump strain","Portal arc"
};
constexpr int harmCount=int(Harm::Count);
static_assert(std::size(harmNames)==harmCount);
enum class End : uint8_t { Live, Extracted, Killed, TimedOut, Abandoned, Consumed };
struct Report {
    // Row seven is reserved for whole-body loss (depletion, unlocated venom).
    std::array<std::array<float,harmCount>,zoneCount+1> loss{};
    // Only lethal contributions by the owner. A looted item proves no kill.
    std::array<uint16_t,huntKinds> horrorKills{};
    int huntTotal() const {
        int total=0;
        for(auto kills:horrorKills)total+=kills;
        return total;
    }
    int started=0, duration=0;
    int credits=0; // Total carried on exit, including cash that stayed packed.
    End outcome=End::Live;
    uint8_t district=0, role=0;
    Zone venom=Zone::Auto;
    void add(Zone zone,Harm cause,float amount) {
        if (cause>=Harm::Count || zone>Zone::RightLeg || outcome!=End::Live ||
            !std::isfinite(amount) || amount<=0) return;
        loss[zone==Zone::Auto ? zoneCount : zoneIndex(zone)][int(cause)]+=amount;
    }
    float total(int i) const {
        float sum=0;
        for (float v:loss[i]) sum+=v;
        return sum;
    }
    float total() const {
        float sum=0;
        for(int i=0;i<=zoneCount;i++) sum+=total(i);
        return sum;
    }
    float bleeds() const {
        float sum=0;
        for (const auto &row:loss) sum+=row[int(Harm::Light)]+row[int(Harm::Heavy)];
        return sum;
    }
};

// Tuning for the three fictional charge families. Fallen distance and
// damage actually taken matter. A glancing point of wear is never a break.
constexpr Harm chargeHarm(Item type) {
    switch (type) {
    case LumenShard: return Harm::Shard;
    case VesperRibbon: return Harm::Ribbon;
    case KiteSpark: return Harm::Spark;
    case LumenCinder: return Harm::Cinder;
    case VesperLace: return Harm::Lace;
    case KiteWisp: return Harm::Wisp;
    default: return Harm::Blow;
    }
}
inline float fractureChance(Harm cause,float amount) {
    if (amount<9) return 0;
    switch (cause) {
    case Harm::Shard: return std::min(.64f,.27f+.007f*(amount-9));
    case Harm::Ribbon:return std::min(.23f,.085f+.0035f*(amount-9));
    case Harm::Spark: return std::min(.12f,.025f+.002f*(amount-9));
    case Harm::Cinder:return std::min(.75f,.36f+.008f*(amount-9));
    case Harm::Lace: return std::min(.18f,.06f+.003f*(amount-9));
    case Harm::Wisp: return std::min(.08f,.018f+.001f*(amount-9));
    case Harm::Fall: return std::clamp((amount-9)*.032f,0.f,1.f);
    case Harm::Blow: return std::clamp((amount-25)*.008f,0.f,.32f);
    default: return 0;
    }
}
} // namespace dc
