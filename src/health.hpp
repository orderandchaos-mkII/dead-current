#pragma once
#include "gear.hpp"
#include <cmath>

namespace dc {
// Zero is the wire value for automatic targeting. Every other value names a
// part in the same order in the HUD, raid commands and authoritative state.
enum class Zone : uint8_t { Auto, Head, Chest, Abdomen, LeftArm, RightArm, LeftLeg, RightLeg };
enum class Bleed : uint8_t { None, Light, Heavy };
constexpr int zoneCount = 7;
constexpr int zoneIndex(Zone z) { return int(z) - 1; }
constexpr bool namedZone(int i) { return i > 0 && i <= zoneCount; }
constexpr bool treatment(Item k) { return k == Bandage || k == Trauma || k == Patch; }
constexpr Zone zoneAt(int i) { return Zone(i + 1); }
inline constexpr const char *zoneNames[] = {"Head", "Chest", "Abdomen", "Left arm", "Right arm", "Left leg", "Right leg"};
inline constexpr uint8_t zoneMax[] = {60, 140, 90, 70, 70, 85, 85};
constexpr int maxHealth = [] { int n=0; for(auto cap:zoneMax)n+=cap; return n; }();
static_assert(maxHealth==600);
constexpr int bleedPeriod(Bleed b) { return b == Bleed::Heavy ? 20 : b == Bleed::Light ? 120 : 0; }

struct Health {
    // Fracture flags only apply to the four extremities. HP and bleeding
    // are separate so patching a region cannot silently mend a break.
    uint8_t breaks=0;
    // Separate clocks mean treating one injury never delays the others.
    std::array<uint8_t, zoneCount> hp{zoneMax[0], zoneMax[1], zoneMax[2], zoneMax[3], zoneMax[4], zoneMax[5], zoneMax[6]};
    std::array<Bleed, zoneCount> bleed{};
    std::array<uint8_t, zoneCount> clock{};
    bool valid() const {
        if (breaks&~0x78u) return false;
        for (int i = 0; i < zoneCount; ++i)
            if (hp[i] > zoneMax[i] || bleed[i] > Bleed::Heavy || clock[i] > bleedPeriod(bleed[i]) ||
                bool(clock[i]) != (bleed[i] != Bleed::None)) return false;
        return true;
    }
    Bleed worst() const { return *std::max_element(bleed.begin(), bleed.end()); }
    bool bleeding() const { return worst() != Bleed::None; }
    int wounds(Bleed b) const { return int(std::count(bleed.begin(), bleed.end(), b)); }
    bool critical() const { return !hp[0] || !hp[1]; }
    int total() const {
        int sum=0;
        for (auto value:hp) sum+=value;
        return sum;
    }
    int vitality() const { return critical() ? 0 : total(); }
    bool danger() const { return impaired(Zone::Head) || impaired(Zone::Chest) || total()<=maxHealth/4; }
    bool impaired(Zone z) const {
        if (!namedZone(int(z))) return false;
        const int i = zoneIndex(z);
        return hp[i] * 4 <= zoneMax[i];
    }
    bool fractured(Zone z) const {
        return namedZone(int(z)) && (breaks&(1u<<zoneIndex(z)));
    }
    void fracture(Zone z) {
        if (z>=Zone::LeftArm && z<=Zone::RightLeg) breaks|=uint8_t(1u<<zoneIndex(z));
    }
    // Two bits per leg on the wire. A destroyed limb limps like a fracture.
    int severity(Zone z) const {
        return !namedZone(int(z)) ? 0 : (!hp[zoneIndex(z)] || fractured(z)) ? 3 :
               bleed[zoneIndex(z)]==Bleed::Heavy ? 2 : impaired(z) ? 1 : 0;
    }
    uint8_t gait() const { return uint8_t(severity(Zone::LeftLeg) | (severity(Zone::RightLeg)<<2)); }
    int legs() const { return (severity(Zone::LeftLeg)>0)+(severity(Zone::RightLeg)>0); }
    int arms() const { return (severity(Zone::LeftArm)>0)+(severity(Zone::RightArm)>0); }
    float penalty(Zone z) const {
        constexpr float weight[]={0,.19f,.24f,.45f};
        return weight[severity(z)];
    }
    float armLoad() const {return penalty(Zone::LeftArm)+penalty(Zone::RightArm);}
    float legLoad() const {return penalty(Zone::LeftLeg)+penalty(Zone::RightLeg);}
    float pace() const {
        return std::max(.32f,1-legLoad()-.19f*armLoad());
    }
    float instability() const {return armLoad()+.46f*legLoad();}
    float jumpScale() const { return 1-.66f*legLoad(); }
    int strain(Zone leg) const {
        constexpr int cost[]={0,2,3,6};
        return cost[severity(leg)];
    }

    // Systemic loss draws from the best preserved part first. A one-point
    // head or chest can hold on during a retreat, but another direct hit
    // is always lethal. Integer cross-products keep ties stable on the wire.
    int drain(int amount) {
        int lost=0;
        while (lost<amount && !critical()) {
            int best=-1;
            for (int i=zoneCount-1;i>=0;--i) {
                if (!hp[i] || (i<2 && hp[i]==1)) continue;
                if (best<0 || hp[i]*zoneMax[best]>hp[best]*zoneMax[i]) best=i;
            }
            if (best<0) best=1; // only the final two vital points remain
            --hp[best];
            ++lost;
        }
        return lost;
    }
    int injure(Zone z, float amount, bool openWound=true) {
        if (!namedZone(int(z)) || !std::isfinite(amount) || amount<=0 || critical()) return 0;
        const int i=zoneIndex(z);
        const int hit=std::max(1,int(std::round(std::min(amount,2.f*maxHealth))));
        const int direct=std::min(hit,int(hp[i]));
        hp[i]-=direct;
        if (critical()) return direct;
        // A graze never turns a cut into a haemorrhage. Only a major hit
        // or a deep second wound that destroys the part can do that.
        if (openWound) {
            const bool major=hit>=55 || (hit>=38 && !hp[i] && bleed[i]!=Bleed::None);
            const Bleed next=major ? Bleed::Heavy : hit>=18 ? Bleed::Light : Bleed::None;
            if (next>bleed[i]) {
                bleed[i]=next;
                int period=bleedPeriod(next);
                clock[i]=uint8_t(clock[i] ? std::min(period,int(clock[i])) : period);
            }
        }
        if (hit==direct) return direct;
        // A destroyed limb can't be used as an infinite shield.
        const float transfer=i==2 ? 1.2f : i<=4 ? .7f : 1.f;
        return direct+drain(std::max(1,int(std::round((hit-direct)*transfer))));
    }
    int tick(uint8_t *sources=nullptr) {
        if (sources) *sources=0;
        int loss=0;
        for (int i=0;i<zoneCount;++i) {
            if (clock[i] && --clock[i]==0) {
                if (drain(1)) {
                    ++loss;
                    if (sources) *sources|=uint8_t(1u<<i);
                }
                clock[i]=uint8_t(bleedPeriod(bleed[i]));
            }
        }
        return loss;
    }
    bool canTreat(Item k,Zone z) const {
        if (critical() || !treatment(k) || !namedZone(int(z))) return false;
        const int i=zoneIndex(z);
        const bool cut=bleed[i]!=Bleed::None;
        if (k==Bandage) return cut;
        if (k==Trauma) return cut || fractured(z) || hp[i]<zoneMax[i];
        return hp[i] && hp[i]<zoneMax[i];
    }
    // The server picks again on receipt. Control bleeding first, then
    // stabilise a vital region, restore function and finally refill HP.
    Zone choose(Item k) const {
        int best=0;
        Zone target=Zone::Auto;
        for (int i=0;i<zoneCount;++i) {
            const auto z=zoneAt(i);
            if (!canTreat(k,z)) continue;
            int score=zoneMax[i]-hp[i];
            if (k!=Patch) score+=1000*int(bleed[i]);
            if (i<2 && impaired(z)) score+=600;
            if (k==Trauma && (!hp[i] || fractured(z))) score+=300;
            if (score>best) {
                best=score;
                target=z;
            }
        }
        return target;
    }
    bool treat(Item k,Zone z) {
        if (!canTreat(k,z)) return false;
        const int i=zoneIndex(z);
        if (k==Bandage && bleed[i]==Bleed::Heavy) {
            bleed[i]=Bleed::Light;
            clock[i]=uint8_t(bleedPeriod(Bleed::Light));
            return true;
        }
        if (k==Trauma) breaks&=uint8_t(~(1u<<i));
        if (hp[i]) hp[i]=uint8_t(std::min(int(zoneMax[i]),hp[i]+restore(k)));
        else if (k==Trauma) hp[i]=15;
        if (k!=Patch) {
            bleed[i]=Bleed::None;
            clock[i]=0;
        }
        return true;
    }
    static int restore(Item k) { return k==Trauma ? 70 : k==Bandage ? 12 : k==Patch ? 40 : 0; }
};
static_assert(sizeof(Health) == 22);
} // namespace dc
