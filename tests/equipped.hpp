#pragma once
#include "gear.hpp"

namespace dc {
// A 24 kg field kit with an open sling and the whole cargo grid free.
inline void equipHeavyTest(Loadout &gear) {
    gear.worn={Visor,Carapace,Webbing,gear.wear(Backpack)};
    gear.armourMod=Liner;
    gear.arms[Back]={Keel};
    gear.arms[Holster]={Morrow};
    gear.active=Back;
    for (int i=0;i<pocketCount;++i) gear.set(i,Water,false,0,i==3?1:2);
}

// A deliberate mid-raid test fixture for transfers, modules, full belts
// and screenshots. A fresh runner is tested separately in firstRaid().
inline void equipWorkshopTest(Profile &p) {
    p=Profile{};
    p.emptyStash();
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
    stash[Credits]=200;
    stash.arrange();
}
} // namespace dc
