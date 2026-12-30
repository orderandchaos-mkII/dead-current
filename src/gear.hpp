#pragma once
#include "wardrobe.hpp"
#include "extent.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
#include <iosfwd>
#include <map>
#include <vector>

namespace dc {
// The catalogue order is shared by the item atlas and the simulation.
enum Item : uint8_t {
    Water, Ration, Patch, Cell, Cable, Motor, Tape, Circuit, Amber, Pearl, Recording, Sample, BlackBox,
    Prism, Oracle, Reservoir, Flux, Hush, Surge, Echo, Glass,
    Bandage, Trauma, Stim, Salts, Flare, Glowstick, Torch, NightGlass, Liner,
    Satchel, Courier, Survey, Hauler, Webbing, Shell, Visor, Weave, Carapace,
    Lumen, Vesper, Kite, Cassette, Coil, Idol, Antiserum, FogCapsule, EchoLure, FlareBulb, TanglePad,
    LumenShard, VesperRibbon, KiteSpark, LumenCinder, VesperLace, KiteWisp,
    SplitJaw, GallBladder, HaloEye, SumpMucus, NerveWhorl,
    RelaySlip, SpindleSlip, ColdSlip, RailSlip, ChapelSlip, DrainSlip, DredgeSlip, FerrySlip,
    RedReel, DiverBell, Keel, Shrike, Morrow, Breaker, Toll, Buck, Slug,
    Pinpoint, Horizon, Drum, Flywheel, Choke, Veil, Gyro, Cascade, Laser, Spur, Walnut,
    Rake, Post, Cradle, Strut, Lance, Stub,
    Dross, Fray, Damp, SaltShot, Aurora, Razor, Needle, Furnace, QuickMag, WellMag, SpineMag, HeelMag, Credits,
    DuskCoil, RedlineCoil,
    ChoirLarynx, OperatorCord, ListenerHorn, HartAntler, PorterTendon,
    BellClapper, MothWing, TollThumb, NegativeLens, KilnRib,
    RaspHock, VeninFang, HaloFilament, CankerBladder, ChoirReed, OperatorNode, ListenerDrum,
    HartHeart, PorterDisc, BellYoke, MothAntenna, TollGland, NegativePetal, KilnLung,
    MatLoom, MatSeal, MatSterile, MatBush, MatDriver, MatPanel, MatCloth,
    MatBrine, MatPlate, MatFilter, MatMarrow, MatTile, MatBlank, MatKelp,
    MatBraid, MatDie, MatQuartz, MatRotor, MatLamp, MatSlide, MatFlask,
    MatSnips, MatAwl, MatMeter, MatShears, MatRivet, MatScale, MatForceps,
    MatGauge, MatSpigot, MatOpticKey, MatShuttle, MatVice, RadioKey, LabKey,
    PayKey, RescueKey, TestKey, GuardKey,
    Count, None = 255
};
constexpr bool component(int k) { return k>=MatLoom && k<=MatVice; }
constexpr bool reusableTool(int k) { return k>=MatSnips && k<=MatOpticKey; }
constexpr bool roomKey(int k) { return k>=RadioKey && k<=GuardKey; }
constexpr bool questKey(int k) { return roomKey(k) && k!=PayKey && k!=GuardKey; }
enum Wear : int { Holster, Sling, Back, Head, Body, Rig, Backpack, WearCount };
// Only the two relics resolve at extraction. CR stays in physical stacks.
constexpr bool raidOnly(int k) { return k==RedReel || k==DiverBell; }
constexpr int permanentItems=Count-2;
constexpr Item permanentItem(int n) { return Item(n<RedReel ? n : n+2); }
constexpr int surfaceItems=RelaySlip; // Paper travels inside a container. It has no loose mesh.
constexpr bool scrap(int k) {return k>=RelaySlip && k<=FerrySlip;}
constexpr int clients = 6;
constexpr int pocketCount = 4, rigCount = 6, readyCount = pocketCount + rigCount;
constexpr int maxCargo = 24, cellCount = readyCount + maxCargo, keyCount = 7;
// Existing socket indices, including the magazine, are stable in builds and saves.
constexpr int coilSlot = 10;
constexpr int partCount = coilSlot + 1, headMount = 3 * partCount, chestMount = headMount + 1;
inline constexpr const char *socketNames[partCount]{
    "SIGHT","CORE","MUZZLE","CHIP","RAIL","GRIP","FOREGRIP","STOCK","BARREL","MAG","COIL"
};
constexpr float maxLoad = 60.f, boostedLoad=2*maxLoad;
constexpr float loadWarning = maxLoad * 5 / 6;
// Above 15 kg each extra kilogram has half the effect on movement,
// sprint stamina and footstep volume.
constexpr float encumbrance(float kg) {
    constexpr float lightKit = 15.f;
    return kg <= lightKit ? kg : lightKit + (kg - lightKit) * .5f;
}
constexpr int mount(int weapon, int part) { return weapon * partCount + part; }
constexpr bool isItem(int k) { return k >= 0 && k < Count; }
// The inventory, rig and sound bank share this dense order. The catalogue
// keeps its original, non-contiguous IDs across the two weapon sets.
constexpr int frameCount=8;
inline constexpr std::array<Item,frameCount> frames{Lumen,Vesper,Kite,Keel,Shrike,Morrow,Breaker,Toll};
constexpr int frameIndex(int k) {
    return k>=Lumen && k<=Kite ? k-Lumen : k>=Keel && k<=Toll ? k-Keel+3 : -1;
}
constexpr bool isFrame(int k) { return frameIndex(k)>=0; }
constexpr bool isSidearm(int k) { return k==Kite || k==Morrow; }
constexpr bool isShotgun(int k) { return k==Breaker || k==Toll; }
constexpr bool hasCoil(int k) {return k==Lumen || k==Vesper || k==Keel || k==Shrike;}
constexpr bool isCoil(int k) {return k==DuskCoil || k==RedlineCoil;}
constexpr bool usesPack(int frame) {return isFrame(frame) && !isShotgun(frame);}
// Energy is kept in sixths so three Dusk shots and two Redline shots
// consume exactly two and three units respectively, even across a refit.
constexpr int ticksPerUnit=6;
struct Winding {
    Item part;
    const char *label;
    int draw;
    float power, range, arc, interval, recoil, noise;
};
inline constexpr Winding windings[]{
    {None,        "STANDARD", 6, 1.f,  1.f,  1.f,   1.f,   1.f,   1.f},
    {DuskCoil,    "DUSK",     4, .76f, .81f, 1.16f, .87f,  .61f,  .58f},
    {RedlineCoil, "REDLINE",  9, 1.28f,1.15f,.86f,  1.35f, 1.58f, 1.21f}
};
constexpr int windingIndex(int k) {return k==DuskCoil ? 1 : k==RedlineCoil ? 2 : 0;}
constexpr bool isMagazine(int k) { return k>=QuickMag && k<=HeelMag; }
constexpr bool isAmmo(int k) { return (k>=LumenShard && k<=KiteWisp) || k==Buck || k==Slug ||
                                          (k>=Dross && k<=Furnace); }
constexpr bool packAmmo(int k) {return isAmmo(k) && k!=Buck && k!=Slug && k!=Furnace && k!=SaltShot;}
struct FrameProfile {
    Item standard=None, alternate=None;
    int capacity=0;
    float cooldown=0, reload=0;
};
inline constexpr FrameProfile frameProfiles[frameCount]{
    {LumenShard,   LumenCinder,12,.29f, 1.35f},
    {VesperRibbon, VesperLace, 18,.17f, 1.35f},
    {KiteSpark,    KiteWisp,    8,.34f, 1.35f},
    {LumenShard,   LumenCinder, 6,.73f, 1.88f},
    {VesperRibbon, VesperLace, 24,.118f,1.21f},
    {KiteSpark,    KiteWisp,    7,.47f, 1.49f},
    {Buck,         Slug,        5,.84f, 2.26f},
    {Buck,         Slug,        2,.36f, 1.11f}
};
constexpr FrameProfile frameProfile(int k) {
    return isFrame(k) ? frameProfiles[frameIndex(k)] : FrameProfile{};
}
constexpr Item ammoFor(int frame) { return frameProfile(frame).standard; }
constexpr Item rareAmmo(int frame) { return frameProfile(frame).alternate; }
// The order is also the direction of Shift+R. Never silently mix payloads.
constexpr std::array<Item,4> ammoTypes(int frame) {
    switch(ammoFor(frame)) {
        case LumenShard: return {Dross,LumenShard,LumenCinder,Aurora};
        case VesperRibbon: return {Fray,VesperRibbon,VesperLace,Razor};
        case KiteSpark: return {Damp,KiteSpark,KiteWisp,Needle};
        case Buck: return {SaltShot,Buck,Slug,Furnace};
        default: return {None,None,None,None};
    }
}
constexpr bool compatibleCharge(int frame,int k) {
    if(!isAmmo(k))return false;
    for(auto option:ammoTypes(frame))if(k==option)return true;
    return false;
}
constexpr bool scatterLoad(int k) {return k==SaltShot || k==Buck;}
// Stable kill counters for HT01. The Undertide withdraws and has no death event.
// A whorl is bonus salvage. Only these parts identify a particular species.
enum class HorrorKind : uint8_t {
    Rasp, Venin, Halo, Canker, Choir, Operator, Listener, Hart, Porter,
    Bell, Moth, Collector, Negative, Kiln, Count
};
constexpr int huntKinds=int(HorrorKind::Count);
using HuntRecord=std::array<uint32_t,huntKinds>;
struct Remains {
    Item common, uncommon;
    int commonChance, uncommonChance, whorlChance; // Independent percentages, including the bonus.
};
inline constexpr Remains salvageTable[]={
    {SplitJaw,    RaspHock,      55,20, 8}, {GallBladder, VeninFang,    55,20, 8},
    {HaloEye,     HaloFilament,  55,20, 8}, {SumpMucus,   CankerBladder,55,20, 8},
    {ChoirLarynx, ChoirReed,     75,35,14}, {OperatorCord,OperatorNode, 65,28,10},
    {ListenerHorn,ListenerDrum,  65,28,10}, {HartAntler,  HartHeart,    65,28,10},
    {PorterTendon,PorterDisc,    65,28,10}, {BellClapper, BellYoke,     65,28,10},
    {MothWing,    MothAntenna,   65,28,10}, {TollThumb,   TollGland,    65,28,10},
    {NegativeLens,NegativePetal, 65,28,10}, {KilnRib,     KilnLung,     65,28,10}
};
constexpr bool specimen(int k) {return (k>=SplitJaw && k<=NerveWhorl) || (k>=ChoirLarynx && k<=KilnLung);}
static_assert(huntKinds==14 && std::size(salvageTable)==huntKinds && KilnLung-ChoirLarynx==23,
              "Version HT01 before extending the hunting record");
// Limits apply to one physical stack in any grid, including pockets and loot.
// Equipment, sealed cells and task parcels are handled individually.
constexpr int maxStack(int k) {
    switch (k) {
    case Water: case Patch: case Circuit: case FogCapsule: case TanglePad: return 2;
    case Ration: case Stim: case Flare: case Cassette: case Antiserum: case EchoLure: case FlareBulb: return 3;
    case Bandage: case Tape: return 4;
    case Salts: case Amber: case Pearl: return 5;
    case Glowstick: return 6;
    case LumenShard: return 24;
    case VesperRibbon: return 54;
    case KiteSpark: return 32;
    case LumenCinder: return 18;
    case VesperLace: return 36;
    case KiteWisp: return 24;
    case Buck: return 16;
    case Slug: return 10;
    case Dross: return 32;
    case Fray: return 54;
    case Damp: return 40;
    case SaltShot: return 20;
    case Aurora: return 12;
    case Razor: return 24;
    case Needle: return 14;
    case Furnace: return 6;
    case HaloEye: case SumpMucus: return 3;
    case RaspHock: case VeninFang: case HaloFilament: case CankerBladder:
    case ChoirReed: case MothAntenna: case TollGland: case NegativePetal:
    case NerveWhorl: return 2;
    case Credits: return 500;
    case MatDriver: case MatBraid: case MatQuartz: case MatShuttle: return 2;
    case MatLoom: case MatSeal: case MatSterile: case MatBush: case MatMarrow: case MatBlank: case MatKelp: return 3;
    case MatBrine: case MatPlate: return 4;
    case MatFilter: return 5;
    default: return 1;
    }
}
constexpr bool isStackable(int k) { return maxStack(k)>1; }
constexpr int stockLot(int k) {
    return k==LumenShard ? 12 : k==VesperRibbon ? 18 : k==KiteSpark ? 8 :
           k==LumenCinder ? 6 : k==VesperLace ? 9 : k==KiteWisp ? 8 :
           k==Buck ? 8 : k==Slug ? 5 : k==Dross ? 16 : k==Fray ? 24 :
           k==Damp ? 12 : k==SaltShot ? 10 : k==Aurora ? 3 : k==Razor ? 6 :
           k==Needle ? 4 : k==Furnace ? 2 : 1;
}
constexpr bool usable(int k) { return specimen(k) || (k >= Water && k <= Cell) || (k >= Bandage && k <= Glowstick) || (k >= Antiserum && k <= TanglePad); }
constexpr bool medical(int k) { return k == Patch || k == Antiserum || (k >= Bandage && k <= Salts); }
constexpr bool isArmour(int k) { return k >= Shell && k <= Carapace; }
constexpr bool isPack(int k) { return k >= Satchel && k <= Hauler; }
constexpr bool holdsItems(int k) { return isPack(k) || k == Webbing; }
constexpr bool isModule(int k) {
    return (k>=Prism && k<=Glass) || (k>=Torch && k<=Liner) || (k>=Pinpoint && k<=Stub) || isMagazine(k) || isCoil(k);
}
constexpr bool isGear(int k) { return (k >= Satchel && k <= Carapace) || isFrame(k); }
constexpr bool frameAccepts(int frame,int part) {
    if (!isFrame(frame)) return false;
    switch (part) {
    case Torch: case Hush: case Surge: case Pinpoint: case Veil: case Gyro:
    case Cascade: case Laser: case Spur: case Walnut: return true;
    case Prism: case Glass: case Rake: case Post: case Cradle: case Strut:
    case Lance: case Stub: return !isSidearm(frame);
    case Oracle: case Horizon: return frame==Lumen || frame==Keel;
    case DuskCoil: case RedlineCoil: return hasCoil(frame);
    case Choke: return isShotgun(frame);
    case QuickMag: return !isShotgun(frame);
    case WellMag: return frame==Lumen || frame==Keel;
    case SpineMag: return frame==Vesper || frame==Shrike;
    case HeelMag: return isSidearm(frame);
    case Reservoir: case Flux: case Echo: case Drum: case Flywheel:
        return !isSidearm(frame) && !isShotgun(frame);
    default: return false;
    }
}
// The rig is a single six-wide strip. Flat salvage and modules can be
// packed manually. Only supplies and energy go there on quick transfer.
constexpr bool fitsRig(int k) { return isItem(k) && !isGear(k); }
// A bid never puts a find on the shelf. New catalogue entries have no
// retail route until one counter deliberately takes them on.
#ifndef DC_FULL_DISTRICTS
constexpr int stockist(int k) {
    switch(k) {
    case Water: case Ration: case Patch: case Cell: case Bandage: case Trauma:
    case Stim: case Salts: case Flare: case Glowstick: case Antiserum: case FlareBulb:
        return 0;
    case Courier: case Survey: case Webbing: case Shell: case Visor: case Weave:
    case Lumen: case Vesper: case Shrike: case Morrow: case Toll: case FogCapsule: case TanglePad:
    case Spur: case Rake: case Strut: case Stub: case QuickMag: case HeelMag:
        return 1;
    case Prism: case Reservoir: case Flux: case Hush: case Surge: case Echo: case Glass:
    case Torch: case Liner: case EchoLure: case LumenShard: case VesperRibbon: case KiteSpark: case Buck:
    case Dross: case Fray: case Damp: case SaltShot:
    case DuskCoil: case RedlineCoil: case Pinpoint: case Laser: case Choke: case WellMag:
        return 2;
    default: return -1;
    }
}
constexpr bool sold(int k) { return stockist(k)>=0; }
#endif
constexpr int cargoSize(Item k) {
    return k == Webbing ? rigCount : k == Satchel ? 6 : k == Courier ? 12 : k == Survey ? 18 : k == Hauler ? maxCargo : 0;
}
constexpr int guard(Item k) {
    return k == Shell ? 37 : k == Visor ? 59 : k == Weave ? 18 : k == Carapace ? 28 : k == Liner ? 6 : 0;
}
constexpr int fits(int k) {
    return isSidearm(k) ? Holster : isFrame(k) ? Sling : isPack(k) ? Backpack :
           k == Webbing ? Rig : k == Shell || k == Visor ? Head : k == Weave || k == Carapace ? Body : -1;
}
struct Definition {
    const char *name;
    float kg;
    int value, slot;
    const char *desc;
};
inline constexpr Definition items[] = {
    {"Water", 1, 18, -1, "+44 hydration"},
    {"Ration", .7f, 22, -1, "+42 food"},
    {"Patch", .3f, 30, -1, "+40 HP on a working region"},
    {"Cell", .6f, 45, -1, "Provides 18 E for Shard packs"},
    {"Cable", 2, 40, -1, "Insulated copper spool"},
    {"Motor", 6, 130, -1, "Heavy pump salvage"},
    {"Tape", .4f, 35, -1, "Waterproof repair tape"},
    {"Circuit", .8f, 80, -1, "Switchboard salvage"},
    {"Amber", .2f, 310, -1, "Hollow resin, warm to the touch"},
    {"Pearl", .1f, 620, -1, "A small, cold heartbeat"},
    {"Recording", 1, 100, -1, "1982 discharge recording"},
    {"Sample", 3, 220, -1, "Blood bank sample"},
    {"Black box", 5, 300, -1, "Timing recorder"},
    {"Prism", .6f, 75, 0, "1.5-4x optic / slower aim"},
    {"Oracle", .8f, 160, 0, "2-6x / slower aim"},
    {"Reservoir", 2, 90, 1, "+8 E capacity / slower reload"},
    {"Flux", 1, 120, 1, "Faster cycle / sway, no suppressors"},
    {"Hush", 1, 85, 2, "Quieter, dimmer / -5 power"},
    {"Surge", 1.4f, 130, 2, "+10 power / slower, brighter flash"},
    {"Echo", .3f, 60, 3, "+5 power, +16% kick / needs Flux"},
    {"Glass", .4f, 55, 3, "+2x / slower aim, needs optic"},
    {"Bandage", .1f, 12, -1, "Heavy to light or stop light / +12"},
    {"Trauma kit", .95f, 98, -1, "Stop bleed, splint, restore disabled part"},
    {"Stimulant", .15f, 46, -1, "+55 stamina"},
    {"Salts", .12f, 27, -1, "+25 water / +25 stamina"},
    {"Flare", .45f, 32, -1, "Bright red light / 45 sec"},
    {"Glow stick", .1f, 14, -1, "Soft green light / 120 sec"},
    {"Torch", .35f, 45, 4, "L toggles / slower aim on a weapon"},
    {"Night vision", .8f, 260, -1, "Helmet mount / G to toggle"},
    {"Liner", .9f, 68, -1, "Vest insert / adds 6% on covered areas"},
    {"Satchel", .5f, 0, -1, "6 cargo slots / free issue"},
    {"Courier", 1, 38, -1, "12 cargo slots"},
    {"Survey", 1.7f, 85, -1, "18 cargo slots"},
    {"Hauler", 2.6f, 175, -1, "24 cargo slots"},
    {"Web rig", .7f, 49, -1, "6 quick-access slots"},
    {"Shell", 1, 65, -1, "Crown, back and ears / open face"},
    {"Sentinel", 1.6f, 135, -1, "Sealed / head, ears and face"},
    {"Weave", 3.1f, 108, -1, "Light vest / chest only"},
    {"Carapace", 5.8f, 216, -1, "Heavy vest / chest + abdomen"},
    {"Lumen", 5, 124, -1, "Long arm / Shard family"},
    {"Vesper", 4, 152, -1, "Rapid long arm / Ribbon family"},
    {"Kite", 1.1f, 0, -1, "Free pulse pistol / Spark family"},
    {"Cassette", .2f, 58, -1, "Pirate radio master tape"},
    {"Relay coil", 1.4f, 95, -1, "Relay component / contract salvage"},
    {"Salt idol", .6f, 450, -1, "Carved before the flood"},
    {"Antiserum", .15f, 49, -1, "Clears Venin poison"},
    {"Fog capsule", .34f, 42, -1, "Breaks sight in a dense cloud"},
    {"Echo lure", .24f, 29, -1, "Repeats a stolen voice"},
    {"Flare bulb", .22f, 53, -1, "Briefly dazzles nearby pursuers"},
    {"Tangle pad", .56f, 61, -1, "Holds the first pursuer to cross it"},
    {"Shard pack", .024f, 3, -1, "Lumen and Keel / 24 E per stack"},
    {"Ribbon pack", .018f, 2, -1, "Vesper and Shrike / 54 E per stack"},
    {"Spark pack", .014f, 1, -1, "Kite and Morrow / 32 E per stack"},
    {"Cinder pack", .036f, 7, -1, "Lumen and Keel / heavy pulse, steeper arc"},
    {"Lace pack", .016f, 5, -1, "Vesper and Shrike / flatter arc"},
    {"Wisp pack", .011f, 4, -1, "Kite and Morrow / long reach, lighter hit"},
    {"Split jaw", .64f, 143, -1, "Rasp / still snaps in a sealed jar"},
    {"Venin gall", .37f, 182, -1, "Venin / blue sac with a second pulse"},
    {"Halo eye", .17f, 167, -1, "Halo / follows a light in another room"},
    {"Sump mucus", .42f, 138, -1, "Canker / the film grows back overnight"},
    {"Nerve whorl", .26f, 435, -1, "Throughborn / twitches in radio static"},
    {"Operator's paper", .01f, 0, -1, "Right-click to unfold"},
    {"Time card", .01f, 0, -1, "Right-click to unfold"},
    {"Ward slip", .01f, 0, -1, "Right-click to unfold"},
    {"Rail stub", .01f, 0, -1, "Right-click to unfold"},
    {"Torn hymnal", .01f, 0, -1, "Right-click to unfold"},
    {"Pump log", .01f, 0, -1, "Right-click to unfold"},
    {"Pay envelope", .01f, 0, -1, "Right-click to unfold"},
    {"Ferry ticket", .01f, 0, -1, "Right-click to unfold"},
    {"Red reel", .2f, 0, -1, "CURSED"},
    {"Diver's bell", .4f, 0, -1, "CURSED"},
    {"Keel", 6.3f, 286, -1, "Precision rifle / Shard family"},
    {"Shrike", 3.2f, 188, -1, "Compact SMG / Ribbon family"},
    {"Morrow", 1.7f, 115, -1, "Semi-auto longslide / Spark family"},
    {"Breaker", 5.6f, 243, -1, "Pump shotgun / buck or slugs"},
    {"Toll", 3.4f, 169, -1, "Twin shotgun / one barrel per press"},
    {"Buck", .053f, 5, -1, "Breaker and Toll / eight shards"},
    {"Slug", .069f, 11, -1, "Breaker and Toll / single heavy shot"},
    {"Pinpoint", .24f, 72, 0, "1.25-2x / faster aim, more sway"},
    {"Horizon", 1.13f, 238, 0, "4-8x / slower aim and more sway"},
    {"Drum", 2.7f, 183, 1, "+14 E capacity / slower reload"},
    {"Flywheel", .56f, 133, 1, "30% faster reload / -2 E capacity"},
    {"Choke", .37f, 88, 2, "Tighter scatter / slower aim"},
    {"Veil", .74f, 176, 2, "Quietest, least flash / -8 power"},
    {"Gyro", .23f, 105, 3, "40% less drop / slower aim"},
    {"Cascade", .27f, 148, 3, "30% faster fire / -18% power"},
    {"Laser", .18f, 81, 4, "Tighter hip fire / visible beam, sway"},
    {"Spur", .28f, 59, 5, "Quick grip / faster reload, +9% kick"},
    {"Walnut", .41f, 69, 5, "Heavy grip / -12% kick, slower aim"},
    {"Rake", .33f, 81, 6, "Faster aim and cycle / more sway"},
    {"Post", .45f, 96, 6, "Vertical grip / -18% kick, slower aim"},
    {"Cradle", .94f, 124, 7, "Padded stock / -24% kick, slower aim"},
    {"Strut", .53f, 87, 7, "Faster aim and reload / +11% kick"},
    {"Lance", 1.22f, 138, 8, "Long barrel / +26% range, more sway"},
    {"Stub", .61f, 93, 8, "Short barrel / faster aim, less reach"},
    {"Dross pack", .026f, 1, -1, "Lumen and Keel / early drop"},
    {"Fray pack", .015f, 1, -1, "Vesper and Shrike / weak pulse"},
    {"Damp pack", .013f, 1, -1, "Kite and Morrow / low yield"},
    {"Salt shot", .034f, 1, -1, "Eight weathered shards / wide pattern"},
    {"Aurora pack", .041f, 21, -1, "Lumen and Keel / violent recoil"},
    {"Razor pack", .022f, 14, -1, "Vesper and Shrike / cuts through plates"},
    {"Needle pack", .019f, 12, -1, "Kite and Morrow / piercing, flat flight"},
    {"Furnace", .061f, 29, -1, "Single hot slug / brutal kick"},
    {"Pull tab", .18f, 54, 9, "Mag mod / -2 E, 22% faster reload"},
    {"Deep well", .55f, 122, 9, "Shard mag mod / +6 E, slower reload"},
    {"Spine", .48f, 139, 9, "Ribbon mag mod / +10 E, slower reload"},
    {"Heel", .23f, 71, 9, "Spark mag mod / +4 E, slower reload"},
    {"Credits", .0002f, 0, -1, "Traders take CR from the stash"},
    {"Dusk coil", .42f, 118, coilSlot, "3 shots / 2 E. Quieter, -24% power"},
    {"Redline coil", .68f, 178, coilSlot, "2 shots / 3 E. More kick, +28% power"},
    {"Choir larynx", .73f, 342, -1, "The Choir / seven joined voice pipes"},
    {"Operator cord", .29f, 248, -1, "Night Operator / pulses in pairs"},
    {"Listener horn", .54f, 206, -1, "The Listener / echoes a tapped case"},
    {"Hart antler", .62f, 227, -1, "Relay Hart / copper runs through the tines"},
    {"Porter tendon", .85f, 265, -1, "Lost Property Man / contracts under load"},
    {"Bell clapper", .89f, 243, -1, "Night Bell / rings twice when struck"},
    {"Moth wing", .14f, 222, -1, "Transformer Moth / warm pink scales"},
    {"Collector thumb", .31f, 211, -1, "Toll Collector / a hollow punching claw"},
    {"Negative lens", .33f, 258, -1, "The Negative / holds a fading image"},
    {"Kiln rib", .97f, 269, -1, "Kiln Ox / hot marrow under a cracked plate"},
    {"Rasp hock", .27f, 122, -1, "Rasp / a heel joint held under tension"},
    {"Venin fang", .08f, 143, -1, "Venin / a green channel through the tooth"},
    {"Halo filament", .06f, 158, -1, "Halo / a loop of charged nerve fibre"},
    {"Canker bladder", .43f, 137, -1, "Canker / a string of ivory bile sacs"},
    {"Choir reed", .12f, 526, -1, "The Choir / vibrates in a sealed jar"},
    {"Operator node", .18f, 377, -1, "Night Operator / twin contact nerves"},
    {"Listener drum", .15f, 336, -1, "The Listener / ripples at a footfall"},
    {"Hart heart", .66f, 385, -1, "Relay Hart / a copper bypass pulses"},
    {"Porter disc", .53f, 410, -1, "Lost Property Man / a load-bearing disc"},
    {"Bell yoke", .82f, 370, -1, "Night Bell / a fork of bone and bronze"},
    {"Moth antenna", .07f, 362, -1, "Transformer Moth / leans towards light"},
    {"Toll gland", .19f, 345, -1, "Toll Collector / a green lantern organ"},
    {"Negative petal", .09f, 397, -1, "The Negative / speckled with old exposures"},
    {"Kiln lung", .74f, 420, -1, "Kiln Ox / bellows lined with cinders"},
    {"Wiring loom", 0.49f, 38, -1, "Distribution wiring / Service table"},
    {"Gasket set", 0.28f, 30, -1, "Pressure joints / Cutting table"},
    {"Sterile pack", 0.24f, 33, -1, "Sterile dressing / Medical bench"},
    {"Spindle bush", 0.41f, 36, -1, "Precision bearing / Weapons bench"},
    {"Pulse board", 0.39f, 61, -1, "Power controller / Mod bench"},
    {"Press panel", 1.14f, 67, -1, "Reinforced plate / Armour press"},
    {"Sailcloth", 0.64f, 24, -1, "Pack panels, dressings and insulation"},
    {"Brine cake", 0.29f, 19, -1, "Electrolyte for sealed cells"},
    {"Fixing strip", 0.32f, 14, -1, "Fittings and electrical contacts"},
    {"Filter paper", 0.07f, 16, -1, "Sterile packs, filters and medicine"},
    {"Marrow cell", 0.57f, 0, -1, "6 charge / Generator fuel"},
    {"Kiln tile", 0.82f, 58, -1, "Heat shields and armour backing"},
    {"Optical blank", 0.21f, 52, -1, "Scope and sight alignment"},
    {"Pressed kelp", 0.51f, 26, -1, "Galley ingredient"},
    {"Ballistic braid", 0.41f, 177, -1, "Load straps and heavy plate backing"},
    {"Matched die", 1.28f, 186, -1, "Frame tooling and armour dies"},
    {"Delay crystal", 0.13f, 206, -1, "Optics and generator controls"},
    {"Dry rotor", 2.75f, 214, -1, "High-output generator and press drive"},
    {"Cold cathode", 0.38f, 178, -1, "Sterile hood and night optics"},
    {"Hardened slide", 2.8f, 184, -1, "Tool carriage and lift assembly"},
    {"Vacuum flask", 0.82f, 169, -1, "Optical coating and sterile lines"},
    {"Cable snips", 0.24f, 52, -1, "Reusable tool / Facilities"},
    {"Curved awl", 0.22f, 37, -1, "Reusable tool / Facilities"},
    {"Needle meter", 0.7f, 96, -1, "Reusable tool / Facilities"},
    {"Sail shears", 0.41f, 48, -1, "Reusable tool / Facilities"},
    {"Rivet setter", 1.1f, 79, -1, "Reusable tool / Facilities"},
    {"Dispensing scale", 0.52f, 84, -1, "Reusable tool / Facilities"},
    {"Locking forceps", 0.14f, 39, -1, "Reusable tool / Facilities"},
    {"Slide gauge", 0.26f, 44, -1, "Reusable tool / Facilities"},
    {"Frame mandrel", 1.3f, 99, -1, "Reusable tool / Facilities"},
    {"Lens spanner", 0.19f, 81, -1, "Reusable tool / Facilities"},
    {"Steel shuttle", 0.28f, 44, -1, "Canvas feed and aramid seams"},
    {"Bench vice", 2.2f, 68, -1, "Permanent mounting for a bench"},
    {"Radio shop key", 0.045f, 0, -1, "Highcross C02 / Pocket radios and clocks"},
    {"Photo lab key", 0.045f, 0, -1, "Highcross E13 / Photo lab"},
    {"Payments key", 0.045f, 140, -1, "Highcross C04 / Licence payments"},
    {"Rescue key", 0.045f, 0, -1, "Blackpine G03 / Quarry rescue"},
    {"Test records key", 0.045f, 0, -1, "Blackpine F05 / Test records"},
    {"Security key", 0.045f, 140, -1, "Blackpine F04 / Plant security"}
};
static_assert(sizeof(items) / sizeof(items[0]) == Count);
// Swappable rails and threaded muzzle accessories can be serviced in the
// field. Opening a receiver, rebuilding a magazine or aligning a lens needs
// the safehouse bench. Carrying a part or an entire weapon is unrestricted.
constexpr bool benchSocket(int slot) {
    return slot==1 || slot==3 || slot==5 || slot==7 || slot==8 || slot==9 || slot==coilSlot;
}
constexpr bool requiresBench(int k) {
    return isModule(k) && benchSocket(items[k].slot);
}
constexpr bool frameSlot(int frame,int slot) {
    if (slot<0 || slot>=partCount) return false;
    for (int part=0;part<Count;++part)
        if (items[part].slot==slot && frameAccepts(frame,part)) return true;
    return false;
}
struct Size {
    int w, h;
    int area() const { return w * h; }
};
constexpr Size footprint(Item k, bool rotate = false) {
    Size s{1, 1};
    switch (k) {
    case MatPanel: case MatCloth: case MatDie: case MatLamp: case MatShears:
    case MatScale: case MatSpigot: case MatVice: s={2,1};break;
    case MatTile: case MatFlask: case MatMeter: case MatRivet: s={1,2};break;
    case MatSlide: s={3,1};break;
    case MatRotor: s={2,2};break;
    case DuskCoil: case RedlineCoil:
    case Trauma: case Cable: case Coil: case Reservoir: case Oracle: case Kite: case Morrow: case Satchel:
    case Drum: case Horizon: case Cradle: case Strut: case Stub: case SpineMag: case WellMag:
        s = {2, 1}; break;
    case Lance: s = {3, 1}; break;
    case Sample: case Liner: case Idol: case SplitJaw: s = {1, 2}; break;
    case Shell: case Visor: case Motor: case Courier: case Webbing: case NightGlass:
        s = {2, 2}; break;
    case Survey: case Weave: case Carapace: s = {2, 3}; break;
    case BlackBox: case Shrike: case Toll: s = {3, 2}; break;
    case Hauler: s = {3, 3}; break;
    case Lumen: case Vesper: case Breaker: s = {4, 2}; break;
    case Keel: s = {5, 2}; break;
    default: break;
    }
    return rotate ? Size{s.h, s.w} : s;
}
constexpr int storeWidth = 8, storeRows = 32, storeSize = storeWidth * storeRows, packWidth = 6;
// Aggregate counts can exceed 16 bits (256 stacks of 500 CR). The
// original two-byte DC17 cells keep their ninth quantity / orientation bit.
struct Bag : std::array<int, Count> {
    // Each physical supply stack has a position, item ID and number of units.
    std::array<uint16_t, Count> places{};
    std::array<uint16_t,storeSize> stacks{};
    // One more bit per square keeps item IDs 128..254 distinct from
    // rotated kit and 257..500 CR without doubling each body grid.
    using Upper=std::array<uint8_t,storeSize/8>;
    Upper upper{};
    // Loot and sorting keep the physical grid. Stash bounds follow
    // all preview and transaction copies as well as the live inventory.
    uint8_t rowLimit=storeRows;
    int capacity() const {return rowLimit*storeWidth;}
    Item recordedType(int pos) const;
    void record(int pos, Item k, int units, bool turn=false);
    Item stackAt(int pos) const;
    int unitsAt(int pos) const;
    int stackPos(Item k,uint32_t key=0) const;
    int stackCount(Item k) const;
    bool putStack(Item k,int count,int pos=-1);
    bool pullStack(Item k,int count,int pos=-1);
    bool moveStack(Item k,int count,int from,int to);
    int depositCredits(int amount);
    // The first equipment copy is kept in places. Additional copies have
    // their own anchor and orientation, keyed like their wear or bag tree.
    int copyAt(int pos) const;
    bool hasCopy(int k,uint32_t copy) const {
        return isItem(k) && copy<storeSize && int(copy)<(*this)[k];
    }
    int anchor(int k,int copy=0) const;
    bool turned(int k,int copy=0) const;
    bool fitsAt(Item k,int anchor,bool rotate,int copy=0) const;
    bool place(Item k,int anchor,bool rotate,int copy=0);
    bool arrange(bool sort = false);
    bool validLayout() const;
    int rows() const;
    int owner(int index) const;
    int slots() const {
        int n = 0;
        for (auto v : *this)
            n += v;
        return n;
    }
    bool take(int k,int copy=-1);
    bool add(int k, int n = 1);
};
// All values are tuned for the fictional district scale. Range is where
// nine tenths of the initial power remains. Arc is the drop at that range.
struct PulseProfile {
    float power=0, range=1, arc=0;
    float drop(float distance) const {
        const float u=distance/range;
        return arc*u*u;
    }
    float transfer(float distance) const {return .067f*power*retained(distance);}
    float retained(float distance) const {
        if(distance<=10.f)return 1;
        const float x=(distance-10)/std::max(1.f,range-10);
        return x<=1 ? 1-.1f*x : .9f-.09f*(x-1)/(1+.24f*(x-1));
    }
};
// Time to settle 95% of the sight transition, and the standing horizontal
// sway envelope in milliradians. Both are shared by play and the workbench.
struct AimHandling { int ms; float mrad; };
// Tangent slopes × 1000. Settle from the first shot in discrete host ticks.
struct Dispersion {
    float hip, impulse, decay; // rested, debt per trigger, recovery per second
    static constexpr int hold=5;
    int resetTicks() const {return hold+int(std::ceil(60.f*impulse/decay-.0001f));}
};
struct Kit {
    Item frame = None;
    // Short loadout literals and old authored fixtures leave the remaining
    // sockets vacant. Value-initialising an Item alone would produce Water.
    struct Sockets : std::array<Item,partCount> {
        constexpr Sockets(Item sight=None,Item core=None,Item wave=None,Item chip=None,Item rail=None,
                          Item grip=None,Item front=None,Item stock=None,Item barrel=None,Item magazine=None,
                          Item coil=None)
            : std::array<Item,partCount>{sight,core,wave,chip,rail,grip,front,stock,barrel,magazine,coil} {}
    } parts{};
    uint8_t charge = 0;
    // None denotes the standard load. An empty frame remembers the last
    // payload so the next reload prefers matching reserve stacks.
    Item payload=None;
    // charge counts occupied magazine units. The tapped unit stays seated
    // on a top-up and through mod changes. Only untouched units can be unloaded.
    uint8_t spent=0;
    int coilIndex() const {return windingIndex(parts[coilSlot]);}
    const Winding &winding() const {return windings[coilIndex()];}
    int availableTicks() const {return charge*ticksPerUnit-spent;}
    int shots() const {return availableTicks()/winding().draw;}
    int fullShots() const {return capacity()*ticksPerUnit/winding().draw;}
    int recoverable() const {return charge-int(spent!=0);}
    // Keep tapped units through top-ups. Only replace one when it would
    // leave even a fully occupied magazine unable to produce a single shot
    // after a refit (e.g. Keel, Flywheel, Pull tab, Dusk -> Redline).
    bool needsFreshUnit() const {return spent && capacity()*ticksPerUnit-spent<winding().draw;}
    int reloadRoom() const {return capacity()-charge+int(needsFreshUnit());}
    int topUp(int supply) {
        const int amount=std::min(supply,reloadRoom());
        if(amount<=0)return 0;
        if(charge+amount>capacity()) {
            --charge;
            spent=0;
        }
        charge+=amount;
        return amount;
    }
    int unload() {
        const int units=recoverable();
        charge=spent=0;
        return units;
    }
    bool drawShot() {
        const int cost=winding().draw;
        if(availableTicks()<cost)return false;
        const int debit=spent+cost;
        charge-=debit/ticksPerUnit;
        spent=uint8_t(debit%ticksPerUnit);
        return true;
    }
    // DC17 reserved the byte after the payload for a free selector. A tagged
    // record now holds the physical coil and exact partial energy together.
    uint8_t coilRecord() const {
        return spent || coilIndex() ? uint8_t(128 | spent<<2 | coilIndex()) : 0;
    }
    bool restoreCoil(uint8_t data) {
        if(data<3) {
            if(data && !hasCoil(frame))return false;
            data=0; // A legacy switch setting never grants a saleable part.
        } else if((data&0xe0)!=0x80 || (data&3)>=std::size(windings))return false;
        parts[coilSlot]=windings[data&3].part;
        spent=(data>>2)&7;
        return true;
    }
    Item ammo() const {return payload==None ? ammoFor(frame) : payload;}
    Item alternate() const {return payload==None ? rareAmmo(frame) : ammoFor(frame);}
    bool accepts(Item k) const {
        return compatibleCharge(frame,k) && (!charge || k==ammo());
    }
    void choose(Item k) {payload=k==ammoFor(frame) ? None : k;}
    bool has(Item k) const { return std::find(parts.begin(), parts.end(), k) != parts.end(); }
    int capacity() const {
        return isFrame(frame) ? frameProfile(frame).capacity +
            (has(Drum) ? 14 : has(Reservoir) ? 8 : has(Flywheel) ? -2 : 0) +
            (has(QuickMag) ? -2 : has(WellMag) ? 6 : has(SpineMag) ? 10 : has(HeelMag) ? 4 : 0) : 0;
    }
    float cycleEnd() const {return frame==Breaker ? .485f : frame==Keel ? .43f : 0.f;}
    float cooldown() const {
        return std::max(cycleEnd(),frameProfile(frame).cooldown * winding().interval *
               (has(Flux) ? .75f : 1) * (has(Surge) ? 1.25f : 1) *
               (has(Cascade) ? 1.f/1.3f : 1) * (has(Rake) ? .91f : 1) *
               (has(Stub) ? .88f : has(Lance) ? 1.08f : 1));
    }
    bool semiAuto() const {return frame==Morrow || frame==Toll;}
    float reloadSeconds(int rounds=-1) const {
        const float base=frame==Breaker ?
            .56f+.34f*std::clamp(rounds<0 ? capacity()-charge : rounds,0,capacity()) :
            frameProfile(frame).reload;
        const float draw=has(WellMag) ? .24f : has(SpineMag) ? .29f : has(HeelMag) ? .16f : 0;
        return (base+draw+(has(Reservoir) ? .65f : has(Drum) ? .94f : 0)) * (has(QuickMag) ? .78f : 1) *
               (has(Flywheel) ? .7f : 1) * (has(Spur) ? .78f : 1) * (has(Strut) ? .89f : 1);
    }
    bool laser() const {return has(Laser);}
    uint8_t reportTone() const {
        const auto load=ammo();
        return uint8_t(coilIndex() | (has(Hush)||has(Veil)?4:0) | (has(Stub)?8:has(Lance)?16:0) |
                       (load>=Aurora && load<=Furnace?32:load>=Dross && load<=SaltShot?64:0));
    }
    float reportGain() const {return (has(Veil) ? .22f : has(Hush) ? .38f : 1)*winding().noise;}
    float recoilScale() const {
        return winding().recoil*(has(Walnut) ? .88f : 1)*(has(Post) ? .82f : 1)*(has(Cradle) ? .76f : 1)*
               (has(Surge) ? 1.17f : 1)*(has(Stub) ? 1.09f : 1)*
               (has(Echo) ? 1.16f : 1)*(has(Spur) ? 1.09f : 1)*(has(Strut) ? 1.11f : 1);
    }
    PulseProfile pulse() const;
    float power() const {return pulse().power;}
    float kickDegrees() const;
    AimHandling handling() const;
    Dispersion dispersion() const;
    int cycleTicks() const;
    float raise(float previous,bool sighted,float seconds) const;
    float scatterRadius(float range) const;
    float minZoom() const {return has(Horizon) ? 4.f : has(Oracle) ? 2.f : has(Pinpoint) ? 1.25f : 1.5f;}
    float zoom() const {
        return (has(Horizon) ? 8 : has(Oracle) ? 6 : has(Prism) ? 4 : has(Pinpoint) ? 2 : 0) +
               (has(Glass) ? 2 : 0);
    }
    bool valid() const;
    bool lockedInRaid(int slot) const {
        return benchSocket(slot) || (slot==0 && has(Glass));
    }
    int fitted() const { return partCount - int(std::count(parts.begin(),parts.end(),None)); }
    float extraWeight() const;
};
// Everything visible on the gun in hand. The magazine contents, chosen
// ammunition, unused weapons and carried stock stay with the owner.
struct HeldWeapon {
    Item frame=None;
    Kit::Sockets parts{};
    bool raised=false;
    Kit model() const {return {frame,parts};}
};
// Store the state of individual frames off the movement stream. A missing
// entry is a fresh item. A saved frame with zero charge stays empty.
struct KitIndex {
    std::map<uint32_t,Kit> kits;
    Kit kitAt(uint32_t key) const {
        auto it=kits.find(key);
        return it==kits.end() ? Kit{} : it->second;
    }
    void setKit(uint32_t key, const Kit &kit) {
        if (kit.frame==None) kits.erase(key);
        else kits.insert_or_assign(key,kit);
    }
    float kitWeight() const;
};
enum class Place : uint8_t { Invalid, Store, Cell, Wear, Mount, Quick, Auto, Equip, Ground, StoredBag, CarriedBag, Table, TableBag };
constexpr bool tableSlot(Place p) { return p==Place::Table || p==Place::TableBag; }
constexpr bool stockSlot(Place p) { return p==Place::Store || p==Place::Table; }
constexpr bool insideBag(Place p) { return p==Place::StoredBag || p==Place::CarriedBag || p==Place::TableBag; }
constexpr bool externalSlot(Place p) { return p==Place::Store || p==Place::StoredBag || tableSlot(p); }
struct Slot {
    Place place = Place::Invalid;
    int index = -1;
    // Stored equipment uses a zero-based copy. A stored stack uses its
    // anchor plus one, or zero for automatic selection. An open bag uses
    // a stable key, independent of the destination square within it.
    uint32_t bag = 0;
    bool operator==(Slot b) const { return place == b.place && index == b.index && bag == b.bag; }
    bool operator!=(Slot b) const { return !(*this == b); }
};
struct Loadout {
    std::array<Kit, 3> arms{};
    std::array<Item, WearCount - Head> worn{None, None, None, None};
    Item helmetMod = None, armourMod = None;
    std::array<Item, cellCount> cells{};
    // Only stackable supplies use this array. A singleton uses zero extra
    // units. Empty cells always store zero.
    std::array<uint16_t,cellCount> extra{};
    // Damage belongs to a particular item, wherever that item travels.
    // Zero means new, 100 means broken. Unarmoured slots always hold zero.
    std::array<uint8_t, cellCount> loss{};
    std::array<uint8_t, 2> wornLoss{};
    // Bindings are preferences, never extra storage. Only ready copies count.
    std::array<Item, keyCount> quick{Bandage, Patch, Water, Ration, Cell, Glowstick, Flare};
    uint64_t turns = 0;
    float packedKg = 0;
    // In raid an unsearched rig or pack can be worn before its contents
    // are known. Only the weight and an opaque handle travel with it.
    float hiddenKg = 0;
    std::array<uint32_t,2> unsearched{};
    bool pending(int i) const {
        return i>=pocketCount && i<cellCount && unsearched[i>=readyCount];
    }
    uint8_t active = Sling;
    Loadout() { cells.fill(None); }
    Item wear(int index) const {
        if (index < 0 || index >= WearCount)
            return None;
        return index < Head ? arms[index].frame : worn[index - Head];
    }
    Item at(Slot s) const;
    bool lockedMount(Slot s) const {
        return s.place==Place::Mount && s.index>=0 && s.index<headMount &&
               arms[s.index/partCount].lockedInRaid(s.index%partCount);
    }
    bool needsBench(Item k,Slot from,Slot to,bool fitting=false) const {
        if(!isModule(k))return false;
        if(lockedMount(from) || lockedMount(to))return true;
        // Equipping and dragging onto a frame both resolve to a socket.
        // Magazines in packs, rigs and stash are plain cargo until fitted.
        if(fitting && requiresBench(k))return true;
        const int host=to.place==Place::Equip?int(active):to.place==Place::Wear?to.index:-1;
        return host>=Holster && host<=Back && arms[host].lockedInRaid(items[k].slot);
    }
    Item &socket(int i) {
        if (i == headMount) return helmetMod;
        if (i == chestMount) return armourMod;
        return arms[i / partCount].parts[i % partCount];
    }
    int capacity() const { return cargoSize(wear(Backpack)); }
    bool turned(int i) const { return i >= 0 && i < cellCount && (turns & (uint64_t(1) << i)); }
    int units(int i) const { return i>=0 && i<cellCount && cells[i]!=None ? 1+extra[i] : 0; }
    void set(int i, Item k, bool rotate = false, uint8_t damage = 0, int units = 1) {
        extra[i]=isStackable(k) ? uint16_t(units-1) : 0;
        cells[i] = k;
        loss[i] = isArmour(k) ? damage : 0;
        turns &= ~(uint64_t(1) << i);
        if (rotate && k != None) turns |= uint64_t(1) << i;
    }
    int cargo() const;
    int owner(int index) const;
    uint64_t mask(int index, Item k, bool rotate) const;
    uint64_t occupied() const;
    bool fitsAt(int index, Item k, bool rotate) const;
    int ready(int k) const {
        int n=0;
        for(int i=0;i<readyCount;i++) if(cells[i]==k) n+=units(i);
        return n;
    }
    int count(int k) const;
    int addStack(Item kind,int quantity,int index=-1);
    Item reserveType(int slot) const;
    Item nextCharge(int slot) const;
    int reloadAmount(bool change=false) const {
        if (active>=arms.size() || !isFrame(arms[active].frame)) return 0;
        const auto &kit=arms[active];
        const Item fuel=change ? nextCharge(active) : reserveType(active);
        const int space=change ? kit.capacity() : kit.reloadRoom();
        return fuel==None ? 0 : std::min(space,count(fuel));
    }
    bool changeCharge(int slot);
    int fill(int slot);
    bool hasAmmo(int slot) const;
    int condition(int slot) const {
        return (slot==Head || slot==Body) && isArmour(wear(slot)) ? 100 - wornLoss[slot-Head] : 0;
    }
    bool accepts(int index, Item k) const;
    // Supplies and ammo go to ready slots first. Other loot prefers
    // cargo, then a free pocket, leaving the rig for manual placement.
    template<class F> int findPickupCell(Item k, F match) const {
        const bool readyItem = usable(k) || isAmmo(k);
        for (int i = readyItem ? 0 : readyCount; i < readyCount + capacity(); ++i)
            if (!pending(i) && match(i)) return i;
        if (!readyItem && accepts(0,k))
            for (int i = 0; i < pocketCount; ++i)
                if (match(i)) return i;
        return -1;
    }
    int space(Item k, bool &rotate) const;
    bool compact(std::array<int, cellCount> *moved = nullptr);
    bool lamp() const { return helmetMod == Torch || arms[active].has(Torch); }
    // Overloaded runners can still unpack and save after strength expires.
    // Fresh transfers and deployment separately enforce the current limit.
    bool valid(float limit=maxLoad) const;
    float weight() const;
    Bag contents() const;
    void selectAvailable();
    void clearGear();
};
// A flat forest keeps validation, copying, saving and destruction independent
// of nesting depth. Empty top-level bags need no allocation. Nested bags each
// have a child key, even when empty, so an open window follows a single copy.
struct Pocket : KitIndex {
    Item type;
    std::array<Item,maxCargo> cells{};
    std::array<uint16_t,maxCargo> extra{};
    std::array<uint8_t,maxCargo> loss{};
    std::array<uint32_t,maxCargo> children{};
    // Discovery travels with the actual pocket through ordinal changes.
    // The host alone keeps these bitsets. A projected pocket carries only
    // the fact that there is more to find, never an undiscovered item ID.
    std::array<uint32_t,clients> seen{};
    uint32_t deposited=0;
    bool partial=false;
    uint32_t searchTag=0;
    uint32_t turns = 0;
    explicit Pocket(Item k = None) : type(k) { cells.fill(None); }
    bool turned(int i) const { return i >= 0 && i < maxCargo && (turns & (1u << i)); }
    int capacity() const { return cargoSize(type); }
    int units(int i) const { return i>=0 && i<capacity() && cells[i]!=None ? 1+extra[i] : 0; }
    void set(int i, Item k, bool turn = false, uint32_t child = 0, uint8_t damage = 0, int units = 1,
             const Kit &kit = {});
    uint32_t mask(int i, Item k, bool turn) const;
    uint32_t occupied() const;
    int used() const;
    int owner(int at) const;
    int space(Item k, bool &turn) const;
    int addStack(Item k,int count,int index=-1);
    bool fitsAt(int i, Item k, bool turn) const;
};
struct Pockets : KitIndex {
    static constexpr uint32_t childBase = 1u << 31;
    static constexpr uint32_t cellKey(int i) { return uint32_t(i) + 1; }
    static constexpr uint32_t storeKey(Item k, uint32_t copy = 0) {
        return (uint32_t(k - Satchel + 1) << 16) | copy;
    }
    static constexpr Item stockType(uint32_t key) {
        return (key >> 16) >= 1 && (key >> 16) <= Webbing-Satchel+1 ? Item(Satchel-1+(key>>16)) : None;
    }
    std::map<uint32_t,Pocket> nodes;
    std::map<uint32_t,uint8_t> damage;
    uint8_t lossAt(uint32_t key) const {
        auto it=damage.find(key);
        return it!=damage.end() ? it->second : 0;
    }
    void setLoss(uint32_t key,uint8_t amount) {
        if (amount) damage[key]=amount;
        else damage.erase(key);
    }
    uint32_t next = childBase;
    bool empty() const { return nodes.empty() && damage.empty() && kits.empty(); }
    Kit assembly(Slot s, Item k, const Loadout &gear) const;
    const Pocket *get(uint32_t key) const;
    Item type(uint32_t key, const Bag *stock, const Loadout *gear) const;
    float weight() const;
    bool valid(const Bag &stock) const;
    bool valid(const Loadout &gear) const;
    bool check(const Bag *stock, const Loadout *gear) const;
    void prune();
    uint32_t allocate();
    void rename(uint32_t src, uint32_t dst);
    void detach(uint32_t key, Pockets &out);
    void attach(uint32_t key, Pockets &branch, Item k);
    void fold(Loadout &gear, Pockets &branch, int slot = Backpack);
    void unfold(Loadout &gear, Pockets &branch);
    bool contains(Item item) const {
        for (const auto &n:nodes)
            if (std::find(n.second.cells.begin(),n.second.cells.end(),item)!=n.second.cells.end()) return true;
        return false;
    }
    int credits(const Loadout &gear) const;
    void stashCredits(Loadout &gear, Bag &stash);
    bool consume(Item item);
    int emptyCopy(const Bag &stock, Item k) const;
    bool removeEmpty(Bag &stock, Item k, uint32_t copy = 0);
    void addLoss(const Loadout &gear, const Bag &existing = {});
    void encode(std::vector<uint8_t> &out) const;
    bool decode(const uint8_t *data, size_t size, size_t &offset);
};
#include "contracts.hpp"
// Each counter has its own use for scrap. Percentages apply to the
// current market, before armour wear. Keep appraisal out of the item view.
struct PurchaseRates {
    int mara,vale,ion;
    constexpr int at(int buyer) const { return buyer==0?mara:buyer==1?vale:buyer==2?ion:0; }
};
constexpr PurchaseRates purchaseRates(int k) {
    if(component(k)) {
        if(k==MatMarrow)return {};
        if(k==MatSterile || k==MatFilter || k==MatKelp || k==MatBrine || k==MatForceps || k==MatScale || k==MatFlask)
            return {55,20,25};
        if(k==MatMeter || k==MatBlank || k==MatLamp || k==MatQuartz || k==MatLoom || k==MatDriver || k==MatOpticKey)
            return {18,26,55};
        return {17,55,32};
    }
    if(roomKey(k))return questKey(k)?PurchaseRates{}:PurchaseRates{29,41,53};
    switch(k) {
    case Water: case Ration: return {55,42,18};
    case Patch: case Bandage: case Trauma: case Antiserum: return {64,26,12};
    case Stim: case Salts: return {54,18,38};
    case SplitJaw: case SumpMucus: return {64,28,9};
    case GallBladder: case HaloEye: return {64,11,36};
    case NerveWhorl: return {38,14,52};
    case RaspHock: case CankerBladder: case ChoirReed: case PorterDisc: case TollGland:
    case ChoirLarynx: case PorterTendon: case TollThumb: return {64,28,24};
    case HartHeart: case BellYoke: case KilnLung:
    case HartAntler: case BellClapper: case KilnRib: return {32,64,24};
    case VeninFang: case HaloFilament: case OperatorNode: case ListenerDrum: case MothAntenna: case NegativePetal:
    case OperatorCord: case ListenerHorn: case MothWing: case NegativeLens: return {21,15,64};
    case Sample: return {61,36,12};
    case Amber: return {17,59,31};
    case Pearl: return {53,8,39};
    case Idol: return {8,19,41};
    case Tape: return {32,64,21};
    case Cable: return {16,64,42};
    case Motor: return {9,64,22};
    case Courier: case Survey: case Hauler: case Webbing: return {38,64,17};
    case Shell: case Visor: case Weave: case Carapace: case Liner: return {17,59,31};
    case Lumen: case Vesper: case Keel: case Shrike: case Morrow: case Breaker: case Toll: return {11,64,42};
    case TanglePad: case FogCapsule: return {26,54,21};
    case Flare: case Glowstick: case FlareBulb: return {43,22,53};
    case Recording: case BlackBox: case Cassette: return {29,8,64};
    case Coil: case Circuit: case Cell: return {11,34,64};
    case Torch: case NightGlass: case EchoLure: return {22,35,61};
    case Prism: case Oracle: case Reservoir: case Flux:
    case Hush: case Surge: case Echo: case Glass:
    case Pinpoint: case Horizon: case Drum: case Flywheel: case Choke: case Veil:
    case Gyro: case Cascade: case Laser: case DuskCoil: case RedlineCoil: return {8,41,64};
    case QuickMag: case WellMag: case SpineMag: case HeelMag:
    case Spur: case Walnut: case Rake: case Post: case Cradle: case Strut: case Lance: case Stub:
        return {8,64,41};
    case Dross: case Fray: case Damp: case SaltShot: return {7,42,55};
    case Aurora: case Razor: case Needle: case Furnace: return {11,38,64};
    case LumenShard: case VesperRibbon: case KiteSpark: case Buck: return {12,36,64};
    case LumenCinder: case VesperLace: case KiteWisp: case Slug: return {9,48,57};
    default: return {0,0,0};
    }
}
constexpr int searchMastery=6000, raidSearchCredit=25;
constexpr int searchTicks(float discoveries) {
    return 132-int(std::clamp(discoveries,0.f,float(searchMastery))*57/searchMastery+.5f);
}
struct ProfileData {
    int runs = 0, done = 0;
    int accepted = 0, secured = 0;
    Bag stash{};
    Loadout gear{};
    std::array<float, 4> xp{};
    wear::Wardrobe wardrobe{};
};
// Saved builds are patterns. They never contain ammunition, an item count
// or a pointer to a weapon. A lost gun leaves its pattern behind.
constexpr int buildLimit=24, buildNameLength=20;
struct WeaponBuild {
    Item frame=None;
    Kit::Sockets parts{};
    std::array<char,buildNameLength+1> name{};
    bool valid() const;
    bool operator==(const WeaponBuild &b) const {
        return frame==b.frame && parts==b.parts && name==b.name;
    }
};
using BuildBook=std::array<WeaponBuild,buildLimit>;
static_assert(sizeof(WeaponBuild)==33,"Version WB01 before changing the saved build format");
// Rejection is checked before awarding experience for this dose. Keeping
// a capped count (including rejected doses) avoids a permanent unlucky streak.
struct Tolerance {
    static constexpr int start=25, floor=3, interval=3, trained=(start-floor)*interval;
    uint8_t doses=0, trace=0;
    int risk() const {return std::max(floor,start-doses/interval);}
    bool valid() const {return doses<=trained && trace<=3;}
    bool swallow(int percentile) {
        const bool kept=percentile>=risk();
        if(doses<trained)++doses;
        if(kept && trace<3)++trace;
        return kept;
    }
    bool operator==(Tolerance t) const {return doses==t.doses && trace==t.trace;}
};
static_assert(sizeof(Tolerance)==2);
#include "facility-state.hpp"
struct Profile : ProfileData {
    facility::State facilities{};
    BuildBook builds{};
    HuntRecord horrorKills{};
    Tolerance tolerance{};
    uint8_t shelves=0;
    void syncStash() {stash.rowLimit=uint8_t(stashRows(done,shelves));}
    void emptyStash() {stash={};syncStash();}
    int specimenStock(Item part) const;
    Kit weapon(Slot s) const;
    std::array<int,Count> spares() const;
    Pockets stored, packed;
    // Only old solo saves can have undelivered CR when the stash is full.
    // Shops and the exchange always use the actual items in stash[Credits].
    int legacyCredits = 0;
    void placeLegacyCredits() {
        if (legacyCredits>0) legacyCredits-=stash.depositCredits(legacyCredits);
    }
    // Safehouse-only scratch grid. The disk and the host retain the exact
    // pieces until every last one has a home back in permanent storage.
    Bag table{};
    Pockets staged;
    bool clearTable();
    Profile();
    bool valid() const;
    bool canIssue(Item item) const;
};
bool writeProfile(std::ostream &out, const Profile &profile);
bool readProfile(std::istream &in, Profile &profile);
enum class Problem : uint8_t {
    Generic, NeedPack, NoRoom, Overweight, TooSmall, WrongSlot, Incompatible, Missing,
    NeedReady, AlreadyFull, NoMount, NoLight, NoVision, NoArm, Busy, Limit, OutOfReach, NoCredit, Disabled, Cycle, Loaded, NoAmmo, FullStack, UseReload, SocketFull, Searching, Winded, QuoteChanged, SellerFull, Locked, Workbench, ActiveDose, NeedKey, BringKey, Count
};
const char *explain(Problem error);
} // namespace dc
