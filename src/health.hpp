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
    // Separate clocks mean treating one injury never delays the others.
    std::array<uint8_t, zoneCount> hp{zoneMax[0], zoneMax[1], zoneMax[2], zoneMax[3], zoneMax[4], zoneMax[5], zoneMax[6]};
    std::array<Bleed, zoneCount> bleed{};
    std::array<uint8_t, zoneCount> clock{};
    bool valid() const {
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
    int legs() const { return impaired(Zone::LeftLeg) + impaired(Zone::RightLeg); }
    int arms() const { return impaired(Zone::LeftArm) + impaired(Zone::RightArm); }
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
    int tick() {
        int loss = 0;
        for (int i = 0; i < zoneCount; ++i)
            if (clock[i] && --clock[i] == 0) {
                ++loss;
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
            (hp[i] == zoneMax[i] && (k == Patch || bleed[i] == Bleed::None))) return false;
        hp[i] = uint8_t(std::min(int(zoneMax[i]), hp[i] + restore(k)));
        if (k != Patch) {
            bleed[i] = Bleed::None;
            clock[i] = 0;
        }
        return true;
    }
    static int restore(Item k) { return k == Trauma ? 70 : k == Bandage ? 12 : k == Patch ? 40 : 0; }
};
static_assert(sizeof(Health) == 21);
} // namespace dc
