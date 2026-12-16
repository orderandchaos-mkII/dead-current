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
inline constexpr uint8_t zoneMax[] = {45, 85, 65, 55, 55, 65, 65};
constexpr int bleedPeriod(Bleed b) { return b == Bleed::Heavy ? 30 : b == Bleed::Light ? 120 : 0; }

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
    // Two bits per leg on the wire. A fracture dominates a bleeding wound.
    int severity(Zone z) const {
        return !namedZone(int(z)) ? 0 : fractured(z) ? 3 :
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
        return std::max(.24f,1-legLoad()-.19f*armLoad());
    }
    float instability() const {return armLoad()+.46f*legLoad();}
    void injure(Zone z, float amount) {
        if (!namedZone(int(z)) || !std::isfinite(amount) || amount <= 0) return;
        const int i = zoneIndex(z);
        const int loss = std::max(1, int(std::round(std::min(amount, 255.f))));
        hp[i] = uint8_t(std::max(0, hp[i] - loss));
        const Bleed next = loss >= 45 || !hp[i] || (loss >= 10 && bleed[i] != Bleed::None)
                               ? Bleed::Heavy : loss >= 18 || (loss >= 8 && hp[i] * 2 < zoneMax[i])
                               ? Bleed::Light : Bleed::None;
        if (next > bleed[i]) {
            bleed[i] = next;
            int period = bleedPeriod(next);
            clock[i] = uint8_t(clock[i] ? std::min(period, int(clock[i])) : period);
        }
    }
    int tick(uint8_t *sources=nullptr) {
        if (sources) *sources=0;
        int loss = 0;
        for (int i = 0; i < zoneCount; ++i)
            if (clock[i] && --clock[i] == 0) {
                ++loss;
                if(sources)*sources|=uint8_t(1u<<i);
                clock[i] = uint8_t(bleedPeriod(bleed[i]));
            }
        return loss;
    }
    // Prefer the worst bleed this supply can stop, then a critical part,
    // then the largest deficit. The server chooses again on receipt.
    Zone choose(Item k) const {
        if (!treatment(k)) return Zone::Auto;
        int best = 0;
        Zone target = Zone::Auto;
        for (int i = 0; i < zoneCount; ++i) {
            if (k == Bandage && bleed[i] == Bleed::Heavy) continue;
            int score = zoneMax[i] - hp[i];
            if (score && i < 2 && impaired(zoneAt(i))) score += 100;
            if (k != Patch) score += 250 * int(bleed[i]);
            if (k==Trauma && fractured(zoneAt(i))) score+=200;
            if (score > best) {
                best = score;
                target = zoneAt(i);
            }
        }
        return target;
    }
    bool treat(Item k, Zone z) {
        if (!treatment(k) || !namedZone(int(z))) return false;
        const int i = zoneIndex(z);
        if ((k == Bandage && bleed[i] == Bleed::Heavy) ||
            (hp[i] == zoneMax[i] && (k == Patch || bleed[i] == Bleed::None) &&
             !(k==Trauma && fractured(z)))) return false;
        if (k==Trauma) breaks&=uint8_t(~(1u<<i));
        hp[i] = uint8_t(std::min(int(zoneMax[i]), hp[i] + restore(k)));
        if (k != Patch) {
            bleed[i] = Bleed::None;
            clock[i] = 0;
        }
        return true;
    }
    static int restore(Item k) { return k == Trauma ? 70 : k == Bandage ? 12 : k == Patch ? 40 : 0; }
};
static_assert(sizeof(Health) == 22);
} // namespace dc
