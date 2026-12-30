#include "game.hpp"
#include "district-activity.hpp"
#include "facilities.hpp"

namespace dc {
namespace {
// Each site owns its random stream. New shelves and additional draws do
// not change other sites, patrols, weather or the next raid's seed.
struct Draws {
    uint32_t state;
    Draws(uint32_t seed,int district,int index) :
        state(seed ^ (district==2 ? 0xad657aebu : district ? 0x53fb61c5u : 0xeb54d4e9u) ^ (uint32_t(index+1)*0x85ebca6bu)) {}
    unsigned below(unsigned limit) {
        uint32_t x=(state+=0x9e3779b9u);
        x^=x>>16; x*=0x7feb352du;
        x^=x>>15; x*=0x846ca68bu;
        x^=x>>16;
        return unsigned((uint64_t(x)*limit)>>32);
    }
    bool percent(unsigned odds) { return below(100)<odds; }
    Item choose(std::initializer_list<Item> group) { return group.begin()[below(unsigned(group.size()))]; }
};
// A find is loose change, not a fixed denomination. The common bands
// span 10-50 CR, with progressively less weight out to the full stack.
int creditAmount(Draws &draw) {
    const unsigned roll=draw.below(1000);
    if (roll<80)  return 1+draw.below(9);
    if (roll<560) return 10+draw.below(15);
    if (roll<890) return 25+draw.below(26);
    if (roll<970) return 51+draw.below(50);
    if (roll<993) return 101+draw.below(100);
    if (roll<998) return 201+draw.below(150);
    return 351+draw.below(maxStack(Credits)-350);
}
void stockCash(Bag &bag,uint32_t seed,WorldState bits,int index) {
    // Roll once per physical slot, independently of dry deliveries, stock
    // and search order. Explicit anchors prevent partial stacks coalescing.
    Draws draw(seed ^ (0x91b85165u*(1u+bits.district)),bits.district,index);
    constexpr unsigned odds[]{55,15,4};
    for (int slot=0;slot<3;++slot)
        if (draw.percent(odds[slot])) bag.putStack(Credits,creditAmount(draw),slot);
}
struct Choice { Item item=None; int weight=0; };
struct Table {
    Pool pool;
    int occupancy;
    Choice choices[11];
};
constexpr Table tables[]={
    {Pool::Clinic,59,{{Bandage,31},{Patch,21},{Trauma,16},{Salts,15},{Stim,9},{Antiserum,8}}},
    {Pool::Works,45,{{Tape,25},{Cable,21},{Cell,16},{Circuit,15},{Coil,12},{Motor,8},{EchoLure,3}}},
    {Pool::Signal,40,{{Circuit,26},{Cassette,24},{Cell,17},{Cable,13},{Torch,10},{Coil,7},{Prism,3}}},
    {Pool::Rations,54,{{Water,40},{Ration,36},{Salts,14},{Glowstick,8},{Bandage,2}}},
    {Pool::Watch,48,{{LumenShard,24},{VesperRibbon,17},{KiteSpark,12},{Flare,13},{FogCapsule,8},
                     {LumenCinder,3},{VesperLace,3},{KiteWisp,3},
                     {Torch,9},{FlareBulb,6},{TanglePad,2}}},
    {Pool::Effects,34,{{Cassette,22},{Bandage,20},{Water,17},{Glowstick,16},{Ration,13},{Tape,8},{Torch,4}}},
    {Pool::Votive,31,{{Cassette,30},{Glowstick,22},{Salts,15},{Flare,13},{EchoLure,12},{Antiserum,8}}}
};
constexpr bool validTables() {
    int next=int(Pool::Clinic);
    for (const auto &t:tables) {
        if (int(t.pool)!=next++ || t.occupancy<12 || t.occupancy>85) return false;
        int sum=0;
        for (auto v:t.choices) {
            if (v.weight<0 || (v.weight>0 && !isItem(v.item))) return false;
            sum+=v.weight;
        }
        if (sum!=100) return false;
    }
    return next==int(Pool::Votive)+1;
}
static_assert(validTables());
// Rounds are a second pick-up beside the gun. Both derive the same roll
// from the bench ID, so taking either one first leaves its partner untouched.
Find displayedWeapon(uint32_t seed,int district,int index,Pool pool,bool rounds,int risk) {
    Draws draw(seed,district,index);
    const bool bench=pool==Pool::BenchGun;
    if (!draw.percent((bench ? 29 : pool==Pool::RackGun ? 34 : 21)+4*risk)) return {};
    const Item frame=bench && draw.percent(48) ? draw.choose({Kite,Kite,Morrow}) :
        draw.choose({Lumen,Lumen,Vesper,Vesper,Breaker,Toll,Shrike,Keel});
    return rounds ? Find{ammoFor(frame),uint8_t(2+draw.below(5))} : Find{frame,1};
}
activity::Exposure hazard(const Site &site,WorldState bits,int surge) {
    if constexpr (mapSize::full) {
        // Never upgrade a starter court, roadside boot, corpse or buried drop.
        if (site.boot() || site.hidden() || site.pool==Pool::Body || site.pool==Pool::Field) return {};
        for (Vec home:world(bits).spawns) if (dist(home,site.display())<36) return {};
        return activity::plan(bits.district).exposure(site.display(),surge);
    }
    for (int i:{1,3}) if (inside(site.display(),world(bits).rooms[i],3)) return {i==surge ? 2 : 1};
    return {};
}

// A late consignment follows the local trade. Keep equipment in work
// cases and lockers, valuables in personal or office storage, and the
// specialist medical and food containers on their own tables.
void consignment(Bag &bag,Pool pool,activity::Exposure zone,Draws &draw) {
    if (!zone.risk) return;
    using activity::Trade;
    const bool active=zone.risk==2;
    switch (pool) {
    case Pool::Medic:
        if (draw.percent(active?52:28)) bag[draw.choose({Trauma,Stim,Antiserum})]++;
        return;
    case Pool::Cooler: case Pool::Produce: return;
    case Pool::Cash: case Pool::Files: case Pool::Suitcase: case Pool::Reliquary:
        if (draw.percent(active?9:4)) bag[draw.choose({Amber,Amber,Amber,Idol,Pearl})]++;
        return;
    case Pool::Locker: case Pool::Duffel: case Pool::Vault:
        if (draw.percent(active?23:12)) bag[draw.choose({NightGlass,Carapace,Hauler,Visor,Weave})]++;
        return;
    case Pool::Recorder:
        if (draw.percent(active?24:11)) bag[draw.choose({Oracle,Horizon,Circuit,Prism})]++;
        return;
    default:break;
    }
    if (!draw.percent(active?18:9)) return;
    switch (zone.trade) {
    case Trade::Works: bag[draw.choose({Flywheel,Drum,Veil,Lance,Cascade,Motor})]++; break;
    case Trade::Signal: bag[draw.choose({Horizon,Oracle,Prism,Oracle,NightGlass})]++; break;
    case Trade::Security: bag[draw.choose({Carapace,NightGlass,Visor,Hauler})]++; break;
    case Trade::Medical: bag[draw.choose({Trauma,Trauma,Antiserum,Stim,Hauler})]++; break;
    case Trade::Supply: bag[draw.choose({Hauler,Hauler,Motor,Survey,Amber})]++; break;
    }
}
}
// Raiders enter with a real pocket stack. Militia have no cargo grid
// while alive, so roll once when the casualty creates its searchable body.
// A new shift in the same actor slot gets a fresh, isolated draw.
int pocketCredits(uint32_t seed,WorldState bits,int actor,int tick) {
    Draws draw(seed ^ (0x465ac51bu*(1u+bits.district)) ^ (uint32_t(tick)*0x9e3779b9u),bits.district,actor);
    return draw.percent(actor>=firstScav ? 14 : 8) ? creditAmount(draw) : 0;
}
bool isSurfaceItem(Item k) {
    if (k==Amber || k==Pearl || k==Idol) return true;
    for (const auto &t:tables)
        for (auto v:t.choices) if (v.weight && v.item==k) return true;
    return false;
}
Find rollFind(uint32_t seed,WorldState bits,int index,int surge) {
    const auto &s=world(bits).sites[index];
    if (!s.loose()) return {};
    const int risk=hazard(s,bits,surge).risk;
    if (s.displayFrame()) return displayedWeapon(seed,bits.district,index,s.pool,false,mapSize::full?risk:0);
    if (s.pool==Pool::Rounds) {
        if (!index || world(bits).sites[index-1].pool!=Pool::BenchGun) return {};
        // A carton and its gun share the bench's risk even across a boundary.
        int benchRisk=hazard(world(bits).sites[index-1],bits,surge).risk;
        return displayedWeapon(seed,bits.district,index-1,Pool::BenchGun,true,mapSize::full?benchRisk:0);
    }
    Draws draw(seed,bits.district,index);
    if (s.pool==Pool::LooseAmmo) {
        if (!draw.percent(71+7*risk)) return {};
        return {draw.choose({KiteSpark,KiteSpark,LumenShard,LumenShard,VesperRibbon,Buck}),
                uint8_t(2+draw.below(5))};
    }
    const Table &table=tables[int(s.pool)-int(Pool::Clinic)];
#ifdef DC_FULL_DISTRICTS
    for(const auto &prize:trial::layout(bits.district).prizes)
        if(prize.site==index)
            return draw.below(10000)<unsigned(prize.perTenThousand)?Find{prize.item,1}:Find{};
#endif
    const int occupancy=table.occupancy-(s.shelf()?0:12)+(mapSize::full?12*risk:risk==2?15:risk==1?8:0);
    if (!draw.percent(occupancy)) return {};
    // A relic replaces the ordinary find. There is only one visible
    // object or stack per point, even on the night's active surge.
    // Prized pieces survive in the till office and on private shelves.
    // A kitchen or medical worktop always keeps its own supply table.
    const bool personal=s.pool==Pool::Votive || s.pool==Pool::Effects || s.pool==Pool::Signal;
    const unsigned rarity=mapSize::full ? (risk==2 ? 750u : risk==1 ? 350u : 120u)
        : (risk==2?320u:risk==1?160u:s.pool==Pool::Votive?140u:35u);
    if ((!mapSize::full || personal) && draw.below(10000)<rarity) {
        const int n=draw.below(100);
        return {n<65 ? Amber : n<95 ? Idol : Pearl,1};
    }
    if (mapSize::full && risk && draw.percent(11*risk)) {
        if (s.pool==Pool::Clinic) return {draw.choose({Antiserum,Trauma,Stim}),1};
        if (s.pool==Pool::Works) return {draw.choose({Circuit,Motor,Coil}),1};
        if (s.pool==Pool::Watch) {
            Item k=draw.choose({KiteWisp,LumenCinder,VesperLace});
            return {k,uint8_t(stockLot(k)/2)};
        }
    }
    int roll=draw.below(100);
    for (auto v:table.choices) if ((roll-=v.weight)<0) {
        const int count=isAmmo(v.item) ? stockLot(v.item)/4+int(draw.below(stockLot(v.item)/2+1)) :
                        isStackable(v.item) && draw.percent(22) ? 2 : 1;
        return {v.item,uint8_t(count)};
    }
    return {};
}
// Independent of the base loot roll, so fitting a station never changes a
// marked weapon, mission parcel, till or street encounter for this seed.
void facility::stock(Loot &box,Pool pool,uint32_t seed,int index,int district,int risk) {
    Draws draw(seed^0xc47a20b9u,district,index);
    auto put=[&](Item k) {
        int units=k==MatPlate?2+draw.below(3) : k==MatFilter?2+draw.below(2) :
            isStackable(k) && draw.percent(32)?2:1;
        box.bag[k]+=units;
    };
    auto extra=[&](int chance,std::initializer_list<Item> options){
        if(draw.percent(chance))put(draw.choose(options));
    };
    // The same basic supplies are useful on a quiet run. Industrial
    // spares and specialist tools concentrate at defended sites.
    auto rare=[&](int chance,std::initializer_list<Item> options){
        extra(risk>=2 ? chance : risk ? chance*2/3 : std::max(1,chance/4),options);
    };
    switch(pool) {
    case Pool::Utility:case Pool::Tackle:case Pool::Service:
        extra(79,{MatPlate,MatPlate,MatVice,MatShuttle,MatTile,MatSnips,MatGauge,MatBlank,MatMeter,MatPlate});
        extra(21,{MatPlate,MatVice,Cable,Coil,Tape,Circuit});
        rare(9,{MatDie,MatRotor,MatQuartz,MatSlide,MatSpigot,MatRivet,MatOpticKey});
        break;
    case Pool::Freight:
        extra(69,{MatPlate,MatCloth,MatTile,MatVice,MatTile,MatBlank,MatPlate,MatShuttle,MatKelp,MatBrine});
        rare(16,{MatSlide,MatDie,MatRotor,MatBraid,MatFlask,MatQuartz,MatLamp,MatSpigot,MatRivet});
        break;
    case Pool::Medic:
        extra(73,{MatFilter,MatFilter,MatBrine,MatBrine,MatForceps,MatCloth});
        rare(10,{MatLamp,MatScale,MatFlask});
        break;
    case Pool::Suitcase:case Pool::Duffel:case Pool::Field:
        extra(63,{MatShuttle,MatCloth,MatCloth,MatCloth,MatFilter,MatKelp,MatKelp,MatBrine,MatAwl,MatShears});
        rare(6,{MatBraid,MatFlask,MatBraid,MatGauge});
        break;
    case Pool::Files:case Pool::Recorder:
        extra(86,{MatBlank,MatMeter,MatSnips,MatBlank,MatOpticKey});
        rare(12,{MatQuartz,MatLamp});
        break;
    default:break;
    }
}
const char *facility::source(Item k) {
    switch(k) {
    case MatCloth:case MatShuttle:case MatAwl:case MatShears:case MatBraid:return "Duffels and travel cases";
    case MatFilter:case MatBrine:case MatForceps:case MatScale:case MatLamp:case MatFlask:return "Medical stores and first aid kits";
    case MatKelp:return "Field satchels and freight cases";
    case MatBlank:case MatQuartz:case MatMeter:case MatOpticKey:return "Recorder cases and service kits";
    case MatSnips:case MatVice:case MatPlate:case MatTile:case MatGauge:return "Tool chests and service kits";
    case MatDie:case MatSlide:case MatRotor:case MatRivet:case MatSpigot:return "Tool chests and freight cases";
    case MatLoom:case MatMarrow:return "Service table";
    case MatSeal:return "Cutting table";
    case MatSterile:return "Medical bench";
    case MatBush:return "Weapons bench";
    case MatDriver:return "Mod bench";
    case MatPanel:return "Armour press";
    case Motor:case Cable:case Circuit:case Tape:case Coil:return "Freight cases and service kits";
    case Bandage:return "Service table or first aid kits";
    case Salts:case Water:return "Galley or provision cases";
    case KiteSpark:case LumenShard:case VesperRibbon:return "Weapons bench or ammo cases";
    case Glass:case Prism:return "Mod bench or weapons cases";
    case Cell:return "Service kits and recorders";
    case Cassette:return "Travel cases and recorders";
    case Courier:case Survey:return "Empty a spare pack into the stash";
    case Lumen:return "Unload and strip a spare Lumen";
    case SplitJaw:return "Hunt a Rasp";
    case GallBladder:return "Hunt a Venin";
    case SumpMucus:return "Hunt a Canker";
    case HaloEye:return "Hunt a Halo";
    case NerveWhorl:return "Hollow remains and buried caches";
    default:return "Unpack into the stash";
    }
}
void stockContainer(Loot &box,uint32_t seed,WorldState bits,int index,int surge) {
    const Site &s=world(bits).sites[index];
    const auto zone=hazard(s,bits,surge);
    const int risk=zone.risk;
    Draws draw(seed,bits.district,index);
    auto &bag=box.bag;
    if(mapSize::full)facility::stock(box,s.pool,seed,index,bits.district,risk);
    auto energy=[&](Item type) {
        const int lot=stockLot(type);
        bag[type]+=lot/2+draw.below(lot+1);
    };
#ifdef DC_BLACKPINE
    // Ground-floor cases on the two fitting benches. Use the raid's
    // per-site draw, keeping other finds and mission items independent.
    if (bits.district==mapSize::blackpine && !s.level && s.pool==Pool::Tackle) {
        const auto &rooms=world(bits).rooms;
        if (inside(s.display(),rooms[2])) {
            bag[draw.choose({Spur,Walnut,Rake,Post,Strut,Cradle,Choke,Stub,QuickMag})]++;
            if (draw.percent(24)) bag[draw.choose({Flywheel,Lance,WellMag,Veil})]++;
            return;
        }
        if (inside(s.display(),rooms[1])) {
            bag[draw.choose({Pinpoint,Pinpoint,Prism,Prism,Oracle,Oracle,Horizon})]++;
            if (draw.percent(26)) bag[draw.choose({Laser,Glass,Gyro})]++;
            return;
        }
    }
#endif
    if (s.pool==Pool::AmmoBox) {
        // Sealed issue. A useful standard lot and occasionally another
        // grade of the same cartridge. Never roll equipment or papers here.
        const Item frame=draw.choose({Kite,Lumen,Lumen,Vesper,Breaker});
        energy(ammoFor(frame));
        const auto tiers=ammoTypes(frame);
        if (mapSize::full && risk && draw.percent(6*risk)) energy(tiers[3]);
        else if(draw.percent(12+7*risk)) energy(tiers[2]);
        else if(draw.percent(38)) energy(tiers[0]);
        return;
    }
    if (s.boot()) {
        // Commuters, first aid and roadside repair. This is a low-stakes
        // search, even beside an extraction or a military compound.
        if (draw.percent(14)) return;
        bag[draw.choose({Water,Tape,Bandage,Glowstick,Ration,Cassette,Cable})]++;
        if (draw.percent(46)) bag[draw.choose({Tape,Cell,Water,Patch,Cable,Torch})]++;
        if (draw.percent(8)) bag[draw.choose({Flare,Salts,Coil,Circuit})]++;
        return;
    }
    if (mapSize::full && s.pool==Pool::Freight) {
        // Always worth opening. A loading bay full of matching cases
        // supplies the local trade without becoming an armoury.
        bag[draw.choose({Cable,Tape,Motor,Circuit,Tape,Cell,Bandage})]++;
        if (draw.percent(18+5*risk)) bag[draw.choose({Patch,Water,Coil,Flare,Glowstick,Salts})]++;
        if (draw.percent(9+6*risk)) energy(draw.choose({LumenShard,VesperRibbon,KiteSpark,Buck}));
        if (draw.percent(3+2*risk)) bag[draw.choose({Trauma,Antiserum,Torch,Webbing})]++;
        consignment(bag,s.pool,zone,draw);
        return;
    }
    if (s.weapon()) {
        const bool large=s.pool==Pool::WeaponCrate, pod=s.pool==Pool::Pod;
        // Each family carries its own energy even if the frame is absent.
        // A compact case can never produce a long frame.
        const Item frame=large ? draw.choose({Lumen,Lumen,Vesper,Keel,Breaker,Breaker}) :
                         pod ? draw.choose({Vesper,Shrike,Toll}) : draw.percent(53) ? Kite : Morrow;
        energy(ammoFor(frame));
        const Item extended=isSidearm(frame)?HeelMag:ammoFor(frame)==VesperRibbon?SpineMag:WellMag;
        const Item module=isSidearm(frame) ? draw.choose({Torch,Laser,Pinpoint,Spur,Walnut,Hush,Gyro,QuickMag,extended}) :
            isShotgun(frame) ? draw.choose({Choke,Choke,Stub,Post,Cradle,Pinpoint,Hush,Torch,Laser}) :
            draw.choose({Prism,Reservoir,Flux,Hush,Surge,Torch,Strut,Rake,Lance,Drum,Flywheel,QuickMag,extended,
                         DuskCoil,risk ? RedlineCoil : DuskCoil});
        if (large || pod || draw.percent(43)) bag[module]++;
        const int odds[]={14,22,30}, transit[]={25,32,41}, heavy[]={32,41,56};
        if (draw.percent(large ? heavy[risk] : pod ? transit[risk] : odds[risk])) {
            bag[frame]++;
            if (draw.percent(large ? 25 : 16)) {
                Kit fitted{frame};
                const Item installed=module==Torch ? Laser : Torch;
                fitted.parts[items[installed].slot]=installed;
                if (large && draw.percent(31)) {
                    const Item bonus=isShotgun(frame) ? Choke : frame==Vesper ? Gyro : Horizon;
                    fitted.parts[items[bonus].slot]=bonus;
                }
                box.packs.setKit(Pockets::storeKey(frame),fitted);
            }
        }
        bag[draw.choose({Bandage,FogCapsule,FlareBulb,TanglePad,Cell,Glowstick,EchoLure})]++;
        if (large && draw.percent(risk==2?41:25))
            bag[draw.choose({Weave,Shell,Visor,Webbing,NightGlass})]++;
        const auto tiers=ammoTypes(frame);
        if (mapSize::full && risk && draw.percent(5*risk)) energy(tiers[3]);
        else if (draw.percent(14)) energy(tiers[2]);
        else if (draw.percent(large ? 9 : 4)) energy(tiers[3]);
        else if (draw.percent(22)) energy(tiers[0]);
        return;
    }
    if (s.pool==Pool::Field) {
        for (Item k : {Tape,Water,Bandage,Glowstick,Survey,Cable,Torch}) bag[k]++;
        return;
    }
    if (s.pool==Pool::Body) {
        Draws pockets(seed^0xaed3342bu,bits.district,index);
        if (pockets.percent(8)) bag[Credits]=creditAmount(pockets);
        for (Item k : {Shell,Torch,Kite,Bandage}) bag[k]++;
        energy(KiteSpark);
        return;
    }
    if (s.pool==Pool::Cash) stockCash(bag,seed,bits,index);
    // A missed delivery can leave a container empty. Keep the searchable
    // prop, the sealed tins and the separate job records in every raid.
    if (mapSize::full && index>=2 && s.pool!=Pool::Vault && s.pool!=Pool::Locker &&
        s.pool!=Pool::Medic && s.pool!=Pool::Recorder) {
        const unsigned dry=(s.pool==Pool::Drum || s.pool==Pool::Suitcase || s.pool==Pool::Files)
            ? 26 : (s.pool==Pool::Service || s.pool==Pool::Cooler) ? 20 : 14;
        if (draw.percent(dry-5*risk)) return;
    }
    const bool vault=s.pool==Pool::Vault;
    const bool bulk=s.pool==Pool::Freight || vault;
    const bool soft=s.pool==Pool::Duffel;
    auto add=[&](std::initializer_list<Item> selection){ bag[draw.choose(selection)]++; };
    auto bonus=[&](unsigned pct,std::initializer_list<Item> selection){ if (draw.percent(pct)) add(selection); };
    // Specialty containers replace the generic salvage draws. A family can
    // be recognised across districts even where the room bonus differs.
    switch (s.pool) {
    case Pool::Medic:
        if (s.level) {
            // The marked dry-floor station always offers a way to stop
            // a severe bleed. Either two dressings or one trauma kit.
            if(draw.percent(30))bag[Trauma]++;
            else bag[Bandage]+=2;
            bonus(44,{Patch,Water,Salts});
            break;
        }
        add({Bandage,Patch,Trauma});
        add({Bandage,Trauma,Stim,Salts,Antiserum});
        bonus(24,{Antiserum,Patch});
        break;
    case Pool::Cooler:
        bag[Water]++;
        add({Ration,Salts,Water});
        bonus(23,{Stim,Antiserum});
        break;
    case Pool::Suitcase:
        add({Cassette,Water,Torch,Ration,Salts});
        bonus(67,{Bandage,Patch,Glowstick,Tape});
        bonus(21,{Webbing,Courier,Survey});
        break;
    case Pool::Cash:
        add({Circuit,Cassette,Tape,Salts});
        bonus(16,{Cell,Coil,Prism});
        break;
    case Pool::Files:
        add({Cassette,Tape,Circuit});
        bonus(52,{Cassette,Cell,Cable,Coil});
        break;
    case Pool::Tackle:
        add({Glowstick,Flare,Tape,Cable});
        bonus(62,{TanglePad,EchoLure,FlareBulb});
        break;
    case Pool::Recorder:
        bag[Cassette]++;
        add({Cell,Cable,Circuit,Coil});
        bonus(32,{EchoLure,Prism,Flux});
        break;
    case Pool::Locker:
        add({Shell,Webbing,Weave,Courier,Torch});
        bonus(63,{KiteSpark,LumenShard,VesperRibbon,Buck,Flare});
        bonus(28,{Dross,Fray,Damp,SaltShot});
        bonus(17,{Visor,Survey,Liner});
        bonus(27,{Laser,Spur,Walnut,Post,Rake,Cradle,Strut,Stub});
        break;
    case Pool::Reliquary:
        add({Cassette,Salts,Glowstick,Amber});
        bonus(34,{Antiserum,Idol,EchoLure});
        break;
    case Pool::Produce:
        add({Water,Ration});
        add({Ration,Salts,Water});
        bonus(47,{Tape,Bandage,Glowstick});
        break;
    case Pool::Drum:
        add({Water,Cell,Cable});
        bonus(71,{Motor,Tape,FogCapsule,Coil});
        break;
    case Pool::Duffel: {
        bag[draw.choose({Water,Ration,Salts,Stim})]++;
        bag[draw.choose({Bandage,Trauma,Patch,Antiserum})]++;
        if (draw.percent(70)) bag[draw.choose({Glowstick,Flare,Torch})]++;
        if (draw.percent(27)) bag[draw.choose({Webbing,Courier,Survey})]++;
        break;
    }
    default:
        add({Cable,Motor,Tape,Circuit,Cassette,Coil});
        if (s.pool==Pool::Service) bag[draw.choose({Tape,Cable,Motor,Circuit,Cell})]++;
        if (bulk || draw.percent(48))
            bag[draw.choose({Water,Cell,Bandage,Patch,Flare,Glowstick,Ration})]++;
        if (draw.percent(vault?90:bulk?38:16))
            bag[draw.choose({Prism,Oracle,Reservoir,Flux,Hush,Surge,Echo,Glass,Pinpoint,Horizon,
                             Drum,Flywheel,Choke,Veil,Gyro,Cascade,Laser,Spur,Walnut,Rake,
                             Post,Cradle,Strut,Lance,Stub,QuickMag,WellMag,SpineMag,HeelMag})]++;
        if (vault) bag[draw.choose({NightGlass,Carapace,Visor,Hauler,Vesper,Keel,Breaker})]++;
        else if (bulk && draw.percent(32)) bag[draw.choose({Weave,Shell,Webbing,Courier,Survey,Lumen,Shrike,Toll})]++;
        else if (!bulk && draw.percent(7)) bag[draw.choose({Liner,Webbing,Torch})]++;
    }
    if (!mapSize::full && risk==2 && draw.percent(36)) bag[draw.choose({FlareBulb,Antiserum,Trauma,EchoLure,TanglePad})]++;
    if (vault) bonus(32,{Aurora,Razor,Needle,Furnace});
    if (mapSize::full) consignment(bag,s.pool,zone,draw);
    else if (risk && draw.percent(42)) bag[draw.choose({NightGlass,Carapace,Weave,Survey,Visor,Circuit,Amber})]++;
    if (bulk || soft || s.pool==Pool::Utility || s.pool==Pool::Service)
        bonus(bulk?23:12,{EchoLure,TanglePad,FogCapsule,FlareBulb});
    if (draw.below(1000)<(vault?260u:!mapSize::full && risk?80u:s.pool==Pool::Cash?64u:bulk?22u:soft?12u:6u))
        bag[draw.choose({Amber,Amber,Idol,Pearl})]++;
    bool supplied=false;
    for (Item frame:frames) if (bag[frame]) {
        energy(ammoFor(frame));
        supplied=true;
    }
    if (!supplied && (bulk || soft || s.pool==Pool::Utility || s.pool==Pool::Service) &&
             draw.percent(vault?80:bulk?52:soft?29:26))
        energy(draw.choose({LumenShard,VesperRibbon,KiteSpark,Buck}));
}
} // namespace dc
