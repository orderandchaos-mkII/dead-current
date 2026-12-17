#pragma once
#include "gear.hpp"

namespace dc {
// A deliberate mid-raid test fixture for transfers, modules, full belts
// and screenshots. A fresh runner is tested separately in firstRaid().
inline void equipWorkshopTest(Profile &p) {
    p=Profile{};
    p.stash={};
    p.gear=Loadout{};
    auto &stash=p.stash;
    auto &gear=p.gear;
    gear.arms[Sling].frame = Lumen;
    gear.arms[Sling].parts[0] = Prism;
    gear.arms[Sling].parts[4] = Torch;
    gear.worn[Rig - Head] = Webbing;
    gear.worn[Backpack - Head] = Courier;
    std::copy(gear.quick.begin(), gear.quick.end(), gear.cells.begin());
    for (Item k : {Flux, Hush, Vesper, Kite, Shell, Weave, Survey, Torch, Liner,
                   Bandage, Trauma, Stim, Salts, Glowstick, Flare, Cell, Water, Ration, Patch})
        stash[k]++;
    stash[Bandage] = 3;
    stash[Glowstick] = 2;
    for (Item k : {Antiserum,FogCapsule,EchoLure,FlareBulb,TanglePad}) stash[k]++;
    gear.set(9,LumenShard,false,0,24);
    stash[LumenShard]=36;
    stash[VesperRibbon]=54;
    stash[KiteSpark]=32;
    stash.arrange();
}
} // namespace dc
