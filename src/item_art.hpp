#pragma once
#include "render.hpp"

namespace dc {
// This is purely a visual vocabulary. It never changes a price, slot or save.
inline constexpr int groupCount = 12;
inline constexpr const char *groupName[groupCount] = {
    "MEDICAL", "PROVISIONS", "LIGHTING", "PACKS", "ARMOUR", "WEAPONS + AMMO", "TECH", "SALVAGE", "CONTRACTS", "SPECIMENS", "PAPERS", "KEYS"};
inline constexpr int itemGroup(Item k) {
    if (medical(k))
        return 0;
    if (k == Water || k == Ration)
        return 1;
    if ((k >= Flare && k <= NightGlass) || k == FlareBulb)
        return 2;
    if (isPack(k) || k == Webbing)
        return 3;
    if ((k >= Shell && k <= Carapace) || k == Liner)
        return 4;
    if (isFrame(k) || isAmmo(k))
        return 5;
    if (k == Cell || isModule(k) || (k>=FogCapsule && k<=TanglePad))
        return 6;
    if ((k >= Cable && k <= Pearl) || k == Cassette || k == Credits)
        return 7;
    if (specimen(k)) return 9;
    if (scrap(k)) return 10;
    if (component(k)) return 7;
    if (roomKey(k)) return 11;
    if ((k >= Recording && k <= BlackBox) || k == Coil || k == Idol || k == RedReel || k == DiverBell)
        return 8;
    return -1;
}
inline constexpr Color groupColour(int group) {
    constexpr Color colours[groupCount] = {{.22f, 1.f, .72f},   {1.f, .846f, .307f},   {.721f, 1.f, .351f},
                                           {1.f, .567f, .265f}, {.694f, .563f, 1.f},   {1.f, .307f, .336f},
                                           {.278f, .807f, 1.f}, {.671f, .724f, .773f}, {1.f, .325f, .742f}, {.77f, .96f, .18f},
                                           {.98f, .78f, .62f}, {1.f,.72f,.22f}};
    return group >= 0 && group < groupCount ? colours[group] : gray;
}
inline constexpr Color itemColour(Item k) {
    return groupColour(itemGroup(k));
}
} // namespace dc
