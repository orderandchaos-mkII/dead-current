#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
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
    RedReel, DiverBell, Count, None = 255
};
enum Wear : int { Holster, Sling, Back, Head, Body, Rig, Backpack, WearCount };
// Raid-only relics have no loose-prop or safehouse index. Keep both
// persistent tables independent of future additions to the encounter deck.
constexpr int permanentItems=RedReel;
constexpr int surfaceItems=RelaySlip; // Paper travels inside a container. It has no loose mesh.
constexpr bool scrap(int k) {return k>=RelaySlip && k<=FerrySlip;}
constexpr int clients = 6;
constexpr int pocketCount = 4, rigCount = 6, readyCount = pocketCount + rigCount;
constexpr int maxCargo = 24, cellCount = readyCount + maxCargo, keyCount = 7;
constexpr int partCount = 5, headMount = 3 * partCount, chestMount = headMount + 1;
constexpr float maxLoad = 36.f;
constexpr int mount(int weapon, int part) { return weapon * partCount + part; }
constexpr bool isItem(int k) { return k >= 0 && k < Count; }
constexpr bool isAmmo(int k) { return k>=LumenShard && k<=KiteWisp; }
constexpr Item ammoFor(int frame) { return frame>=Lumen && frame<=Kite ? Item(LumenShard+frame-Lumen) : None; }
constexpr Item rareAmmo(int frame) { return frame>=Lumen && frame<=Kite ? Item(LumenCinder+frame-Lumen) : None; }
constexpr bool compatibleCharge(int frame,int k) { return isAmmo(k) && (k==ammoFor(frame) || k==rareAmmo(frame)); }
constexpr bool specimen(int k) { return k>=SplitJaw && k<=NerveWhorl; }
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
    case HaloEye: case SumpMucus: return 3;
    case NerveWhorl: return 2;
    default: return 1;
    }
}
constexpr bool isStackable(int k) { return maxStack(k)>1; }
constexpr int stockLot(int k) {
    return k==LumenShard ? 12 : k==VesperRibbon ? 18 : k==KiteSpark ? 8 :
           k==LumenCinder ? 6 : k==VesperLace ? 9 : k==KiteWisp ? 8 : 1;
}
constexpr bool usable(int k) { return (k >= Water && k <= Cell) || (k >= Bandage && k <= Glowstick) || (k >= Antiserum && k <= TanglePad); }
constexpr bool medical(int k) { return k == Patch || k == Antiserum || (k >= Bandage && k <= Salts); }
constexpr bool isFrame(int k) { return k >= Lumen && k <= Kite; }
constexpr bool isArmour(int k) { return k >= Shell && k <= Carapace; }
constexpr bool isPack(int k) { return k >= Satchel && k <= Hauler; }
constexpr bool holdsItems(int k) { return isPack(k) || k == Webbing; }
constexpr bool isModule(int k) { return (k >= Prism && k <= Glass) || (k >= Torch && k <= Liner); }
constexpr bool isGear(int k) { return k >= Satchel && k <= Kite; }
// The rig is a single six-wide strip. Flat salvage and modules can be
// packed manually. Only supplies and energy go there on quick transfer.
constexpr bool fitsRig(int k) { return isItem(k) && !isGear(k); }
// A bid never puts a find on the shelf. New catalogue entries have no
// retail route until one counter deliberately takes them on.
constexpr int stockist(int k) {
    switch(k) {
    case Water: case Ration: case Patch: case Cell: case Bandage: case Trauma:
    case Stim: case Salts: case Flare: case Glowstick: case Antiserum: case FlareBulb:
        return 0;
    case Courier: case Survey: case Webbing: case Shell: case Visor: case Weave:
    case Lumen: case Vesper: case FogCapsule: case TanglePad:
        return 1;
    case Prism: case Reservoir: case Flux: case Hush: case Surge: case Echo: case Glass:
    case Torch: case Liner: case EchoLure: case LumenShard: case VesperRibbon: case KiteSpark:
        return 2;
    default: return -1;
    }
}
constexpr bool sold(int k) { return stockist(k)>=0; }
constexpr int cargoSize(Item k) {
    return k == Webbing ? rigCount : k == Satchel ? 6 : k == Courier ? 12 : k == Survey ? 18 : k == Hauler ? maxCargo : 0;
}
constexpr int guard(Item k) {
    return k == Shell ? 37 : k == Visor ? 59 : k == Weave ? 18 : k == Carapace ? 28 : k == Liner ? 6 : 0;
}
constexpr int fits(int k) {
    return k == Kite ? Holster : k == Lumen || k == Vesper ? Sling : isPack(k) ? Backpack :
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
    {"Patch", .3f, 30, -1, "+40 health"},
    {"Cell", .6f, 45, -1, "Opens into 18 Lumen shards"},
    {"Cable", 2, 40, -1, "Insulated copper spool"},
    {"Motor", 6, 130, -1, "Heavy pump salvage"},
    {"Tape", .4f, 35, -1, "Waterproof repair tape"},
    {"Circuit", .8f, 80, -1, "Switchboard salvage"},
    {"Amber", .2f, 310, -1, "Hollow resin, warm to the touch"},
    {"Pearl", .1f, 620, -1, "A small, cold heartbeat"},
    {"Recording", 1, 100, -1, "Dead air / extract to deliver"},
    {"Sample", 3, 220, -1, "Milk teeth / extract to deliver"},
    {"Black box", 5, 300, -1, "Night shift / extract to deliver"},
    {"Prism", .6f, 75, 0, "1.5-4x optic"},
    {"Oracle", .8f, 160, 0, "2-6x / Lumen only"},
    {"Reservoir", 2, 90, 1, "+8 energy / slow refresh"},
    {"Flux", 1, 120, 1, "Faster / excludes Hush"},
    {"Hush", 1, 85, 2, "Quiet / -5 power"},
    {"Surge", 1.4f, 130, 2, "+10 power / slower"},
    {"Echo", .3f, 60, 3, "+5 power / needs Flux"},
    {"Glass", .4f, 55, 3, "+2x / needs optic"},
    {"Bandage", .1f, 12, -1, "Stops a light bleed / +12"},
    {"Trauma kit", .95f, 98, -1, "Bleeding and fractures / +70"},
    {"Stimulant", .15f, 46, -1, "+55 stamina"},
    {"Salts", .12f, 27, -1, "+25 water / +25 stamina"},
    {"Flare", .45f, 32, -1, "Bright red light / 45 sec"},
    {"Glow stick", .1f, 14, -1, "Soft green light / 120 sec"},
    {"Torch", .35f, 45, 4, "Helmet or frame / L to toggle"},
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
    {"Lumen", 5, 124, -1, "Long arm / high power"},
    {"Vesper", 4, 152, -1, "Long arm / rapid pulses"},
    {"Kite", 1.1f, 0, -1, "Pulse pistol / free issue"},
    {"Cassette", .2f, 58, -1, "Pirate radio master tape"},
    {"Coil", 1.4f, 95, -1, "Relay induction coil"},
    {"Salt idol", .6f, 450, -1, "Carved before the flood"},
    {"Antiserum", .15f, 49, -1, "Clears Venin poison"},
    {"Fog capsule", .34f, 42, -1, "Breaks sight in a dense cloud"},
    {"Echo lure", .24f, 29, -1, "Repeats a stolen voice"},
    {"Flare bulb", .22f, 53, -1, "Briefly dazzles nearby pursuers"},
    {"Tangle pad", .56f, 61, -1, "Holds the first pursuer to cross it"},
    {"Lumen shard", .024f, 3, -1, "Lumen / 24 per stack"},
    {"Vesper ribbon", .018f, 2, -1, "Vesper / 54 per stack"},
    {"Kite spark", .014f, 1, -1, "Kite / 32 per stack"},
    {"Lumen cinder", .036f, 7, -1, "Lumen / heavy pulse, steeper arc"},
    {"Vesper lace", .016f, 5, -1, "Vesper / lower power, flatter arc"},
    {"Kite wisp", .011f, 4, -1, "Kite / long reach, lighter hit"},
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
    {"Diver's bell", .4f, 0, -1, "CURSED"}
};
static_assert(sizeof(items) / sizeof(items[0]) == Count);
struct Size {
    int w, h;
    int area() const { return w * h; }
};
constexpr Size footprint(Item k, bool rotate = false) {
    Size s{1, 1};
    switch (k) {
    case Trauma: case Cable: case Coil: case Reservoir: case Oracle: case Kite: case Satchel:
        s = {2, 1}; break;
    case Sample: case Liner: case Idol: case SplitJaw: s = {1, 2}; break;
    case Shell: case Visor: case Motor: case Courier: case Webbing: case NightGlass:
        s = {2, 2}; break;
    case Survey: case Weave: case Carapace: s = {2, 3}; break;
    case BlackBox: s = {3, 2}; break;
    case Hauler: s = {3, 3}; break;
    case Lumen: case Vesper: s = {4, 2}; break;
    default: break;
    }
    return rotate ? Size{s.h, s.w} : s;
}
constexpr int storeWidth = 8, storeRows = 32, storeSize = storeWidth * storeRows, packWidth = 6;
struct Bag : std::array<uint16_t, Count> {
    // Each physical supply stack has a position, item ID and number of units.
    std::array<uint16_t, Count> places{};
    std::array<uint16_t,storeSize> stacks{};
    Item stackAt(int pos) const;
    int unitsAt(int pos) const;
    int stackPos(Item k,uint32_t key=0) const;
    int stackCount(Item k) const;
    bool putStack(Item k,int count,int pos=-1);
    bool pullStack(Item k,int count,int pos=-1);
    bool moveStack(Item k,int count,int from,int to);
    // The first equipment copy is kept in places. Additional copies have
    // their own anchor and orientation, keyed like their wear or bag tree.
    int copyAt(int pos) const;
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
struct Kit {
    Item frame = None;
    std::array<Item, partCount> parts{None, None, None, None, None};
    uint8_t charge = 0;
    // None denotes the standard load. An empty frame remembers the last
    // payload so the next reload prefers matching reserve stacks.
    Item payload=None;
    Item ammo() const {return payload==None ? ammoFor(frame) : payload;}
    Item alternate() const {return payload==None ? rareAmmo(frame) : ammoFor(frame);}
    bool accepts(Item k) const {
        return compatibleCharge(frame,k) && (!charge || k==ammo());
    }
    void choose(Item k) {payload=k==ammoFor(frame) ? None : k;}
    bool has(Item k) const { return std::find(parts.begin(), parts.end(), k) != parts.end(); }
    int capacity() const {
        return frame == None ? 0 : (frame == Kite ? 8 : frame == Vesper ? 18 : 12) + (has(Reservoir) ? 8 : 0);
    }
    float cooldown() const {
        return (frame == Kite ? .34f : frame == Vesper ? .17f : .29f) *
               (has(Flux) ? .75f : 1) * (has(Surge) ? 1.25f : 1);
    }
    PulseProfile pulse() const;
    float power() const {return pulse().power;}
    float zoom() const { return (has(Oracle) ? 6 : has(Prism) ? 4 : 0) + (has(Glass) ? 2 : 0); }
    bool valid() const;
    int fitted() const { return partCount - int(std::count(parts.begin(),parts.end(),None)); }
    float extraWeight() const;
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
    std::array<uint8_t,cellCount> extra{};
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
    Item &socket(int i) {
        if (i == headMount) return helmetMod;
        if (i == chestMount) return armourMod;
        return arms[i / partCount].parts[i % partCount];
    }
    int capacity() const { return cargoSize(wear(Backpack)); }
    bool turned(int i) const { return i >= 0 && i < cellCount && (turns & (uint64_t(1) << i)); }
    int units(int i) const { return i>=0 && i<cellCount && cells[i]!=None ? 1+extra[i] : 0; }
    void set(int i, Item k, bool rotate = false, uint8_t damage = 0, int units = 1) {
        extra[i]=isStackable(k) ? uint8_t(units-1) : 0;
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
    bool changeCharge(int slot);
    int fill(int slot);
    bool hasAmmo(int slot) const;
    int condition(int slot) const {
        return (slot==Head || slot==Body) && isArmour(wear(slot)) ? 100 - wornLoss[slot-Head] : 0;
    }
    bool accepts(int index, Item k) const;
    int space(Item k, bool &rotate) const;
    bool compact(std::array<int, cellCount> *moved = nullptr);
    bool lamp() const { return helmetMod == Torch || arms[active].has(Torch); }
    bool valid() const;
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
    std::array<uint8_t,maxCargo> extra{};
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
    bool consume(Item item);
    int emptyCopy(const Bag &stock, Item k) const;
    bool removeEmpty(Bag &stock, Item k, uint32_t copy = 0);
    void addLoss(const Loadout &gear, const Bag &existing = {});
    void encode(std::vector<uint8_t> &out) const;
    bool decode(const uint8_t *data, size_t size, size_t &offset);
};
struct Mission {
    const char *name;
    Item item;
    int site, building, reward, district, vendor;
    const char *brief;
};
inline constexpr Mission jobs[] = {
    {"Dead air", Recording, 0, 0, 140, 0, 0, "My brother went off air in 1986. Last night his voice came back."},
    {"Milk teeth", Sample, 31, 3, 240, 0, 1, "Something has been growing in the cold store. I need a sample."},
    {"Night shift", BlackBox, 30, 1, 320, 0, 2, "The factory fired up on its own. Find out who clocked in."},
    {"Salt hymn", Idol, 0, 0, 340, 1, 0, "They dug a choir out of the mud. Bring me the idol before it sings."},
    {"Undercurrent", Coil, 30, 1, 225, 1, 2, "The pumps are picking up a signal from below. I need the old coil."}
};
inline constexpr Item enclosure[] = {RelaySlip,ColdSlip,SpindleSlip,ChapelSlip,DrainSlip};
static_assert(std::size(jobs)==std::size(enclosure));
inline constexpr int jobCount = int(std::size(jobs)), jobMask = (1 << jobCount)-1;
static_assert(jobCount <= 8);
inline constexpr const char *traders[] = {"Mara", "Vale", "Ion"};
// Each counter has its own use for scrap. Percentages apply to the
// current market, before armour wear. Keep appraisal out of the item view.
struct PurchaseRates {
    int mara,vale,ion;
    constexpr int at(int buyer) const { return buyer==0?mara:buyer==1?vale:buyer==2?ion:0; }
};
constexpr PurchaseRates purchaseRates(int k) {
    switch(k) {
    case Water: case Ration: return {55,42,18};
    case Patch: case Bandage: case Trauma: case Antiserum: return {64,26,12};
    case Stim: case Salts: return {54,18,38};
    case SplitJaw: case SumpMucus: return {64,28,9};
    case GallBladder: case HaloEye: return {64,11,36};
    case NerveWhorl: return {38,14,52};
    case Sample: return {61,36,12};
    case Amber: return {17,59,31};
    case Pearl: return {53,8,39};
    case Idol: return {8,19,41};
    case Tape: return {32,64,21};
    case Cable: return {16,64,42};
    case Motor: return {9,64,22};
    case Courier: case Survey: case Hauler: case Webbing: return {38,64,17};
    case Shell: case Visor: case Weave: case Carapace: case Liner: return {17,59,31};
    case Lumen: case Vesper: return {11,64,42};
    case TanglePad: case FogCapsule: return {26,54,21};
    case Flare: case Glowstick: case FlareBulb: return {43,22,53};
    case Recording: case BlackBox: case Cassette: return {29,8,64};
    case Coil: case Circuit: case Cell: return {11,34,64};
    case Torch: case NightGlass: case EchoLure: return {22,35,61};
    case Prism: case Oracle: case Reservoir: case Flux:
    case Hush: case Surge: case Echo: case Glass: return {8,41,64};
    case LumenShard: case VesperRibbon: case KiteSpark: return {12,36,64};
    case LumenCinder: case VesperLace: case KiteWisp: return {9,48,57};
    default: return {0,0,0};
    }
}
constexpr int searchMastery=6000, raidSearchCredit=25;
constexpr int searchTicks(float discoveries) {
    return 132-int(std::clamp(discoveries,0.f,float(searchMastery))*57/searchMastery+.5f);
}
constexpr int raiderCount=5;
struct ProfileData {
    int cash = 200, runs = 0, done = 0;
    uint8_t accepted = 0, secured = 0, raider = 0;
    Bag stash{};
    Loadout gear{};
    std::array<float, 4> xp{};
};
struct Profile : ProfileData {
    Pockets stored, packed;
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
    NeedReady, AlreadyFull, NoMount, NoLight, NoVision, NoArm, Busy, Limit, OutOfReach, NoCredit, HeavyBleed, Cycle, Loaded, NoAmmo, FullStack, UseReload, SocketFull, Searching, Winded, QuoteChanged, Count
};
const char *explain(Problem error);
} // namespace dc
