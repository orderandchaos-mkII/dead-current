#pragma once
#include <algorithm>
#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <string>
#include <vector>
#include <limits>
#include <memory>
#include "gear.hpp"
#include "specimens.hpp"
#include "extent.hpp"
#include "melee.hpp"
#include "calls.hpp"
#include "visitors.hpp"
#include "tumble.hpp"

namespace dc {
namespace dialogue {
// DCV2 cue order is shared by the baker, AI, roster and recording log.
enum class Cue : uint8_t {
    Idle, Loot, Heard, Sweep, Shadow, Clear, Contact, Hunt, Lost, Fight, Hurt, Spent,
    Horror, Rasp, Venin, Halo, Canker, Terror, Loss, Call, Answer, Signal, Last,
    Bluff, Mercy, Tease, Truce, Extract, Count
};
constexpr int cues = int(Cue::Count);
// One wire byte. The two captivity reactions are shared with player
// raiders, normal combat lines with rivals, orders only with militia.
enum class Bark : uint8_t {
    None, Grab, Taken, Steps, Shots, Incoming, Wound, Lost, Reload,
    Horror, Rasp, Venin, Halo, Canker, Operator, Listener, Hart, Porter,
    Bell, Moth, Collector, Negative, Kiln, Closing, Fighting, StillUp, Bitten,
    Down, Run, Cover, Hold, Check, Flank, Rear, Support, Ack, Set, Blocked,
    Ally, Together, Split, Break, Pinned, Heavy, Infighting, Count
};
struct Library;
struct Reading;
}
constexpr float tick = 1.f / 60, pi = 3.14159265f;
// Three more active nest draws in each full district. Keep two Hollow
// reserves and the special encounter separate from the opening population.
constexpr int hollowCount=mapSize::full?15:6;
constexpr int hollowStart=mapSize::full?13:6;
constexpr int fixedPosts=mapSize::full?14:4;
constexpr int inspections=mapSize::full?6:0;
constexpr int originalPosts=fixedPosts+inspections;
// Extra routes cover the much larger streets and factory yards. The
// district chooses how many to staff. Unused slots have no faction.
constexpr int routePosts=mapSize::full?20:0;
constexpr int watchPosts=originalPosts+routePosts;
constexpr int secondShift=mapSize::full?4:0;
constexpr int firstShift=mapSize::full?32:10;
// First attempts are staggered over the opening seven-second window.
// A watched or occupied approach can defer a guard beyond the window.
constexpr int militiaStart=8*60, militiaReady=15*60;
constexpr float patrolClearance=26.f;
constexpr int militia=firstShift+secondShift;
constexpr int patrolStart=clients+hollowCount+militia;
constexpr int roamingStart=patrolStart+(mapSize::full?29:0);
constexpr int particleSlot=roamingStart+(mapSize::full?12:0);
constexpr int scavCount=mapSize::full?7:4;
constexpr int actors=particleSlot+int(mapSize::full)+visitors+scavCount;
constexpr int raidMinutes=20, limit=raidMinutes*60*60;
// Absolute raid ticks exceed 16 bits at 18:12. Keep counters, short
// durations and wrapping gait phases separate from timestamps.
using RaidTick=int32_t;
constexpr uint8_t scavFaction = 3;
constexpr uint8_t scavSearch = 0x40, listeningWalk = 0x80;
constexpr int firstScav = actors - scavCount, firstVisitor=firstScav-visitors;
static_assert(actors<=127); // signed actor references reserve -1 for no target
constexpr int operatorSlot=firstVisitor+residents;
using std::array;
using std::clamp;
using std::string;
using std::vector;
struct Vec {
    float x = 0, z = 0;
    Vec operator+(Vec p) const { return {x + p.x, z + p.z}; }
    Vec operator-(Vec p) const { return {x - p.x, z - p.z}; }
    Vec operator*(float n) const { return {x * n, z * n}; }
    float len() const { return std::sqrt(x * x + z * z); }
};
inline float dist(Vec a, Vec b) {
    return (a - b).len();
}
inline Vec front(float yaw) {
    return {std::sin(yaw), -std::cos(yaw)};
}
inline Vec right(float yaw) {
    return {std::cos(yaw), std::sin(yaw)};
}
struct Block : Vec {
    float w, d, h, y = 0;
    int sheet = 0;
    // Studio tags the physical treads and the floors separately. Both
    // types are hard cover, including in an otherwise empty stairwell.
    bool stair() const { return sheet==-2; }
    bool deck() const { return sheet==-3; }
    bool bridgeEdge() const { return sheet==-4; }
    bool railing() const { return sheet==-5; }
    // The wire between posts stops bodies but admits light, sound and shots.
    bool openMesh() const { return sheet==-6; }
    // Mature stools are stored only in the brush index. Their dense crown
    // is round. It can slow movement and obscure sight, never stop a shot.
    bool thicket() const { return sheet==-7; }
    bool bank() const { return sheet==-1; }
    bool masonry() const { return sheet==0 || bridgeEdge() || railing(); }
    bool penetrable() const { return !masonry() && !stair() && !deck(); }
    // A raised freight bed can be shot under, but a raider cannot walk
    // through it. Higher jambs leave the walking volume unobstructed.
    bool stopsWalk() const { return stair() || y==0 || (mapSize::full && y<1.88f && y+h>0); }
};
struct Room : Vec {
    float w, d, h;
    const char *name;
};
struct Door : Vec {
    int room;
    bool crosswise=false;
    float width=3.2f;
    Vec normal{}; // Outward normal for a lock on a rotated building.
    Block shape() const {
        const float depth=.26f+width*std::min(std::abs(normal.x),std::abs(normal.z));
        return {{x,z},crosswise?depth:width,crosswise?width:depth,2.9f};
    }
};
struct Light : Vec {
    float y;
    int tint; // 0 blue, 1 rose, 2 mint, 3 amber
};
enum class Pool : uint8_t {
    Search, WeaponCase, WeaponCrate, Utility, Freight, Duffel, Service, Field, Vault,
    Medic, Cooler, Suitcase, Cash, Files, Tackle, Recorder, Locker, Reliquary, Produce, Drum, Pod, Body,
    Clinic, Works, Signal, Rations, Watch, Effects, Votive, Boot, BenchGun, RackGun, WallGun, Rounds, AmmoBox, LooseAmmo
};
struct Site : Vec {
    const char *name;
    // Vec is a walkable approach. The display point is baked from the
    // actual supporting district triangles, in absolute world metres.
    float sx = 0, sy = 0, sz = 0;
    int axis = 0;
    Pool pool = Pool::Search;
    int first=0, vertices=0; // Static lid in the packed district mesh.
    int level=0; // Ground is zero. Supplies on dry floors rest on 78 cm worktops.
    int rack=0; // Physical shelf number, independent of the displayed contents.
    float standY() const {return sy-.78f;}
#ifdef DC_FULL_DISTRICTS
    int moving=0; // trailing vertices rotate about the rear window hinge
    Vec pivot{};
    float hinge=0;
#endif
    bool boot() const { return pool==Pool::Boot; }
    bool displayFrame() const { return pool==Pool::BenchGun || pool==Pool::RackGun || pool==Pool::WallGun; }
    bool loose() const { return (pool>=Pool::Clinic && pool<=Pool::Votive) || displayFrame() || pool==Pool::Rounds || pool==Pool::LooseAmmo; }
    bool luggage() const { return pool==Pool::Duffel || pool==Pool::Field || pool==Pool::Suitcase; }
    bool weapon() const { return pool==Pool::WeaponCase || pool==Pool::WeaponCrate || pool==Pool::Pod; }
    Vec display() const { return (loose() || mapSize::full) ? Vec{sx,sz} : Vec{x,z}; }
    bool shelf() const { return (loose() || mapSize::full) && (x!=sx || z!=sz); }
    static Vec cardinal(int axis) {
        constexpr Vec axes[]={{0,1},{1,0},{0,-1},{-1,0}};
        return axes[axis&3];
    }
    Vec facing() const {
        // 0..3 are legacy cardinal directions. A freight case may be
        // reached obliquely. Its hull and lid use the original Studio yaw.
        if (mapSize::full && pool==Pool::Freight && axis>=4) {
            float yaw=(axis-4)*.0001f;
            return {std::sin(yaw),std::cos(yaw)};
        }
        // Countertops follow their building, including oblique streets.
        // Luggage shares a quarter-turn hinge with the creature beneath.
        if (mapSize::full && shelf() && !luggage()) {
            const Vec f=*this-display();
            return f*(1.f/f.len());
        }
        return cardinal(axis);
    }
    bool hidden() const { return std::strcmp(name,"Dead drop")==0; }
};
struct RouteSegment : Vec {
    float endX, endZ, r;
    int kind;
};
// Per-runner, host-authoritative. A charge is never transferred between
// two stations or between two runners sharing the same landing.
struct Portal {
    static constexpr int lift=4, count=5, duration=240;
    static constexpr float reach=3.6f;
    int8_t station=-1;
    uint8_t ticks=0, collapse=0, shock=0;
    bool open() const {return ticks==duration;}
    float fraction() const {return ticks/float(duration);}
    float seconds() const {return ticks*tick;}
    bool valid() const {
        return station>=-1 && station<count && ticks<=duration && collapse<=duration && shock<=27 &&
            !(ticks && collapse) && ((station<0)==(!ticks && !collapse));
    }
    void cancel() {
        if(!ticks)return;
        collapse=std::max<uint8_t>(ticks,84);
        ticks=0;
    }
    void advance() {
        if(shock)--shock;
        if(collapse) {
            collapse=uint8_t(std::max(0,collapse-9));
            if(!collapse)station=-1;
        }
    }
    static float danger(int k) {return k==lift?.505f:1.24f;}
    static float width(int k) {return k==lift?.794f:.994f;}
    // Sweep through the plane between the uprights. Either direction
    // works. Walking, jumping in place and going round a post all miss.
    static bool crossed(int k,Vec centre,Vec old,Vec next,float jump,bool sideways=false) {
        Vec a=old-centre, b=next-centre;
        if(sideways){std::swap(a.x,a.z);std::swap(b.x,b.z);}
        if(jump<.023f || a.z*b.z>0 || std::abs(a.z-b.z)<.001f ||
           dist(old,next)>.23f)return false;
        const float u=a.z/(a.z-b.z);
        return std::abs(a.x+(b.x-a.x)*u)<width(k);
    }
};
static_assert(sizeof(Portal)==4);
struct Exit : Vec {
    float lampX, lampY, lampZ;
    const char *name;
    // The steel apron ends at the illuminated ring. The field itself
    // occupies only the red centre, leaving a safe run-up on both sides.
    bool contains(Vec p) const {return dist(*this,p)<Portal::reach;}
    // The legacy ferry used by the scenario tests opens east/west.
    bool sideways() const {return !mapSize::full && std::abs(lampX-x)<std::abs(lampZ-z);}
};
// One bit per pane. Kept out of WorldState, which is copied per ray.
struct Glazing {
    static constexpr unsigned capacity=256;
    array<uint64_t,capacity/64> words{};
    bool broken(unsigned index) const {
        return index<capacity && (words[index/64] & (uint64_t(1)<<(index%64)))!=0;
    }
    void breakPane(unsigned index) {
        if(index<capacity) words[index/64]|=uint64_t(1)<<(index%64);
    }
};
#ifdef DC_FULL_DISTRICTS
#include "trial-data.hpp"
#else
#include "world.inc"
namespace silt {
#include "silt.inc"
}
#endif
constexpr int carriedBags=4;
// Full districts retain separate capacity for fallen actors and dropped
// equipment even when every fixed point is occupied. Storage travels on
// the reliable contents stream, independently of movement snapshots.
constexpr int siteLimit=1280;
constexpr int lootLimit = mapSize::full ? siteLimit+actors+carriedBags+64 : 159+visitors+carriedBags+(militia-10);
static_assert(lootLimit<=32767);
constexpr int porterRemains=13+int(Visitor::Porter);
struct District {
    const char *name;
    const char *region;
    const std::vector<Block> &blocks, &trunks, &bushes;
    const std::vector<Room> &rooms;
    const std::vector<Door> &doors;
    const std::vector<Vec> &spawns, &approaches;
    const std::vector<Exit> &exits;
    const std::vector<Light> &lamps;
    const std::vector<Site> &sites;
    const std::vector<RouteSegment> &paths;
    const std::vector<Door> *shutters=nullptr;
    const std::vector<Door> &barriers() const {return shutters && !shutters->empty()?*shutters:doors;}
};
inline const District districts[] = {
#ifdef DC_HIGHCROSS
   {"", "", blocks, trunks, bushes, rooms, doors, spawns, approaches, exits, lamps, sites, pathSegments},
   {"", "", silt::blocks, silt::trunks, silt::bushes, silt::rooms, silt::doors,
     silt::spawns, silt::approaches, silt::exits, silt::lamps, silt::sites, silt::pathSegments},
   {"Studio", "LIVE PREVIEW", kestrel2::blocks, kestrel2::trunks, kestrel2::bushes, kestrel2::rooms, kestrel2::doors,
     kestrel2::spawns, kestrel2::approaches, kestrel2::exits, kestrel2::lamps, kestrel2::sites, kestrel2::pathSegments}
#else
   {"Switchyard", "NORTH CUT", blocks, trunks, bushes, rooms, doors, spawns, approaches, exits, lamps, sites, pathSegments},
   {"Breakwater", "OUTER HARBOUR", silt::blocks, silt::trunks, silt::bushes, silt::rooms, silt::doors,
     silt::spawns, silt::approaches, silt::exits, silt::lamps, silt::sites, silt::pathSegments}
#ifdef DC_FULL_DISTRICTS
   ,{"Meridian Ward", "NIGHT MARKET", kestrel2::blocks, kestrel2::trunks, kestrel2::bushes, kestrel2::rooms, kestrel2::doors,
     kestrel2::spawns, kestrel2::approaches, kestrel2::exits, kestrel2::lamps, kestrel2::sites, kestrel2::pathSegments}
#endif
#endif
#ifdef DC_HIGHCROSS
   ,{"Highcross", "CENTRAL LINE", highcross::blocks, highcross::trunks, highcross::bushes, highcross::rooms, highcross::doors,
     highcross::spawns, highcross::approaches, highcross::exits, highcross::lamps, highcross::sites, highcross::pathSegments,
     &trial::layout(mapSize::highcross).shutters}
#endif
#ifdef DC_BLACKPINE
   ,{"Blackpine Works", "FOREST LINE", blackpine::blocks, blackpine::trunks, blackpine::bushes, blackpine::rooms, blackpine::doors,
     blackpine::spawns, blackpine::approaches, blackpine::exits, blackpine::lamps, blackpine::sites, blackpine::pathSegments,
     &trial::layout(mapSize::blackpine).shutters}
#endif
};
// Storage slots include retired IDs. Use mapSize::rotation for gameplay.
constexpr int districtCount = int(std::size(districts));
// Carry the district with the doors, including through prediction and rewind. Two
// simultaneous games may use entirely different collision and acoustic geometry.
struct WorldState {
    uint16_t doors;
    uint8_t district;
    uint8_t unlatched=0;
    // The host shares only the forecast seed. The sky, sound and water
    // underfoot can all be sampled at any tick, including on a late join.
    uint32_t weatherSeed;
    // A set door bit requests an open gate. The remaining travel determines
    // its real clearance. Five bits per pair of leaves at 60 Hz. At rest the
    // ordinary open/closed mask is sufficient, even for a new observer.
    static constexpr int gates=14, travel=31, locks=3;
    // Two exits on the same security circuit share one motor timer.
    // The three timers fit in the spare word of the existing snapshot.
    static constexpr int circuit(int i) {return (i-gates)/2;}
    static constexpr int motor(int i) {return i<gates?i:gates+circuit(i);}
    bool requested(int i) const {
        return i<gates ? (doors&(1u<<i))!=0 : (unlatched&(1u<<circuit(i)))!=0;
    }
#ifdef DC_FULL_DISTRICTS
    uint8_t liftTravel=0;
    float liftOpening() const {
        float f=liftTravel/44.f;
        return f*f*(3.f-2.f*f);
    }
    Block shutter() const {
        const auto &c=trial::layout(district).lifts.front();
        const float raised=liftOpening()*2.91f;
        return {c.pos+c.facing*1.437f,2.52f,.067f,2.91f-raised,raised};
    }
#endif
    std::array<uint32_t,3> rails{};
    bool moving() const { return (rails[0]|rails[1]|rails[2])!=0; }
    int remaining(int i) const { i=motor(i);return int((rails[i/6]>>(i%6*5))&31u); }
    void position(int i, int ticks) {
        i=motor(i);
        unsigned offset=i%6*5;
        auto &row=rails[i/6];
        row=(row & ~(31u<<offset)) | (uint32_t(ticks)<<offset);
    }
    void reverse(int i) {
        doors^=uint16_t(1u<<i);
        position(i,travel-remaining(i));
    }
    // Smooth acceleration, a long running section and a short coast before
    // the catches engage. Reversing at any tick preserves the exact width.
    float aperture(int i) const {
        const int left=remaining(i);
        const float t=(requested(i) ? travel-left : left)/float(travel);
        return t*t*(3.f-2.f*t);
    }
    constexpr WorldState(uint16_t mask = 0, uint8_t area = mapSize::first, uint32_t forecast = 0)
        : doors(mask), district(area), weatherSeed(forecast) {}
    WorldState &operator^=(int mask) { doors ^= mask; return *this; }
    WorldState &operator|=(int mask) { doors |= mask; return *this; }
};
inline const District &world(WorldState bits) { return districts[bits.district < districtCount ? bits.district : mapSize::first]; }
template <class T> bool inside(Vec p, const T &b, float pad = 0) {
    return std::abs(p.x - b.x) < b.w * .5f + pad && std::abs(p.z - b.z) < b.d * .5f + pad;
}
inline int room(Vec p, WorldState bits = {}) {
    const auto &rooms = world(bits).rooms;
    for (int i = 0; i < int(rooms.size()); i++)
        if (inside(p, rooms[i]))
            return i;
    return -1;
}
// Kestrel's kiosk has open thresholds and a serving hatch. Keep it after
// the paired rooms without adding door bits to the replicated world state.
inline int shelterRoom(Vec p, WorldState bits) {
    return !bits.district && inside(p, kioskArea) ? int(rooms.size()) : room(p, bits);
}
inline bool underCanopy(Vec p, WorldState bits) {
#ifdef DC_FULL_DISTRICTS
    return trial::roof(p,bits.district);
#else
    return !bits.district && inside(p, canopy);
#endif
}
inline bool sheltered(Vec p, WorldState bits) {
    return underCanopy(p, bits) || shelterRoom(p, bits) >= 0;
}
#include "terrain.hpp"
enum Floor : uint8_t { Road, Metal, Waterway, Earth, Timber };
inline bool open(const WorldState &bits, int d) {
    return bits.requested(d);
}
// Sliding leaves retract into the 40 cm wall. Only the portion still
// in the opening can block a body, a line of sight, a pulse or a sound.
template<class Visitor>
inline bool gateContact(const WorldState &bits,int i,const Door &door,Visitor test) {
    if(i>=WorldState::gates && open(bits,i)) {
        if(!bits.remaining(i))return false;
        const float gap=bits.aperture(i);
        const float span=door.width*(1-gap)*.5f;
        const Vec along{door.normal.z,-door.normal.x};
        const float w=std::abs(along.x)*span+.26f*std::abs(door.normal.x);
        const float d=std::abs(along.z)*span+.26f*std::abs(door.normal.z);
        for(float side:{-1.f,1.f})
            if(test(Block{door+along*(side*door.width*(1+gap)*.25f),w,d,2.9f}))return true;
        return false;
    }
    if (!bits.moving() || !bits.remaining(i))
        return !open(bits,i) && test(door.shape());
    const auto gap=bits.aperture(i);
    if (gap>=1.f) return false;
    auto leaf=door.shape();
    if (gap<=0.f) return test(leaf);
    if(door.crosswise){
        const float offset=leaf.d*(1+gap)*.25f;
        leaf.d*=(1-gap)*.5f;
        leaf.z=door.z-offset;
        if(test(leaf))return true;
        leaf.z=door.z+offset;
        return test(leaf);
    }
    const float offset=leaf.w*(1+gap)*.25f;
    leaf.w*=(1-gap)*.5f;
    leaf.x=door.x-offset;
    if (test(leaf)) return true;
    leaf.x=door.x+offset;
    return test(leaf);
}

struct Index {
    struct Cell {
        vector<const Block *> solid, brush;
        size_t structures=0;
        vector<const RouteSegment *> paths;
#ifdef DC_FULL_DISTRICTS
        vector<const trial::Stair *> stairs;
#endif
    };
    static constexpr int side=mapSize::half/4;
    array<Cell, side*side> cells;
    const District &district;
    static int at(float x) { return clamp(int((x + mapSize::half) * .125f), 0, side-1); }
    const Cell &get(Vec p) const { return cells[at(p.x) + side * at(p.z)]; }
    // Most curved chords cross one or two cells. Assign a spanning block
    // to the lowest X/Z cell of the overlap to count its thickness once.
    // Long diagonal effects can use the flat list. Doors are always live.
    template<class F> void visitSolids(Vec a,Vec b,F &&hit,bool trees=true) const {
        const int x0=at(std::min(a.x,b.x)),x1=at(std::max(a.x,b.x));
        const int z0=at(std::min(a.z,b.z)),z1=at(std::max(a.z,b.z));
        if ((x1-x0+1)*(z1-z0+1)>(mapSize::full?1024:48)) {
            for (auto &block:district.blocks) hit(block);
            if(trees)for (auto &block:district.trunks) hit(block);
            return;
        }
        for (int z=z0;z<=z1;++z) for (int x=x0;x<=x1;++x) {
            const auto &cell=cells[x+side*z];
            const size_t count=trees?cell.solid.size():cell.structures;
            for (size_t i=0;i<count;++i) {
                auto *block=cell.solid[i];
                if (x0!=x1 && x!=std::max(x0,at(block->x-block->w*.5f)))continue;
                if (z0!=z1 && z!=std::max(z0,at(block->z-block->d*.5f)))continue;
                hit(*block);
            }
        }
    }
    // A long diagonal can cross dozens of cells but its bounding box
    // includes thousands. Follow the line and stop at the first opaque hit.
    // All cells holding one block form a rectangle. A monotone traversal
    // can only enter that rectangle once, so a shared pane contributes its
    // thickness in the first cell only.
    enum class Layer { Buildings, Solids, Brush };
    template<class F> bool trace(Vec a,Vec b,bool trees,F stop) const {
        return trace(a,b,trees?Layer::Solids:Layer::Buildings,stop);
    }
    template<class F> bool trace(Vec a,Vec b,Layer layer,F stop) const {
        int x=at(a.x),z=at(a.z);
        const int toX=at(b.x),toZ=at(b.z);
        const int sx=b.x<a.x?-1:1,sz=b.z<a.z?-1:1;
        const float dx=std::abs(b.x-a.x),dz=std::abs(b.z-a.z);
        constexpr int pitch=mapSize::half*2/side;
        int step=0;
        for (;;) {
            const auto &cell=cells[x+z*side];
            const auto &entries=layer==Layer::Brush?cell.brush:cell.solid;
            const size_t count=layer==Layer::Buildings?cell.structures:entries.size();
            for (size_t i=0;i<count;++i) {
                const auto &block=*entries[i];
                if (step==1 && x!=at(block.x-block.w*.5f*sx-sx)) continue;
                if (step==2 && z!=at(block.z-block.d*.5f*sz-sz)) continue;
                if (stop(block)) return true;
            }
            if (x==toX && z==toZ) return false;
            const float edgeX=((x+(sx>0))*pitch-mapSize::half-a.x)*sx;
            const float edgeZ=((z+(sz>0))*pitch-mapSize::half-a.z)*sz;
            if (z==toZ || (x!=toX && edgeX*dz<edgeZ*dx)) {x+=sx;step=1;}
            else {z+=sz;step=2;}
        }
    }
    explicit Index(const District &d) : district(d) {
#ifdef DC_FULL_DISTRICTS
        for (int area=0;area<districtCount;++area) if (&districts[area]==&d)
            for(const auto &s:trial::layout(area).stairs) {
                const float reach=s.reach();
                for(int j=at(s.at.z-reach);j<=at(s.at.z+reach);++j)
                    for(int i=at(s.at.x-reach);i<=at(s.at.x+reach);++i)
                        cells[i+side*j].stairs.push_back(&s);
            }
#endif
        auto add = [&](const Block &b, bool bush) {
            for (int j = at(b.z - b.d / 2 - 1); j <= at(b.z + b.d / 2 + 1); j++)
                for (int i = at(b.x - b.w / 2 - 1); i <= at(b.x + b.w / 2 + 1); i++) {
                    auto &c = cells[i + side * j];
                    (bush ? c.brush : c.solid).push_back(&b);
                }
        };
        for (auto &b : d.blocks)
            add(b, false);
        // Sound ignores tree trunks. Save the end of the structural
        // range so a sound ray can use the same cells as sight.
        for (auto &c : cells) c.structures=c.solid.size();
        for (const auto &s : d.paths) {
            const int x0=at(std::min(s.x,s.endX)-s.r),x1=at(std::max(s.x,s.endX)+s.r);
            const int z0=at(std::min(s.z,s.endZ)-s.r),z1=at(std::max(s.z,s.endZ)+s.r);
            for(int j=z0;j<=z1;++j)for(int i=x0;i<=x1;++i)
                cells[i+side*j].paths.push_back(&s);
        }
        for (auto &b : d.trunks)
            add(b, false);
        for (auto &b : d.bushes)
            add(b, true);
    }
};
#ifdef DC_FULL_DISTRICTS
inline std::array<std::unique_ptr<Index>, districtCount> &spatialPool() {
    static std::array<std::unique_ptr<Index>, districtCount> pool{};
    return pool;
}
inline const Index &spatial(WorldState bits) {
    const int area = bits.district < districtCount ? bits.district : 0;
    auto &slot = spatialPool()[area];
    if (!slot) slot = std::make_unique<Index>(districts[area]);
    return *slot;
}
inline void resetSpatial(int area) {
    if (area >= 0 && area < districtCount)
        spatialPool()[area] = std::make_unique<Index>(districts[area]);
}
#else
inline const Index &spatial(WorldState bits) {
    static const Index indices[]{Index(districts[0]), Index(districts[1])};
    return indices[bits.district == 1];
}
#endif
inline Floor pathSurface(Vec p, WorldState bits) {
    Floor hit = !mapSize::full && p.x > 30 && p.z > 0 ? Waterway : Earth;
    for(const auto *seg:spatial(bits).get(p).paths){
        const auto &s=*seg;
        const Vec v=Vec{s.endX,s.endZ}-s, off=p-s;
        if (std::abs(off.x)>std::abs(v.x)+s.r || std::abs(off.z)>std::abs(v.z)+s.r) continue;
        const float f=clamp((v.x*off.x+v.z*off.z)/(v.x*v.x+v.z*v.z),0.f,1.f);
        const Vec d=off-v*f;
        if (d.x*d.x+d.z*d.z>s.r*s.r) continue;
        if(s.kind==3)return Timber;
        if(s.kind==1||s.kind==4)hit=Road;
    }
    return hit;
}
#if defined(DC_HIGHCROSS) || defined(DC_BLACKPINE)
Floor propertySurface(Vec p,int district,Floor fallback);
#endif
#ifdef DC_BLACKPINE
Floor worksSurface(Vec p);
#endif
inline Floor ground(Vec p, WorldState bits = {}) {
    if (!bits.district && inside(p, apron)) return Road;
    if (room(p,bits) >= 0) return Metal;
    // Landings, yards and gardens use the same palette as the packed mesh.
#ifdef DC_HIGHCROSS
    if (bits.district==mapSize::highcross) return propertySurface(p,bits.district,Road);
#endif
    const auto surface=pathSurface(p,bits);
#ifdef DC_BLACKPINE
    if(bits.district==mapSize::blackpine && surface==Earth){
        const auto floor=worksSurface(p);
        if(floor==Timber || floor==Metal)return floor;
        return propertySurface(p,bits.district,floor);
    }
#endif
    return surface;
}
// The spatial grid and terrain span the bounding rectangle. Navigation,
// movement and effects follow the surveyed wall inside that rectangle.
inline bool inDistrict(Vec p,float extra,int area) {
    if(mapSize::remoteFloor(area,p.x))return p.x<466 && std::abs(p.z)<486;
    if(!(std::abs(p.x)<=mapSize::widthLimit(area)+extra && std::abs(p.z)<=mapSize::depthLimit(area)+extra))return false;
#ifdef DC_FULL_DISTRICTS
    if(area==mapSize::highcross || area==mapSize::blackpine) {
        const auto &district=trial::layout(area);
        return district.cordon.contains(p,extra,district.perimeter);
    }
#endif
    return true;
}
inline bool blocked(Vec p, WorldState bits, float r = .36f) {
    if (!inDistrict(p,0,bits.district))
        return true;
#ifdef DC_FULL_DISTRICTS
    if (bits.liftTravel<44) {
        const auto door=bits.shutter();
        if(door.y<1.88f && inside(p,door,r))return true;
    }
#endif
    const auto &doors = world(bits).barriers();
    for (auto b : spatial(bits).get(p).solid)
        if (b->stopsWalk() && inside(p, *b, r))
            return true;
    for (int i = 0; i < int(doors.size()); i++)
        if (gateContact(bits,i,doors[i],[&](const Block &leaf){return inside(p,leaf,r);}))
            return true;
    return false;
}
inline void move(Vec &v, Vec delta, WorldState bits) {
    const Vec target=v+delta;
    if (!blocked({target.x,v.z},bits))v.x=target.x;
    if (!blocked({v.x,target.z},bits)) {
        v.z=target.z;
        // On a canted jamb, the first component of a diagonal stride
        // can touch the jamb while the second clears it. Finish the same
        // step in reverse axis order only if both parts are unobstructed.
        if (v.x!=target.x && delta.z && !blocked(target,bits))v.x=target.x;
    }
}
struct Ray {
    Vec a, b;
    float y, h;
    bool intersect(const Block &r, float &lo, float &hi) const {
        lo = 0;
        hi = 1;
        auto slab = [&](float v, float offset, float length) {
            if (std::abs(v) < .00001f)
                return offset <= 0 && offset + length >= 0;
            float n = offset / v, m = (offset + length) / v;
            lo = std::max(lo, std::min(n, m));
            hi = std::min(hi, std::max(n, m));
            return lo < hi;
        };
        return slab(b.x - a.x, r.x - r.w / 2 - a.x, r.w) && slab(b.z - a.z, r.z - r.d / 2 - a.z, r.d) &&
               slab(h - y, r.y - y, r.h);
    }
    // Stop at every edge of the triangular grid, including its X-Z diagonal.
    // Clearance changes linearly between two successive crossings, so even a
    // very thin crest and a nearly vertical segment have a deterministic hit.
    float terrainHit(WorldState bits) const {
        struct Crossing {
            float t = 2, stride = 2;
            Crossing(float u, float step) {
                if (std::abs(step) < .000001f) return;
                if (step < 0) u = -u;
                stride = 2 / std::abs(step);
                t = (1 - (u * .5f - std::floor(u * .5f))) * stride;
            }
        };
        const Vec delta = b - a;
        Crossing x(a.x, delta.x), z(a.z, delta.z), diag(a.x - a.z, delta.x - delta.z);
        float last = 0, clearance = y - elevation(a, bits);
        if (clearance <= 0) return 0;
        for (;;) {
            const float t = std::min({1.f, x.t, z.t, diag.t});
            float gap = y + (h - y) * t - elevation(a + delta * t, bits);
            if (gap <= 0)
                return last + (t - last) * (clearance / (clearance - gap));
            if (t >= 1) return 1;
            if (x.t <= t) x.t += x.stride;
            if (z.t <= t) z.t += z.stride;
            if (diag.t <= t) diag.t += diag.stride;
            last = t;
            clearance = gap;
        }
    }
    // Stored heights are local to the foundation, ray endpoints are absolute.
    bool intersectWorld(Block block, WorldState bits, float &lo, float &hi) const {
        if(block.openMesh())return false;
        if (std::min(a.x,b.x) > block.x + block.w*.5f || std::max(a.x,b.x) < block.x - block.w*.5f ||
            std::min(a.z,b.z) > block.z + block.d*.5f || std::max(a.z,b.z) < block.z - block.d*.5f)
            return false;
        const float foundation=elevation(block,bits);
        if (!block.y && block.masonry()) {
            // A wall buried in a slope has no gap underneath it. Keep its
            // real top while extending down to the lower ray endpoint.
            block.y=std::min(foundation,std::min(y,h));
            block.h+=foundation-block.y;
        } else block.y+=foundation;
        return intersect(block,lo,hi);
    }
    float loss(WorldState bits, bool sound = false) const {
        if (terrainHit(bits) < 1) return 1;
        const auto &d = world(bits);
        const auto &doors = d.barriers();
        float lo, hi, total = 0;
#ifdef DC_FULL_DISTRICTS
        if(bits.liftTravel<44 && intersectWorld(bits.shutter(),bits,lo,hi))return 1;
#endif
        for (int i = 0; i < int(doors.size()); i++)
            if (gateContact(bits,i,doors[i],[&](const Block &leaf){return intersectWorld(leaf,bits,lo,hi);}))
                return 1;
        spatial(bits).trace(a,b,!sound,[&](const Block &r){
            if (!intersectWorld(r,bits,lo,hi)) return false;
            if (!r.penetrable() || sound) total=1;
            else total += (hi - lo) * std::hypot(dist(a, b), h - y) * 1.42f;
            return total>=1;
        });
        return std::min(1.f, total);
    }
};
// The Moth clears the steel underside of the roof trusses and the
// lintels over sliding doors. Ramp down in front of a door on either side.
inline float mothCeiling(Vec at,WorldState bits) {
    float underside=6.f;
    const int building=room(at,bits);
    const auto &d=world(bits);
    if(building>=0)underside=std::min(underside,d.rooms[building].h-.47f);
    for(const auto &door:d.barriers()) {
        Vec delta=at-door;
        if(door.crosswise) std::swap(delta.x,delta.z);
        float dz=std::abs(delta.z);
        if(dz>4)continue;
        float dx=std::max(0.f,std::abs(delta.x)-.5f*door.width-.06f);
        if(dx>4)continue;
        float u=clamp((std::hypot(dx,dz)-.87f)/2.49f,0.f,1.f);
        underside=std::min(underside,2.824f+3.176f*u*u*(3-2*u));
    }
    return underside;
}
// The damaging front and its visible trace use the same cover test.
// A thin metal sheet can absorb a pulse even if a round can pierce it.
inline bool visitorPath(Vec from,Vec to,WorldState bits) {
    Ray ray{from,to,elevation(from,bits)+1.25f,elevation(to,bits)+1.1f};
    float lo,hi;
    bool hit=false;
    auto clipped=[&](const Block &b){return ray.intersectWorld(b,bits,lo,hi);};
    hit=spatial(bits).trace(from,to,true,clipped);
    if(hit || ray.terrainHit(bits)<1)return false;
#ifdef DC_FULL_DISTRICTS
    if(bits.liftTravel<44 && clipped(bits.shutter()))return false;
#endif
    const auto &doors=world(bits).barriers();
    for(int i=0;i<int(doors.size());i++)
        if(gateContact(bits,i,doors[i],clipped))return false;
    return true;
}
inline bool clear(Vec a, Vec b, WorldState bits) {
    return Ray{a, b, elevation(a,bits) + 1.55f, elevation(b,bits) + 1.55f}.loss(bits, true) == 0;
}
struct Input {
    float yaw = 0, pitch = 0;
    int8_t x = 0, z = 0, lean = 0;
    uint8_t sprint = 0, ads = 0, fire = 0;
};
enum class Action : uint8_t {
    Deploy,
    Abandon,
    Pose,
    Jump,
    Reload,
    Door,
    Inspect,
    Close,
    Take,
    Drop,
    Use,
    Move,
    Select,
    Quick,
    Bind,
    Issue,
    Unload,
    Tidy,
    Search,
    Sort,
    Light,
    Sell,
    Buy,
    List,
    Cancel,
    Purchase, Accept, Deliver, Switchboard, Call, Pickup, Rite, Answer, Speak, Holster, Melee, Landing, Dress, Supply, Fabricate,
    Refit, BenchLoad, SaveBuild, ForgetBuild, ExpandStash,
    StartBatch, CollectBatch, Refuel, StoreParts, WithdrawParts, UnlockRoom
};
struct Command {
    Action op;
    int k = 0, value = 0;
    Slot from{}, to{};
    uint8_t rotated = 0;
    uint16_t quantity = 0;
    Item target = None; // Exact receiving frame for a direct fit, independent of the active slot.
    uint8_t buyer = 255; // A confirmed sale includes this trader and the accepted total in value.
    wear::Outfit outfit{};
    Kit original{}; // Only refit the physical copy the player inspected.
    WeaponBuild build{};
    static Command dress(int voice,const wear::Outfit &look) {
        Command c{Action::Dress,voice};
        c.outfit=look;
        return c;
    }
};
enum class Sound : uint8_t {
    Step,
    Scrape,
    Clink,
    Pulse,
    Cry,
    Door,
    Thunder,
    Note,
    Breath,
    Answer,
    Choir,
    Undertide,
    RushTell,
    VenomTell,
    ArcTell,
    BileTell,
    HollowHit,
    DoorBatter,
    Dazed,
    LurePing,
    FogHiss,
    Alarm,
    Poisoned,
    Alert,
    PlateHit,
    PlateBreak,
    BreathRasp,
    BreathVenin,
    BreathHalo,
    BreathCanker,
    Dialogue,
    Hurt,
    Swipe, Contact,
    Visitor, BagBreak, BagSweep, BagSlam, Mag, Handling, Zip, CoilFit, Casing,
    PortalCharge, PortalOpen, PortalFade, PortalArc, PortalJump,
    Retch, Foliage, LastSound = Foliage
};
// The main magazine event carries the duration for a remote pose.
// Short sounds are emitted at their own tick so interrupted loads stop.
enum class Handle : uint8_t { Release, Seat, Rack, Feed, Hinge, Lock, Count };
constexpr int handlingTone(Item frame,Handle action) {
    return frameIndex(frame)*int(Handle::Count)+int(action);
}
struct Event {
    Vec pos;
    float volume;
    Sound kind;
    int8_t who;
    Floor floor;
    uint8_t mass, hit;
    uint8_t tone = 0, take = 0;
    uint8_t swallowed=0; // 1 held, 2 terminal. Inside and outside have separate mixes.
    // Pulse cues retain their identity after a weapon swap.
    uint8_t timbre=0; // bits 0-1 coil, 2 suppressor, 3 short, 4 long, 5 hot, 6 tired
    // Shot or breech yaw. Steps, brushing foliage and retches use this byte for the height
    // above terrain at contact. Patrol dialogue uses a one-based line index.
    uint8_t bearing=0;
    Item muzzle=None; // report-time fitting, including chokes and brakes
    int8_t pitchDraw=0; // Signed fraction of the pitch range. Uses the spare byte before recording.
    float stepDeck() const {return bearing*.25f;}
    uint32_t recording = 0; // Zero selects pilot audio, or terminal breath without a mouth take.
};
// A short performance cue and five bits of progress. Only visible motion
// crosses the wire. The noise source and the quarry stay server-side.
enum class Gesture : uint8_t { Rest, Listen, Challenge, Coil, Strike, Land, Ram, Forage };
constexpr uint8_t orienting=0x40, quarrySeen=0x80;
// Metres along a committed crossing. The hand target stays in the world
// while the runner moves under it. Animation and replay share this clock.
struct Vault {
    Vec origin{},dir{},hand{};
    float startY=0,lipY=0,handY=0,endY=0,near=0,far=0,distance=0;
    float entry=0;
    uint8_t frame=0,rise=0,cross=0,drop=0;
    bool active() const {return rise!=0;}
    bool climb() const {return active() && endY==lipY;}
    bool hands() const {return active() && lipY-startY>=.55f;}
    bool sideVault() const {return hands() && !climb();}
    bool running() const {return entry>4.3f;}
    int duration() const {return rise+cross+drop;}
    bool valid(int area) const;
    float tuck() const;
    float bank() const;
    float contactDistance() const;
    float liftAt(float u) const;
    float eyeHeight() const;
    float plant() const;
    float reach() const;
    Vec at(int n,float &feet) const;
};
// The public silhouette supplements the three occupied-slot bits in
// Actor::look. Never send inventory contents, dye choices for equipment
// or a second set of item stats to observers.
struct GearFit {
    enum : uint8_t { Shield=1, Heavy=2, Harness=4, BagShift=3 };
    uint8_t bits=0;
    bool valid(int look) const {
        return bits<32 && (!(bits&Shield) || (look&1)) && (!(bits&Heavy) || (look&2)) &&
               (!(bits>>BagShift) || (look&4));
    }
    Item pack(int look) const {return look&4?Item(Satchel+(bits>>BagShift)):None;}
    Item body(int look) const {return look&2?(bits&Heavy?Carapace:Weave):None;}
    bool rig() const {return bits&Harness;}
    bool shield() const {return bits&Shield;}
};
static_assert(sizeof(GearFit)==1 && Hauler-Satchel==3);
struct Actor {
    Vec pos{};
    float hp = 0, yaw = 0, jump = 0, lean = 0, speed = 0;
    uint8_t pose = 0, faction = 0, look = 0;
    float pitch = 0;
    // Distance through a two-step cycle. Shared with the client, so a boot
    // stops when its wearer does, even when their frame rates differ.
    uint8_t stride = 0;
    int8_t glance = 0, focusHeight = 0;
    uint8_t gesture = 0, rhythm = 0;
    // Sent only on the reliable fall event. A sidestep has a different
    // bearing from the head, and airborne falls retain the sign of ascent.
    int8_t bearing = 0, ascent = 0;
    uint8_t limp=0;
    float limpPhase=0;
    Bleed wound = Bleed::None; // visible discharge only, health remains authoritative
    bool braced=false; // grounded humanoid taking cover or returning fire
    float duck=0;
    Swing swing{};
    Tumble fall{};
    bool laser=false; // Live sight beam. Never part of a corpse's appearance.
    Vault vault{};
    bool onCover=false;
    uint8_t heave=0;
    uint8_t leap=0; // Species-specific non-attacking leap clock.
    bool overRail=false;
    // During a non-attacking leap the third attack bit carries the approach.
    static constexpr uint8_t runningBound=4;
    bool runningLeap() const {return leap && (look&runningBound);}
    float crouch() const {return vault.active()?vault.tuck():braced?duck:float(pose==1);}
    float travelYaw() const {
        if(!vault.active())return yaw;
        return yaw+std::remainder(std::atan2(vault.dir.x,-vault.dir.z)-yaw,2*pi)*vault.reach();
    }
    // A rival skin never changes a player's faction, loadout or hit tests.
    // The two high rival AI pose flags only apply to faction 3.
    // Bit zero is free on the uniform (all Watch models already have a helmet).
    // Hollows never carry a torch. That bit tags the high nibble as a
    // visitor index. The three low bits describe its current attack.
    Visitor visitor() const {
        return faction==2 && (look&8) && (look>>4)<visitorCount ? Visitor(look>>4) : Visitor::None;
    }
    bool named() const {return visitor()!=Visitor::None;}
    // During the lift the gaze bytes carry the anchor and signed age.
    bool emerging() const {return visitor()==Visitor::Porter && focusHeight<0;}
    bool watchScope() const {return faction==1 && (look&1);}
    // Rival raiders are independent competitors, even if they wear the
    // same kit. Uniformed guards and creatures recognise their own side.
    bool allied(const Actor &other) const {
        return this==&other || (faction==other.faction && faction!=scavFaction);
    }
    int raider() const {
        if(faction==scavFaction)return 1+((look>>4)&3);
        return !faction && (look>>4)<raiderCount ? look>>4 : 0;
    }
    int costume() const {
        if(faction==1)return 5+((look>>4)&3)%3;
        return raider()?raider()-1:4;
    }
    void rememberMotion(Vec from,float vertical) {
        const Vec delta=pos-from;
        bearing=delta.len()<.00001f ? 0 : int8_t(std::round(
            std::remainder(std::atan2(delta.x,-delta.z)-yaw,2*pi)*(127/pi)));
        ascent=jump>0 ? int8_t(clamp(std::round(vertical*16),-127.f,127.f)) : 0;
    }
    Vec carry() const { return front(yaw+bearing*(pi/127))*speed; }
    Gesture action() const { return Gesture(gesture>>5); }
    float progress() const { return (gesture&31)/31.f; }
    void animate(Gesture g,float t) {
        gesture=uint8_t((int(g)<<5) | int(clamp(t,0.f,1.f)*31+.5f));
    }
    bool creeping() const { return (look & listeningWalk) && (faction==1 || faction==scavFaction) && !pose; }
    float strideLength() const { return faction==1 ? .96f : .84f; }
    float eye() const {
        if(fall.active())return fall.point(rig::Skull).y;
        if(vault.sideVault())return vault.eyeHeight()+jump;
        return (pose==2 ? .39f : creeping() ? 1.39f : 1.62f-.58f*crouch()-.34f*vault.plant())+jump; }
    // Height of the supporting floor above terrain, independent of jumping.
    float deck=0;
    float floor(WorldState bits) const {return elevation(pos,bits)+deck;}
    float eye(WorldState bits) const { return eye() + floor(bits); }
    // Use the same quantized distance for the warning and the damage test.
    Vec exposureMark() const {return pos+front(yaw)*(focusHeight/6.f);}
    wear::Outfit outfit{};
    GearFit fit{};
    HeldWeapon weapon{};
    void dress(int voice,const wear::Outfit &chosen,
               const std::array<Item,WearCount-Head> &worn={None,None,None,None},bool torch=false) {
        const auto [head,body,rig,bag]=worn;
        const bool helmet=head!=None;
        look=uint8_t((voice<<4)|helmet|((body!=None)<<1)|(isPack(bag)<<2)|(torch<<3));
        fit.bits=uint8_t((head==Visor?GearFit::Shield:0)|(body==Carapace?GearFit::Heavy:0)|
                         (rig==Webbing?GearFit::Harness:0)|(isPack(bag)?(bag-Satchel)<<GearFit::BagShift:0));
        outfit=chosen.worn(helmet);
    }
    bool validDress() const {
        if(faction)return !fit.bits && outfit.empty();
        return fit.valid(look) && outfit.matches(look&1);
    }
    Vec view() const {
        if(fall.active()) {
            const auto head=fall.point(rig::Skull);
            return pos+Vec{head.x,head.z};
        }
        return pos+right(yaw)*lean;
    }
};
// The velocity delivered to the body, not the speed of a flying object.
// Store it once at impact, including the local point on the victim. Local
// and remote Verlet solvers both consume the same rounded values.
struct FallImpulse {
    int8_t x=0,y=0,z=0; // units of 1/32 m/s
    Zone zone=Zone::Auto;
    int8_t dx=0,dz=0; // horizontal offsets in 1/64 m
    int16_t rise=0; // above the ground, 1/256 m
    bool active() const {return zone!=Zone::Auto;}
    float height() const {return rise/256.f;}
    Vec offset() const {return {dx/64.f,dz/64.f};}
    Vec velocity() const {return {x/32.f,z/32.f};}
    float vertical() const {return y/32.f;}
    bool valid() const;
    static FallImpulse contact(Vec axis,float slope,float amount,Zone zone,Vec offset,float height);
};
static_assert(sizeof(FallImpulse)==8);
// Cosmetic effects are downstream of the authoritative simulation. A death
// can be reconstructed from an occupied or looted body after a late join.
enum class Fx : uint8_t { Flight, Surface, Contact, Blood, Fall, Glass };
struct Strike {
    Fx kind{};
    int8_t owner = -1;
    int16_t index = -1;
    int round = 0, frame = 0;
    unsigned seed = 0;
    Vec from{}, to{}, normal{};
    float y = 0, h = 0, ny = 0;
    Actor body{};
    FallImpulse impulse{};
    uint8_t strength=0; // Cosmetic response along a flight, in 1/32 m/s.
    float lift=0; // Height above the endpoint chord at its midpoint.
    float height(float t) const {return y+(h-y)*t+4*lift*t*(1-t);}
    bool valid() const;
};
// Contact with the animated head in the shot's simulation frame. All three
// subregions report to Head on the injury screen.
enum class HeadPart : uint8_t { Crown, Ear, Face };
HeadPart headContact(const Actor &actor,Vec hit,float height,WorldState state);
inline float throughbornScale(const Actor &a,Zone part) {
    const auto k=a.visitor();
    if(k==Visitor::None)return 1;
    if(k==Visitor::Bell && part==Zone::Head)return 1.16f;
    if(k==Visitor::Porter && part==Zone::Head && a.action()==Gesture::Strike)return .34f;
    // Match the open front of the furnace and the widening lens.
    if(k==Visitor::Kiln && part==Zone::Chest && a.action()==Gesture::Land &&
       a.progress()>=.10f && a.progress()<.71f)return 1.43f;
    if(k==Visitor::Negative && part==Zone::Head && a.action()==Gesture::Coil)return 1.62f;
    return profile(k).resistance;
}
inline Vec porterImpact(const Actor &a,WorldState bits) {
    Vec p=a.pos+front(a.yaw)*1.05f;
    return visitorPath(a.pos,p,bits)?p:a.pos;
}
inline int porterAftershock(const Actor &a) {
    using namespace threat::porter;
    if(a.hp<=0 || a.visitor()!=Visitor::Porter)return -1;
    if(a.action()==Gesture::Strike)return beat(a.focusHeight,a.look&1)-impact;
    if(a.action()==Gesture::Land)return finish-impact+int(a.progress()*profile(Visitor::Porter).recovery);
    return -1;
}
inline float porterShake(int age,float distance) {
    if(age<0 || age>34 || distance>=16)return 0;
    float strength=1-distance/16;
    return strength*strength*std::exp(-age*.13f)*(1-clamp((age-27)*.125f,0.f,1.f));
}
struct Flight {
    Strike trail{};
    int target=-1;
    bool song=false;
    Zone zone=Zone::Auto;
    HeadPart part=HeadPart::Crown;
    float distance=0, loss=0;
    FallImpulse impulse{};
    float visitorScale=0; // historical weak point, calculated by the host
};
inline Item policeVest(const Actor &a) {
    // On a uniform the vest bit marks a step up from standard issue.
    // Constables start without armour. Patrol and Wardens start in Weave.
    if(a.faction!=1)return None;
    if(a.costume()==6)return (a.look&2)?Weave:None;
    return (a.look&2)?Carapace:Weave;
}
inline uint8_t remains(const Actor &a) {
    const int variant=(a.look>>4)&3;
    if(a.named())return uint8_t(13+int(a.visitor()));
    return a.faction==2 ? 9+variant : 1+a.costume();
}
Zone region(const Actor &actor, Vec at, float y);
enum class Impact : uint8_t { Standard, Militia, Piercing };
constexpr Impact loadImpact(Item k) {
    return k>=Dross && k<=SaltShot ? Impact::Militia :
           k>=Aurora && k<=Furnace ? Impact::Piercing : Impact::Standard;
}
struct BodyPoint { Vec pos; float y; };
BodyPoint bodyPoint(const Actor &actor,Zone zone,int frame=0);
Zone bodyHit(const Actor &actor,const Ray &ray,WorldState state,float &nearest,int frame=0);
int armourSlot(Item body,Zone zone);
int protection(Item piece,int loss,bool lined,Impact impact);
float absorb(Item helmet,Item body,bool lined,array<uint8_t,2> &loss,Zone zone,Impact impact,float amount);
// Camera and projectile aim share a fixed-step impulse. New shots add to
// the unfinished return, including when the fire control is held down.
struct Kick {
    Vec shift{}, spring{};
    void fire(const Kit &gun, float ads, int pose, uint32_t sequence);
    void settle() {
        if(!shift.x && !shift.z && !spring.x && !spring.z)return;
        shift=shift*.798f+spring*.566f;
        spring=spring*.47f;
        if(std::abs(shift.x)+std::abs(shift.z)<.000012f &&
           std::abs(spring.x)+std::abs(spring.z)<.000012f)*this={};
    }
    bool valid() const {return shift.len()<.50f && spring.len()<.50f;}
};
struct Player {
    Loadout gear{};
    Metabolism diet{};
    array<float, 4> xp{};
    RaidTick searchUntil = 0;
    uint8_t searchPaused = 0;
    uint32_t searchPocket = 0;
    uint32_t searchTag = 0;
    RaidTick carryUntil = 0;
    bool searching() const { return searchUntil || searchPaused; }
    float food = 81, water = 86, stam = 100, vy = 0, walk = 0, cd = 0, reload = 0;
    Portal portal{};
    Health health{};
    RaidTick hitTick=0;
    uint8_t impact=0;
    Zone lastZone=Zone::Auto;
    uint8_t changeLoad=0, holstered=0, triggerHeld=0, reloadCount=0;
    float shotAge=2, reloadSpan=0, shoulder=0;
    float bloom=0, unsettled=0;
    void steady(const Actor &a,bool raised);
    float spread(int pose) const; // tangent of the shot-centre cone half angle
    // Authority only. The whole opposing side shares a surprise window.
    int lastIncoming=-10000, openingRounds=0;
    bool grazed=false;
    Kick kick{};
    Grip grip() const {
        return holstered || !isFrame(kit().frame) ? Grip::Fists : isSidearm(kit().frame) ? Grip::Short : Grip::Long;
    }
    int16_t recovered = 0, kills = 0, opened = -1;
    int8_t spawn = -1, result = 0;
    int completed = 0;
    int found = 0;
    uint8_t entryKeys=0; // Carried through deployment, independent of a shared door opening.
    uint8_t exits = 0, tired = 0, calling = 0;
    uint8_t torch = 0, vision = 0, leadFoot = 0;
    int16_t velX = 0, velZ = 0; // horizontal velocity in mm/s for Quake-style friction & accel
    float jumpSpeed() const {return 3.9f+.0035f*xp[2];}
    bool canJump(const Actor &a) const {
        return !a.pose && !a.heave && !overloaded() && !a.jump && !a.vault.active() && vy<=0 && stam>=20;
    }
    void launchJump(float scale) {
        vy=jumpSpeed()*scale;
        xp[2]=std::min(100.f,xp[2]+1);
        stam-=20;
    }
    static float stepLength(const Actor &a) {
        if (a.pose == 2) return .62f;
        if (a.pose == 1) return .96f;
        const float s = clamp((a.speed - 3.6f) / 2.2f, 0.f, 1.f);
        return 1.22f + .46f * s * s * (3.f - 2.f * s);
    }
    bool footfall(const Actor &a,bool landing) {
        if(a.jump || (!landing && walk<=stepLength(a)))return false;
        leadFoot^=1;
        walk=0;
        return true;
    }
    uint16_t venom = 0, slick = 0;
    uint16_t poisonLoss = 0, depletionLoss = 0;
    const Kit &kit() const { return gear.arms[gear.active]; }
    int energy() const { return kit().shots(); }
    // The rail has its own power. An empty chamber or a removed magazine
    // does not cut the light during a reload or a butt strike.
    bool laserOn() const {return grip()!=Grip::Fists && kit().laser();}
    int reserve() const { return gear.count(gear.reserveType(gear.active)); }
    float load() const { return gear.weight(); }
    float loadLimit() const {return diet.has(Benefit::Strength) ? boostedLoad : maxLoad;}
    bool overloaded() const {return load()>loadLimit()+.0001f;}
    float burden() const {return load()*(diet.has(Benefit::Strength)?.5f:1.f);}
    float maxStam() const { return 100 + xp[0] / 50; }
};
// The same offsets are used by the authority and first-person camera.
// They don't accumulate in mouse input, so recovery is independent of FPS.
inline Vec shooterAngles(const Player &p,int time,int pose=0) {
    float t=float(time);
    const float focus=p.diet.has(Benefit::Focus)?.30f:1.f;
    float sway=p.health.instability()*focus;
    float age=float(time+1-int(p.hitTick));
    float jolt=p.hitTick && age>=0 && age<23 ? (1-age/23.f)*p.impact*.00034f : 0;
    Vec aim=p.kick.shift;
    // Sight drift is deterministic and visible through the actual sight.
    // A settled first shot follows this exactly, including sight drift.
    if(p.shoulder>0 && isFrame(p.kit().frame)) {
        const float spread=focus*p.kit().handling().mrad*.001f*p.shoulder*(pose==2?.55f:pose?.76f:1.f);
        aim=aim+Vec{spread*(.72f*std::sin(t*.039f)+.28f*std::sin(t*.091f)),
                    spread*(.52f*std::sin(t*.028f)+.21f*std::cos(t*.069f))};
    }
    if (!sway && !jolt) return aim;
    float side=p.lastZone==Zone::LeftArm || p.lastZone==Zone::LeftLeg ? -1.f:1.f;
    return aim+Vec{sway*(.009f*std::sin(.104f*t)+.005f*std::sin(.341f*t))+side*jolt*std::cos(.51f*age),
            sway*(.008f*std::sin(.167f*t)+.005f*std::cos(.41f*t))+jolt*std::sin(.67f*age)};
}
inline void gaitPhase(Actor &a,float travel) {
    if (!a.limp || a.creeping() || a.pose==2) return;
    // Keep fractional progress even at a slow hobble. Only the quantised
    // phase and two leg states have to cross the network.
    float cycle=a.pose ? .78f : 1.16f;
    a.limpPhase=std::fmod(a.limpPhase+travel/cycle,1.f);
    a.stride=uint8_t(int(a.limpPhase*64)&63);
}
inline float loud(const Player &p, const Actor &a) {
    return std::min(1.7f, (.36f + a.speed * .13f) *
                              (a.pose == 2   ? .42f
                               : a.pose == 1 ? .67f
                                             : 1) *
                              (.7f + encumbrance(p.load()) / 34));
}
#ifdef DC_FULL_DISTRICTS
void walkPlayer(Actor &a,Vec &step,WorldState bits);
// Survey positions use the same footprint and slab test as the player.
bool standingRoom(Vec at,float deck,WorldState bits);
bool leanClear(const Actor &a,Vec to,WorldState bits);
#else
inline void walkPlayer(Actor &a,Vec &step,WorldState bits){move(a.pos,step,bits);}
inline bool leanClear(const Actor &,Vec to,WorldState bits){return !blocked(to,bits,.12f);}
#endif
Vault planVault(const Actor &a,const Player &p,Vec dir,float speed,WorldState bits);
void traverse(Actor &a,Player &p,const Input &i,Vec &step,Vec &vel,WorldState bits);
inline float brushPace(const Actor &a,WorldState bits,bool running) {
    if(a.jump>0 || a.vault.active() || a.onCover || a.deck>.8f)return 1.f;
    float depth=0;
    for(const Block *b:spatial(bits).get(a.pos).brush) {
        if(!b->thicket() || std::abs(a.deck-b->y)>.48f)continue;
        const float r=b->w*.5f;
        const float reach=r+.26f;
        const Vec d=a.pos-*b;
        const float d2=d.x*d.x+d.z*d.z;
        if(d2>=reach*reach)continue;
        const float t=clamp((reach-std::sqrt(d2))/.69f,0.f,1.f);
        depth=std::max(depth,t*t*(3-2*t));
    }
    // Ease through loaded branches. Keep heading, stance, sprint input and
    // aim under the player's control. Overlapping bushes never stack drag.
    return 1-depth*(a.pose==2?.06f : a.pose||a.creeping()?.08f : running?.26f:.13f);
}
inline bool movement(Actor &a, Player &p, const Input &i, WorldState bits) {
    a.yaw = i.yaw;
    const float mag = std::hypot(float(i.x), float(i.z)), burden=p.burden(), mass = encumbrance(burden);
    const bool heavy=burden>maxLoad+.0001f;
    bool run = !heavy && !a.heave && !a.swing.frame && !p.health.legs() && i.sprint && !a.pose && !i.ads && p.stam > 0 && !p.tired && mag > 0;
    float maxSpeed = (run           ? 6.4f
                      : a.pose == 2 ? 1.48f
                      : a.pose == 1 ? 2.15f
                                    : 3.85f) *
                     (1 + p.xp[1] / 24000) * std::max(.67f, 1 - (mass - 5) * .008f) * (i.ads ? .64f : 1);
    maxSpeed *= (a.swing.frame ? .76f : 1.f) * p.health.pace() * (p.slick ? .62f : 1.f);
    if(heavy)maxSpeed*=.48f;
    else if(a.heave)maxSpeed*=.26f;
    else if(p.diet.has(Benefit::Pace) && !a.vault.active())maxSpeed*=1.18f;
    if(mag>0)maxSpeed*=brushPace(a,bits,run);
    // Quake / GoldSrc player move (PM_Friction + PM_Accelerate / PM_AirAccelerate).
    Vec vel{p.velX * .001f, p.velZ * .001f};
    const Vec wishdir = mag > 0 ? (front(a.yaw) * i.z + right(a.yaw) * i.x) * (1.f / mag) : Vec{};
    const float wishspeed = mag > 0 ? maxSpeed : 0.f;
    const bool grounded = a.jump <= 0 && p.vy <= 0;
    if (grounded) {
        // PM_Friction: scale stopSpeed with maxSpeed so slow stances (crawl / ADS)
        // never get choked by friction exceeding acceleration while holding WASD.
        const float cur = vel.len();
        if (cur > 0) {
            const float stopSpeed = std::min(1.45f, std::max(.35f, maxSpeed * .55f));
            const float friction = p.slick ? 5.2f : a.pose == 2 ? 7.6f : 8.0f;
            const float control = cur < stopSpeed ? stopSpeed : cur;
            const float drop = control * friction * tick;
            const float next = std::max(0.f, cur - drop);
            vel = vel * (next / cur);
        }
        // PM_Accelerate projects current velocity onto wishdir for snappy direction changes.
        const float weightScale = clamp(1.06f - (mass - 5.f) * .009f, .78f, 1.06f);
        const float accel = (a.pose == 2 ? 14.5f : a.pose == 1 ? 13.5f : 13.2f) * weightScale * (p.slick ? .72f : 1.f);
        if (wishspeed > 0) {
            const float current = vel.x * wishdir.x + vel.z * wishdir.z;
            const float add = wishspeed - current;
            if (add > 0) {
                float stepAccel = accel * tick * wishspeed;
                // Crisp Quake/GoldSrc first-step footwork from standstill (jiggle-peek & dodge
                // responsiveness), while still ramping smoothly up to full walk/sprint speed.
                if (cur < .25f && a.pose == 0 && !p.slick)
                    stepAccel = std::max(stepAccel, std::min(wishspeed, 3.15f * weightScale));
                vel = vel + wishdir * std::min(add, stepAccel);
            }
        }
        const float postSpeed = vel.len();
        if (postSpeed > maxSpeed && maxSpeed > 0) {
            // Bleed excess speed smoothly when dropping from sprint into walk/crouch/ADS.
            const float bleed = std::max(maxSpeed, postSpeed - 14.f * tick);
            vel = vel * (bleed / postSpeed);
        }
    } else if (wishspeed > 0) {
        // Modest Quake III air control without allowing bunny-hop speed exploits.
        const float airWish = std::min(wishspeed, 1.45f);
        const float current = vel.x * wishdir.x + vel.z * wishdir.z;
        const float add = airWish - current;
        if (add > 0) {
            vel = vel + wishdir * std::min(add, 2.4f * tick * wishspeed);
            const float cur = vel.len();
            const float airCap = std::max(maxSpeed, 6.8f);
            if (cur > airCap) vel = vel * (airCap / cur);
        }
    }
    Vec before = a.pos;
    Vec step = vel * tick;
    const float base = a.floor(bits);
    if (step.len() > 1e-5f && a.jump == 0) {
        const float grade = (elevation(before + step, bits) - elevation(before,bits)) / std::max(.001f, step.len());
        // The simulation, local prediction and replay all use the same grade.
        step = step * (1.f / (std::sqrt(1.f + grade*grade) + .39f * std::max(0.f, grade)));
    }
    const bool traversing=!grounded || a.onCover || a.vault.active();
    if(traversing)traverse(a,p,i,step,vel,bits);
    else walkPlayer(a,step,bits);
    const Vec moved = a.pos - before;
    const float horiz = moved.len();
    // Clip stored velocity against blocking walls (PM_ClipVelocity style) so
    // pushing into geometry never accumulates phantom sideways momentum.
    if (!traversing && step.len() > 1e-5f) {
        if (horiz < 1e-5f) vel = {};
        else if (horiz < step.len() * .96f) {
            const Vec slide = moved * (1.f / horiz);
            const float along = std::max(0.f, vel.x * slide.x + vel.z * slide.z);
            vel = slide * std::min(along, horiz / tick);
        }
    }
    p.velX = int16_t(clamp(std::round(vel.x * 1000.f), -12000.f, 12000.f));
    p.velZ = int16_t(clamp(std::round(vel.z * 1000.f), -12000.f, 12000.f));
    // Transferring the feet from a jump to a supporting surface must
    // not register as a sudden burst of running speed or distance XP.
    float rise = traversing ? 0.f : a.floor(bits) - base;
    float travel = std::hypot(horiz, rise);
    a.speed = travel / tick;
    p.walk += travel;
    a.limp=p.health.gait();
    gaitPhase(a,travel);
    // Smooth Arma/Tarkov tactical lean (~0.14s out, ~0.11s return), clipped against cover.
    const float leanGoal = .29f * i.lean;
    const float leanRate = std::abs(leanGoal) > std::abs(a.lean) ? 2.15f : 2.65f;
    const float leanStep = leanRate * tick;
    const float nextLean = std::abs(leanGoal - a.lean) <= leanStep
                               ? leanGoal
                               : a.lean + (leanGoal > a.lean ? leanStep : -leanStep);
    if (a.vault.active())a.lean=0;
    else if (leanClear(a,a.pos+right(a.yaw)*nextLean,bits))
        a.lean = nextLean;
    else if (!leanClear(a,a.view(),bits))
        a.lean = 0;
    a.rememberMotion(before,p.vy);
    const bool wind=p.diet.has(Benefit::Wind);
    p.stam = clamp(p.stam + tick * (a.swing.frame ? 0 : run && travel > 0 ? (-13 - mass * .28f)*(wind?.5f:1.f)
                                    : a.jump                         ? 0
                                    : std::min(p.food, p.water) < 20 ? 4
                                                                     : wind ? 19 : 12),
                   0.f, p.maxStam());
    if (p.stam < 1)
        p.tired = 1;
    if (p.stam > 22)
        p.tired = 0;
    if (run)
        p.xp[0] = std::min(600.f, p.xp[0] + travel);
    p.xp[1] = std::min(1680.f, p.xp[1] + travel);
    return run && travel>0;
}
struct Find {
    Item item=None;
    uint8_t units=0;
};
// A body keeps what the player wore at impact, independent of what
// is still available to loot. The remains tag already carries the role.
struct FallenLook {
    enum : uint8_t { PlayerKit=16, RivalKit=32 };
    uint8_t gear=0;
    GearFit fit{};
    wear::Outfit style{};
    static FallenLook capture(const Actor &a) {
        if(a.faction && a.faction!=scavFaction)return {};
        return {uint8_t((a.faction?RivalKit:PlayerKit)|(a.look&7)),a.fit,a.outfit};
    }
    bool valid(int remains) const {
        if(remains<1 || remains>5 || !fit.valid(gear))return false;
        return (gear&~7)==PlayerKit ? style.matches(gear&1) :
               (gear&~7)==RivalKit && remains<=4 && !fit.bits && style.empty();
    }
    void restore(Actor &a,int costume) const {
        if(!gear)return;
        a.faction=(gear&RivalKit)?scavFaction:0;
        const int role=a.faction?costume:(costume+1)%raiderCount;
        a.look=uint8_t((role<<4)|(gear&7));
        a.fit=fit;
        a.outfit=style;
    }
};
struct Loot {
    Vec pos;
    uint8_t type = 0;
    Bag bag{};
    uint8_t outfit = 0;
    uint8_t pouch = 0;
    float deck=0;
    bool parcel() const { return type==3; }
    const char *luggageName() const {
        constexpr const char *labels[]={"Waist duffel","Shoulder case","Left satchel","Right satchel"};
        return parcel() && pouch<carriedBags ? labels[pouch] : outfit==porterRemains ? "Lost Property Man" : nullptr;
    }
    Pockets packs{};
    // Only the host retains discoveries. A replica receives a filtered grid.
    array<std::bitset<storeSize>,clients> known{};
    std::bitset<storeSize> deposited{},uncovered{};
    // Opening leaves a physical trace for this raid, even when the search
    // is interrupted or someone later puts something back.
    bool searched = false;
    bool unopenedStock = false;
    bool stocked() const { return unopenedStock || bag.slots()>0; }
    // Only a nearby loose site's outward appearance crosses the wire.
    // On the host the bag is authoritative, including partial transfers.
    Find shown{};
    FallenLook appearance{};
    Find find() const {
        if (unopenedStock) return shown;
        for (int i=0;i<Count;i++) if (bag[i]) return {Item(i),uint8_t(bag[i])};
        return {};
    }
};
bool isSurfaceItem(Item k);
Find rollFind(uint32_t seed,WorldState bits,int index,int surge);
void stockContainer(Loot &box,uint32_t seed,WorldState bits,int index,int surge);
int pocketCredits(uint32_t seed,WorldState bits,int actor,int tick);
// Hostile art and remains share the high two variant bits.
enum Hollow : uint8_t { Rasp, Venin, Halo, Canker };
constexpr int hollowHP[]={240,210,255,250};
constexpr int tellTicks[] = {27,36,49,43};
constexpr float rushStep=.205f; // 12.3 m/s, within the packed motion range.
constexpr int challengeTicks=12;
// Attack reach is the distance at commitment. A bolt can cross that
// distance and keep going. Warnings use the same recording and tick budget.
inline constexpr float boltSpeed[]={0,26.f,36.f,19.5f};
inline constexpr float attackReach[]={8.f,24.f,35.f,24.f};
struct Cadence { float stride, roam, listen, chase; };
inline constexpr Cadence gaitTable[]={{1.91f,1.92f,4.18f,8.65f}, {1.79f,1.77f,3.72f,7.16f},
                                      {2.01f,1.86f,3.93f,7.61f}, {1.72f,1.53f,3.29f,6.29f}};
inline Hollow hollow(const Actor &a) { return Hollow((a.look>>4)&3); }
// Resolve before removing the actor. Visitor look bits are also used by
// generic Hollow meshes, so never classify a named visitor by its colour.
inline HorrorKind horrorKind(const Actor &a) {
    if(a.faction!=2)return HorrorKind::Count;
    if(!a.named())return HorrorKind(hollow(a));
    static_assert(int(HorrorKind::Operator)+visitorCount==huntKinds);
    return HorrorKind(int(HorrorKind::Operator)+int(a.visitor()));
}
struct Bolt {
    Vec start{}, end{};
    float y=0, h=0;
    int fired=0, arrival=0, impact=0;
    int8_t owner=-1;
    Hollow kind=Venin;
    bool live(int now) const {
        return owner>=clients && now>=fired && (!impact || now-impact<(kind==Canker ? 300 : 32));
    }
    float fraction(float frame) const {
        return clamp((frame-fired)/std::max(1,arrival-fired),0.f,1.f);
    }
    Vec pos(float frame) const {return start+(end-start)*fraction(frame);}
    static float arc(Hollow kind,float t) {
        return (kind==Canker ? 6.4f : kind==Venin ? 1.15f : 0.f)*t*(1-t);
    }
    float height(float frame) const {
        float t=fraction(frame);
        return y+(h-y)*t+arc(kind,t);
    }
};
inline constexpr int boltCount=16;
inline constexpr float poolRadius=2.7f;
inline constexpr int bilePulse=45, tellSpacing=18;
// Two consecutive sightings on the host. A remembered sound, a new
// opponent or an old sighting never supplies a travel direction.
struct SightTrack {
    Vec last{}, pace{};
    int who=-1, at=-100;
    bool observe(int frame,int id,Vec position,float cap=4.f) {
        const int age=frame-at;
        if (who==id && !age) return true;
        const bool continuous=id==who && age>0 && age<=4;
        pace=continuous ? (position-last)*(1.f/(age*tick)) : Vec{};
        const float speed=pace.len();
        if (speed>8.f) pace={}; // a lift, throw or discontinuous pose
        else if (speed>cap) pace=pace*(cap/speed);
        who=id;at=frame;last=position;
        return continuous;
    }
    float retreat(Vec gap) const {
        return std::max(0.f,(pace.x*gap.x+pace.z*gap.z)/std::max(.01f,gap.len()));
    }
};
// Only the spoken line is replicated. An assignment never names a quarry.
enum class Directive : uint8_t { Cover, Hold, Check, Flank, Rear, Hollow, Support, None };
struct Bot {
    SightTrack track{};
    Vec home{}, goal{};
    float cd = 0, walk = 0;
    int target = -1;
    bool alert = false;
    enum class Response : uint8_t { None, Watch, Check, Rush, Cover };
    Response response=Response::None;
    bool investigating() const {return response!=Response::None;}
    // A burst is one decision. A closer shot can interrupt it.
    int shotHeard=-10000, firedAt=-10000;
    float urgency=0;
    Vec shotMark{};
    int attacker=-1, hitAt=-10000;
    int pauseUntil = 0;
    // Follow the last perceived position until new evidence or changed
    // geometry invalidates the route. Combat orders have their own steps.
    struct {
        vector<Vec> corners;
        Vec goal{}, previous{};
        int last=-2, retry=0, yielded=-2, bypassAt=0, passing=-4, since=0;
        uint16_t doors=0, waiting=0;
    } route;
    // Temporary detour to a measured takeoff. The original route remains
    // intact until the actor can actually commit to a clear landing.
    struct Crossing {
        Vec launch{},via{},goal{},exit{};
        int probe=0,until=0;
        float pace=0,vertical=0;
        bool moving=false;
    } crossing;
    struct Bound {
        Vec origin{},dir{};
        float start=0,end=0,rise=0,distance=0;
        float speed=0; // committed ground speed. Zero means a vertical jump.
        int ready=0,stepAt=-2;
        bool rail=false,backing=false;
        float hover=0;
        Vec landing() const {return origin+dir*distance;}
        // Encounter pace is an animation blend. Measure the last real
        // step for take-off, including a stop between decisions.
        void step(int now,float metres) {stepAt=now;speed=metres/tick;}
        float incoming(int now) const {return now==stepAt+1?speed:0.f;}
    } bound;
    uint16_t approachDoors=0;
    float stepDistance = 0;
    Vec waypoint{};
    int until = 0, answerAt = 0, interval = 0, answered = 0;
    // These are only updated by evidence. A hidden player's live coordinates
    // are never used as an AI destination.
    int suspect=-1, studying=-10000, seen=-10000, heard=-10000, searchUntil=0, committed=0;
    float recognition=0;
    int dazed=0, trapped=0, rattled=0, distracted=0;
    int release=0, rushing=0, door=-1, doorAt=0, shots=0;
    int noticed=-1000, challenge=-1000, spent=-1000, land=-1000, forage=-1000;
    float gait=0, sightHeight=0;
    Vec aim{}, fork{}, orbit{};
    float aimHeight=0;
    int warned=-1000, warnedWho=-1;
    bool circling=false;
    int post=-1, dwell=0, assistAt=0, dutyAt=0;
    // Patrol orders and contact memory are authority-only. An order contains
    // a place and an expiry, never a pointer to a hidden character.
    enum class Order : uint8_t { None, Hold, Cross, Close, Skirt, Creep, Retreat, Rush,
                                 TakeCover, Hide, Peek };
    Vec shelter{}, edge{}, avoided{};
    int underFire=0, breakAt=0, avoidUntil=0, chargeAt=0, exposeUntil=0;
    float shoulder=0;
    bool lowCover=false;
    bool usingCover() const {return order==Order::TakeCover || order==Order::Hide || order==Order::Peek;}
    void standDown() {
        order=Order::None;
        planAt=exposeUntil=0;
        approach.clear();
    }
    Order order=Order::None;
    int leader=-1, reportUntil=0, planAt=0, relayAt=0, choices=0;
    Directive assignment=Directive::None;
    int nextOrder=0;
    Vec report{}, postMove{};
    vector<Vec> approach{};
    Kit issued{};
    unsigned supplySeed=0;
    Item passKey=None;
    int firedRounds=0, magAt=-1;
    Health injury{};
    int lastContact=-1, lastReport=-10000;
    bool responding(int now) const {return leader>=clients && now<reportUntil;}
    Vec station{}, patrol{}, via{};
    float watchYaw=0;
    bool sentry=false, returning=false, joining=false;
    int retryPath=0;
    array<uint8_t,2> wornLoss{};
    // A sighting starts a short pursuit. Hearing a random noise cannot.
    int pursuitUntil=0, clashUntil=0, evadeUntil=0, evadeAt=0, fearing=-1;
    Vec danger{}, retreat{};
    struct Escape {
        // The destination and last observed threat are frozen at departure.
        // A fleeing guard has no access to the creature's current position.
        int reconsider=0, end=0, partner=-1, stalled=0;
        bool split=false;
        uint16_t doors=0;
        Vec danger{};
        vector<Vec> path;
    } escape;
    bool fleeing() const {return !escape.path.empty();}
    int nextCall=0, lastCall=-1000;
    uint8_t listeners=0;
};
// Server-only inventory and movement plans. Actor already carries the visible state.
struct Scavenger {
    Loadout gear;
    Pockets packed;
    vector<Vec> path;
    uint16_t pathDoors=0;
    std::bitset<lootLimit> visited{};
    int entrance = -1, site = -1, exit = -1, taken = 0, waitUntil = 0, listenUntil = 0;
    bool escaped = false, avoiding=false, cashOut=false;
    int lostAt=-1;
};
struct Order {
    int id = 0, seller = 0, price = 0;
    Item item = None;
    uint8_t loss = 0, quantity = 1;
    Kit kit{};
};
// The two manifestations keep a separate, non-attacking crossing clock.
// Store lift in centimetres and the rail variant in the high bit.
struct CrossingPose {
    uint8_t phase=0,lift=0,running=0;
    int frame() const {return phase&127;}
    bool rail() const {return phase&128;}
    float height() const {return lift*.01f;}
    bool valid(int duration) const {
        return frame() ? frame()<duration && lift<=250 && running<=1 : !phase && !lift && !running;
    }
};
// A manifestation is never a squad member. Only the visible pose, vital
// signs and the travelling front are replicated. Keep quarry and routes local.
struct Choir {
    enum Stage:uint8_t { Quiet, Waiting, Stare, Rising, Hunt, Gather, Rush, Winded, Swipe, Hold, Toss, Recover, Roam, Appeased, Collapse, Gone };
    static constexpr int strength=1400, wake=93, reach=25, grip=105, flight=36, respite=204, decay=96;
    static constexpr int windup=32, charge=46, fatigue=136;
    static constexpr int turnGrace=72, firstCry=17;
    static constexpr float arm=2.62f, speed=.388f, radius=22.f, dash=16.8f;
    Vec pos{},origin{};
    RaidTick since=0,waveAt=0,hitAt=0,callAt=0,lostAt=0;
    uint16_t health=0;
    int16_t bearing=0;
    Stage stage=Quiet;
    int8_t captive=-1;
    int8_t solo=0;
    uint8_t pace=0;
    // Phase follows travelled distance, so the renderer never has to
    // integrate footsteps or infer a transition from missing snapshots.
    uint16_t gait=0;
    Stage prior=Quiet;
    uint8_t priorAge=0;
    int8_t severed=4; // -3..3 mouths, 4 means intact
    CrossingPose crossing{};
    void enter(Stage next,int now) {
        prior=stage;
        priorAge=uint8_t(clamp(age(now),0,255));
        since=now;
        stage=next;
    }
    int age(int now) const {return now-since;}
    float yaw() const {return bearing*.0001f;}
    Vec forward() const {return {std::sin(yaw()),std::cos(yaw())};}
    Vec side() const {return {std::cos(yaw()),-std::sin(yaw())};}
    bool holds(int id) const {return id>=0 && captive==id;}
    bool present() const {return stage!=Quiet && stage!=Gone;}
    bool alive() const {return present() && health && stage!=Collapse && stage!=Appeased;}
    int mouths() const {return (health+strength/7-1)/(strength/7);}
    bool singing(int k) const {return 2*std::abs(k)-(k<0)<mouths();}
    float ring(int now) const {
        float r=(now-waveAt)*speed;
        return waveAt && r>=0 && r<=radius ? r : -1;
    }
    bool valid(int now,int start,int area) const;
    bool contact(const Ray &r,WorldState bits,float &closest,int now) const;
};
static_assert(sizeof(Choir)==52);
struct ChoirHunt {
    Bot::Bound bound{};
    int quarry=-1, seen=0, scanAt=0, pathAt=0, singAt=0, swingAt=0;
    int phrase=0, callAt=0, rushAt=0, wanderAt=0, weepAt=0;
    int interestUntil=0, pulseAt=0;
    int door=-1, batterUntil=0;
    bool visible=false;
    Vec goal{},aim{},cast{};
    std::bitset<actors> struck{};
    vector<Vec> path;
};
// Public state describes things that physically change on the map. All
// unopened draws, item locations, call decks and puzzle answers stay local.
enum class Trigger : uint8_t { Discovery, Receiver };
enum class Manifestation : uint8_t { None, Choir, Undertide };
struct CurseRule {
    Trigger trigger;
    Item item;
    Manifestation effect;
    int weight, interval;
    Item ordinary;
};
inline constexpr CurseRule curses[]{
    {Trigger::Discovery,RedReel,Manifestation::Choir,1,240,Cassette},
    {Trigger::Receiver,None,Manifestation::Choir,1,0,None},
    {Trigger::Discovery,DiverBell,Manifestation::Undertide,1,0,Pearl}
};
struct Invocation {
    int remaining=0, bellIn=0, pending=-1, nextAt=0, signalAt=0, recallAt=0;
    unsigned signals=0;
    Item item=None;
    Manifestation active=Manifestation::None;
    static int roll(unsigned seed,int district);
    static int bellRoll(unsigned seed,int district);
    static const CurseRule *pick(Trigger trigger,unsigned word,Item wanted=None);
};
struct Rite {
    RaidTick started=0;
    int8_t owner=-1, station=-1;
    uint8_t seals=0;
    static constexpr int tune=150, finish=228;
    int ticks() const {return station==2 ? finish : tune;}
};
// World-facing contacts. The clocks are host ticks, including ringing and
// the brief period in which a ringing handset can be picked up.
struct Telephone {
    Vec pos,facing;
    float height;
    int period,first,second;
    int beat(int time) const {return time<first ? -1 : (time-first)%period;}
};
inline constexpr Telephone compactPhones[2][3]{
    {{{3.44f,-63.53f},{0,1},1.66f,1157,162,218},
     {{-7,30},{1,0},1.66f,1631,422,477},
     {{-6.91f,55.99f},{0,-1},1.05f,2039,939,995}},
    {{{19.47f,-48.47f},{0,-1},1.66f,1231,272,328},
     {{38.896f,48.13f},{0,1},1.176f,1783,553,609},{}}
};
#ifdef DC_FULL_DISTRICTS
inline auto exchanges=[]{
    std::array<std::array<Telephone,3>,districtCount> sets{};
    for(int area:mapSize::rotation) {
        const auto &points=trial::layout(area).phones;
        const int base = area == 1 ? 1 : 0;
        for(int k=0;k<int(points.size()) && k<3;++k){
            auto &p=sets[area][k];
            p=compactPhones[k==2?0:base][k];
            p.pos=points[k].pos;
            p.facing=points[k].facing;
            p.height=points[k].height;
        }
    }
    return sets;
}();
inline void refreshExchanges(int area) {
    if (area < 0 || area >= districtCount) return;
    const auto &points = trial::layout(area).phones;
    const int base = area == 1 ? 1 : 0;
    for (int k = 0; k < int(points.size()) && k < 3; ++k) {
        auto &p = exchanges[area][k];
        p = compactPhones[k==2?0:base][k];
        p.pos = points[k].pos;
        p.facing = points[k].facing;
        p.height = points[k].height;
    }
}
#else
inline constexpr auto &exchanges=compactPhones;
#endif
constexpr int telephoneCount(WorldState state){return mapSize::full || state.district!=1 ? 3 : 2;}
struct Connection {
    RaidTick began=0, quietUntil=0;
    int8_t listener=-1;
    uint8_t recording=0;
    int8_t replacing=-1;
    uint8_t reserved=0;
    static constexpr int lift=20,lower=14;
    bool connected() const {return listener>=0;}
    int speech() const {return began+lift;}
    int end() const {return speech()+handset::duration(recording);}
    int holder(int now) const {
        return connected()?listener:now<began?replacing:-1;
    }
    float raised(int now) const {
        // Hangup reverses a partial pickup without snapping to the ear.
        return clamp(connected()?(now-began)/float(lift):(began-now)/float(lower),0.f,1.f);
    }
};
struct Exchange {
    static constexpr int liftTicks=82*60;
    array<Connection,3> lines{};
    RaidTick liftUntil=0,returnAt=0;
    int8_t callback=-1;
    uint8_t answered=0;
    bool live() const {
        if(liftUntil || callback>=0 || answered)return true;
        for(auto &line:lines)if(line.connected() || line.quietUntil)return true;
        return false;
    }
    const Connection *carried(int id,int now) const {
        if(id>=0 && id<clients)for(auto &c:lines)if(c.holder(now)==id)return &c;
        return nullptr;
    }
    bool ringing(int k,int now,WorldState state) const;
    bool valid(int now,WorldState state) const;
    bool platform(Vec p,int time,WorldState state) const;
    static Vec cage(WorldState state);
};
struct CallDeck {
    array<uint8_t,handset::Count> order{};
    int cursor=handset::Count;
    unsigned pass=0;
    void shuffle(unsigned seed);
    int next(unsigned seed,WorldState state);
};
struct History {
    Choir choir{};
    int frame = -1;
    WorldState bits = 0;
    array<Actor, actors> pose{};
    array<int, clients> life{};
};
// The Undertide is a manifestation, never a member of the local patrol.
constexpr int tideSource=actors, choirSource=actors+1;
// Common motion bytes. A victim's outfit is present on the wire only
// during the short animation after a fatal catch.
struct HauntMotion {
    int choirAt = -9999, breachAt = -9999;
    Vec breach{};
    struct Gaze {
        int16_t bearing=0; // ten-thousandths of a radian from the original forward axis
        int8_t tilt=0;
        uint8_t attention=0;
        float yaw() const {return bearing*.0001f;}
        float rise() const {return tilt*.01f;}
    };
    Gaze voices{}, diver{};
    int16_t stance=0;
    // One frozen point for each jump. Only public animation state and
    // offsets from the launch site go on the wire. The host keeps the trail.
    int16_t aimX=0, aimZ=0;
    uint16_t leapAt=0, retreatAt=0, gait=0; // ticks from the original breach
    int8_t captive=-1;
    uint8_t stopped=0, pace=0;
    // A fatal catch vacates the actor slot immediately. The throat carries
    // only a costume and an animation clock, never a second live actor.
    uint8_t swallowAt=0, mealLook=0, mealFaction=0;
    CrossingPose crossing{};
};
struct Haunting : HauntMotion {
    wear::Outfit mealOutfit{};
    GearFit mealFit{};
    bool dressedMeal() const {return swallowAt && !mealFaction;}
    static constexpr int crossingTicks=111, runningTicks=106;
    static constexpr int commit=296, warning=48, takeoff=10, touch=40;
    static constexpr int bite=warning, draw=26, spit=104, flight=36;
    static constexpr int landing=bite+spit+flight, recover=35, reprieve=Tumble::recovery+76;
    static constexpr int memory=4*60, dive=160, cooldown=90*60, swallow=112;
    static constexpr int crossingOdds=100, biteDamage=40, rearm=15;
    static constexpr float reach=16.8f, lip=1.70f, width=.64f, depth=.52f, jawY=1.04f, body=.88f;
    Vec offset() const {return Vec{aimX*.01f,aimZ*.01f};}
    Vec direction() const {
        const auto d=offset();
        return d.len()>.05f ? d*(1/d.len()) : Vec{std::sin(stance*.0001f),std::cos(stance*.0001f)};
    }
    static float curve(float f) { f=clamp(f,0.f,1.f);return f*f*(3-2*f); }
    bool present(int age) const {return breachAt>=0 && age>=0 && (!retreatAt || age<retreatAt+dive);}
    bool available(int now) const {
        return breachAt<0 || (retreatAt && now-breachAt>=retreatAt+dive+cooldown);
    }
    float riftTime(int age) const {
        if (!retreatAt) return age*tick;
        // Open beneath the forefeet before the first hand plants. Keep
        // the rim solid until both trailing claws have let go.
        const float u=float(age-retreatAt);
        return 2.78f*curve(u/36.f)*(1-curve((u-125.f)/35.f));
    }
    int phase(int age) const {return leapAt ? age-leapAt : -1;}
    float airborne(int age) const {return clamp(float(phase(age)-takeoff)/(touch-takeoff),0.f,1.f);}
    Vec shell(int age) const {
        if (!leapAt) return breach;
        if (stopped) age=std::min(age,leapAt+takeoff+stopped-1);
        const float f=airborne(age);
        return breach+(offset()-direction()*lip)*f;
    }
    Vec jaws() const {return shell(leapAt+touch)+direction()*lip;}
    Vec rim(float angle,float scale=1) const {
        const Vec f=direction();
        return jaws()+f*(scale*depth*std::cos(angle))+Vec{f.z,-f.x}*(scale*width*std::sin(angle));
    }
    float contactScore(Vec point) const {
        const Vec f=direction(), d=point-jaws();
        const float along=(d.x*f.x+d.z*f.z)/depth, side=(d.x*f.z-d.z*f.x)/width;
        return along*along+side*side;
    }
    int heldTicks(int time) const {return phase(time-breachAt)-bite;}
    bool holds(int id) const {return id>=0 && id==captive;}
    int swallowing(int time) const {return swallowAt?phase(time-breachAt)-swallowAt:-1;}
    bool inMouth(int id,int time) const {return holds(id) && heldTicks(time)>=0 && heldTicks(time)<spit;}
    bool validLeap(int time) const {
        if (captive< -1 || captive>=actors || stopped>touch-takeoff || std::abs(int(stance))>31417) return false;
        const int age=time-breachAt;
        if(!crossing.valid(crossing.running?runningTicks:crossingTicks) || (crossing.phase &&
            (breachAt<0 || age<commit || leapAt || retreatAt)))return false;
        if (retreatAt && (breachAt<0 || retreatAt>age || retreatAt<commit || leapAt || pace))return false;
        if(!swallowAt && (mealFaction || mealLook))return false;
        if(dressedMeal()) {
            if((mealLook>>4)>=raiderCount || !mealFit.valid(mealLook) ||
               !mealOutfit.matches(mealLook&1))return false;
        } else if(mealFit.bits || !mealOutfit.empty())return false;
        if (!leapAt) return !aimX && !aimZ && captive<0 && !stopped && !swallowAt;
        const int t=phase(age);
        if(swallowAt && (captive>=0 || stopped || swallowAt<bite || swallowAt>=bite+spit ||
           t<swallowAt || t>=swallowAt+swallow || mealFaction>scavFaction || mealFaction==2))return false;
        return breachAt>=0 && leapAt>=commit && t>=0 && (swallowAt || t<=landing) && offset().len()<=reach+.01f &&
               (!stopped || (t>=takeoff+stopped && captive<0));
    }
    void resetLeap() {
        aimX=aimZ=0;leapAt=stopped=swallowAt=mealLook=mealFaction=0;mealFit={};
        mealOutfit={};captive=-1;
    }
    static Vec choir(const Room& room) {
        return {room.x,room.z - room.d*.5f + 3.42f};
    }
    static int voice(int age) {
        constexpr int order[] = {0,-2,1,-3,2,-1,3};
        return order[(std::max(0,age)/38)%7];
    }
    static Vec mouth(const Room& room,int voice) {
        Vec p=choir(room);
        return {p.x+.43f*voice,p.z+.31f};
    }
};
// No target identity, jump budget or remembered position is replicated.
struct TideHunt {
    Bot::Bound bound{};
    SightTrack track{};
    int quarry=-1, seen=0, scanAt=0, nextJump=0, pathAt=0, stranded=0;
    int jumps=0;
    bool visible=false;
    Vec last{};
    vector<Vec> path;
};
struct Beacon {
    Vec pos{};
    int until = 0;
    Item kind = None;
    float deck = 0;
    float floor(WorldState bits) const {return elevation(pos,bits)+deck;}
    bool confined(WorldState bits) const {return deck>0 || sheltered(pos,bits);}
    Ray to(const Actor &actor,WorldState bits,float rise) const {
        return {pos,actor.view(),floor(bits)+rise,actor.eye(bits)};
    }
};
struct RaidConditions {
    uint8_t watch=0;           // Exterior passage with a live alarm
    uint8_t breakers=0;        // One bit per remote service cabinet
    uint8_t onCall=0;          // A pick-up that happened to answer this raid
    uint8_t surge=1;           // One of the two heavily occupied sites
    int serviceUntil=0;
    uint8_t first=0;
    RaidTick sounded=0;
};
inline const auto &passages(WorldState bits) {
#ifdef DC_FULL_DISTRICTS
    return trial::layout(bits.district).crossings;
#else
    return bits.district==1 ? silt::crossings : crossings;
#endif
}
struct Cabinet {
    Vec centre, facing;
    Vec lens() const {return centre+facing*.282f;}
    Vec approach() const {return centre+facing*1.42f;}
};
#ifdef DC_FULL_DISTRICTS
inline auto cabinets=[]{
    std::array<std::array<Cabinet,2>,districtCount> sets{};
    for(int area:mapSize::rotation)for(int k:{0,1}){
        const auto &p=trial::layout(area).breakers[k];
        sets[area][k]={p.pos,p.facing};
    }
    return sets;
}();
inline void refreshCabinets(int area) {
    if (area < 0 || area >= districtCount) return;
    const auto &br = trial::layout(area).breakers;
    for (int k : {0, 1}) {
        if (k < int(br.size()))
            cabinets[area][k] = {br[k].pos, br[k].facing};
    }
}
#else
inline constexpr Cabinet cabinets[2][2]={
    {{{-41.5f,54},{0,1}},{{-57.8f,59},{0,-1}}},
    {{{68.55f,44},{-1,0}},{{56.12f,60},{-1,0}}}
};
#endif
inline int serviceExit(WorldState bits) { return bits.district==1 ? 1 : 3; }
int cacheWeight(Item k);
// One shared impact point and one clock for the streak, tear and arrival.
// The host sends only an active fall. A spectator can join partway through.
struct ParticleFall {
    static constexpr int impact=114, emerge=180, end=250;
    static_assert(end<=255);
    Vec site{};
    RaidTick began=0;
    uint8_t bearing=0;
    int age(int now) const { return now-began; }
    bool active(int now) const { return began>0 && age(now)>=0 && age(now)<end; }
    static bool onMap(Vec p, WorldState bits) {
        return inDistrict(p,-2,bits.district);
    }
};
// Authority-only. A vacancy belongs to a shift, never to a player or a kill count.
struct WatchReserve {
    array<int,watchPosts> lastLoss{};
    array<uint8_t,watchPosts> staffing{}; // opening roll sets the local ceiling for later waves
    int checkAt=0, patrols=0, sent=0;
    int musterAt=limit+1, arrived=0;
    std::bitset<firstVisitor> opening{}; // OFF the map until a screened post is clear
    int waveAt=limit+1, waves=0;
    int horrorAt=limit+1, horrorsSent=0, visitorLate=0;
    std::bitset<watchPosts> served{};
    // Each AI cross-faction loss reserves its own slot. Other waves may
    // use only unreserved slots, even if they fall due a tick earlier.
    array<RaidTick,operatorSlot> replacementAt{};
    int nextReplacement=limit+1, guardsReplaced=0, horrorsReplaced=0;
};
// Host-only perception and attack state. Aim and velocity are committed
// before contact. Replicas only need the actor pose, distance and phase.
struct BagWake {
    static constexpr int slot=operatorSlot+1, duration=84, odds=40;
    static constexpr uint8_t none=255;
    uint8_t site=none, opener=none;
    RaidTick began=0;
    int8_t dx=0,dz=0; // Freeze the floor mark as the carrier walks away.
    // A counter bag is picked up from its visible position. Mark the
    // floor at the Porter's feet. Older scenarios use bags on the floor
    // and centre the tear between bag and carrier.
    static constexpr float unit=.025f;
    static constexpr int extent=126;
    Vec center(const Site &s)const {
        return s.display()+Vec{float(dx),float(dz)}*(mapSize::full?unit:.5f*unit);
    }
    bool active()const{return site!=none;}
    bool claimed(int k)const{return active() && k==site;}
    // The boots clear the lip at tick 55. Keep the shaft open through
    // that beat, then pinch it shut before the first swing can connect.
    static constexpr int closing=61, sealed=106;
    float seal(int now) const {
        const float t=clamp((now-began-closing)/float(sealed-closing),0.f,1.f);
        return t*t*(3-2*t);
    }
    static bool triggers(unsigned seed,int district,int site) {
        // Isolate the ambush from supply rolls and bot update order.
        unsigned x=seed^((site+1)*0xf3b64127u)^((district+1)*0x59bd9a6du);
        x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;
        return x%odds==0;
    }
};
struct Encounter {
    int phase=0, until=0, attention=0, heard=-1000, hurt=-1000, nextCall=0;
    int quarry=-1, alarm=0, gunshot=-1000, turns=0, noise=-1;
    int streetlight=-1, checkLight=0, baskUntil=0; // Host-only Moth patrol.
    Vec mark{},start{},end{};
    bool close=false, cooled=false, obstructed=false;
    int8_t territory=-1; // Assigned district haunt, before selecting a perch.
    std::bitset<actors> struck{};
};
// A few seconds of ground samples, never an invisible player's position.
// This trail only exists on the authority. The client sees a scent gauge.
// Host-only. A hit stays at the cast point if the raider turns or moves.
struct RetchState {
    Vec point{};
    float deck=0;
    int impact=0;
    bool alternate=false;
};
struct ScentTrail {
    struct Mark {Vec pos;float height=0,power=0;int at=0;};
    std::array<Mark,10> marks{};
    std::array<int,8> delayed{};
    int inherited=0;
    float reservoir=0,power=0;
    int doseCount=0,nextMark=0,last=0;
    void queue(int now);
};
struct Game {
#if defined(DC_DISTRICT_TRIAL) || defined(DC_FULL_DISTRICTS)
    bool walking=false;
#else
    static constexpr bool walking=false;
#endif
    RaidConditions conditions{};
    Problem problem{};
    std::array<facility::Manifest,clients> outbound{};
    bool fail(Problem code) { problem = code; return false; }
    bool night = false;
    array<Beacon, 12> beacons{};
    Haunting haunt{};
    TideHunt tideHunt{};
    Choir choir{};
    ChoirHunt pursuit{};
    array<ThrowBody,2> thrown{};
    Invocation invocation{};
    Rite rite{};
    Exchange switchboard{};
    BagWake bags{};
    ParticleFall particle{};
    RaidTick nextParticle=limit+1;
    void particleFall();
    // Never replicate the bait contents while the Porter is carrying them.
    Loot bait{};
    void dropLuggage(int id);
    int luggageBody(int box) const;
    size_t lootCeiling() const {
        // Reserve space for bodies of the uniforms still due on duty.
        size_t slots=lootLimit-std::max(0,secondShift-relief.arrived)-relief.opening.count();
        if(choir.alive())--slots; // The Choir lives outside a[] but can also leave a body.
        for(int i=firstVisitor;i<firstScav;++i)
            if(a[i].hp>0 && a[i].visitor()==Visitor::Porter)slots-=carriedBags;
        return slots;
    }
    bool snareBag(int id,int site);
    array<Encounter,visitors> encounter{};
    void placeVisitors();
    Vec mothRoost(Vec territory,unsigned seed) const;
    bool placeVisitor(int slot,Visitor kind,Vec home,int caller=-1,bool screened=false);
    void tuneIn(int id,int take,Vec phone);
    void provoke(int id,int who,Vec point);
    void visitorTurn(int id);
    void visitorSound(int id,Call call,float volume=1);
    bool outage(Vec point) const;
    CallDeck callDeck{};
    array<int, clients> lastFoot{}, lastApproach{}, seepUntil{};
    // A continuous run through wet ground has just one chance to wake it.
    // Like the hunt's quarry, these counters stay on the host.
    struct Crossing {int count=0;bool spent=false;};
    array<Crossing,clients> wetRun{};
    array<array<uint16_t,7>,actors> variations{};
    struct PlantContact {
        float remaining=0;
        int next=0, last=0;
    };
    array<PlantContact,actors> leafContact{};
    void brushPlants(int id,const Actor &before);
    array<Bolt,boltCount> bolts{};
    // Overlapping bile pools share one rate of damage per victim.
    array<int,actors> bileDue{};
    int time = 0, round = 0, nextOrder = 1;
    WorldState bits = 0;
    std::mt19937 rng;
    unsigned raidSeed;
    array<Actor, actors> a{};
    array<Player, clients> p{};
    array<ScentTrail,clients> trails{};
    array<RetchState,clients> retches{};
    void beginDiet(int id);
    bool consumePart(int id,Item k);
    void digest(int id);
    void followScent(int id);
    void shedScent(int id);
    array<Report,clients> reports{};
    array<Profile, clients> user{};
    array<Pockets, clients> carried{};
    // Undiscovered objects travel with a grabbed bag, outside the visible
    // equipment and network snapshot. Never serialize their item records.
    struct Unsearched {
        struct Contents { Pockets branch; bool credit; };
        std::map<uint32_t,Contents> hidden;
        uint32_t serial=0;
        float weight() const;
        void conceal(Pockets &moving,int owner,bool credit);
        void restore(Pockets &moving,int owner);
        void unpack(Loadout &gear,Pockets &packs,int owner);
        bool reveal(Loadout &gear,Pockets &packs,uint32_t tag,int owner);
    };
    array<Unsearched,clients> unseen{};
    void searchCarried(int id);
    bool startCarried(int id,Command c);
    array<Input, clients> input{};
    array<uint32_t, clients> acknowledged{};
    array<int, clients> rewindTicks{};
    array<History, 12> history{};
    array<Bot, actors> bots{};
    array<Scavenger, scavCount> scavs{};
    int nextRival=0, arrivals=0, departures=0;
    WatchReserve relief{};
    array<float, Count> prices{};
    vector<Loot> loot;
    struct SearchView {
        int site=-1;
        uint32_t focus=0;
        Bag bag{};
        Pockets packs{};
    };
    array<SearchView,clients> views{};
    const Bag &visibleBag(int id) const;
    const Pockets &visiblePacks(int id) const;
    void updateSearch(int id);
    bool directSearch(int id,Command c);
    void closeSearch(int id);
    void stockChanged(int site,const Bag &before,int owner=-1);
    bool resolveSource(int id,Command &cmd) const;
    vector<Event> events;
    vector<Strike> effects;
    Glazing glazing{};
    bool shatter(const Strike &trail,bool melee=false);
    void fireTrail(const Strike &trail) {
        shatter(trail);
        effect(trail);
    }
    void effect(Strike s) {
        if (effects.size() >= 128) effects.erase(effects.begin(), effects.begin()+32);
        effects.push_back(s);
    }
    // The visual trace test can opt out of actors. NPCs only hit their selected rival.
    enum { AllTargets=-2, NoTarget=-1 };
    Flight sweep(int owner, Ray line, PulseProfile pulse, WorldState state,
                 int target=AllTargets, const History *rewind=nullptr) const;
    void trace(int owner, Ray ray, bool contact, WorldState state);
    void spill(int who, int source, const Actor &before, Zone zone, int firstDrop, bool lethal, FallImpulse impulse={});
    void npcAttack(int source, int victim, int amount, bool distant);
    vector<Order> orders;
    explicit Game(unsigned seed = 1986) : rng(seed),raidSeed(seed) {
        prices.fill(1);
        reset();
    }
    float roll() { return float(rng() % 100000) / 100000; }
    bool selectDistrict(int area);
    void reset();
    bool live() const {
        for (int i = 0; i < clients; i++)
            if (a[i].hp > 0)
                return true;
        return false;
    }
    int price(int k) const { return int(std::round(items[k].value * prices[k])); }
    int lotPrice(int k) const { return price(k)*stockLot(k); }
    int traderOffer(int buyer,int k,uint8_t loss=0,int quantity=1,const Kit &kit={}) const {
        if (!isItem(k) || !items[k].value || quantity<=0 || quantity>255 || loss>100) return 0;
        const int rate=purchaseRates(k).at(buyer);
        if (!rate) return 0;
        int credit=int(int64_t(price(k))*rate*(1000-9*loss)*quantity/100000);
        if (isFrame(k) && kit.frame==k) {
            for (Item part:kit.parts) if (part!=None) credit+=traderOffer(buyer,part);
            if (kit.charge) credit+=traderOffer(buyer,kit.ammo(),0,kit.recoverable());
        }
        return credit;
    }
    void emit(Sound kind, int id, Vec pos, float volume = 1, float mass = 0,
              bool hit = false, bool landing = false);
    void settle(int id, bool success,bool consumed=false);
    bool command(int id, Command c);
    bool workshopCommand(int id, const Command &c, bool preview=false);
    bool transfer(int id, Command c, bool preview = false);
    bool tableTransfer(int id, Command c, bool preview);
    bool transferStack(int id,Command c,bool preview,int pile);
    bool use(int id, int cell, int zone = 0);
    void appearance(int id);
    bool reachable(int id, int index) const;
    bool canSwitch(int id,int k) const;
    bool operate(int id,Action op,int k);
    void routes();
    void placePatrols();
#ifdef DC_FULL_DISTRICTS
    void placeDistrictTraffic();
#endif
#ifdef DC_FULL_DISTRICTS
    void refreshLiveDistrict();
#endif
    Item cacheRoll();
    uint8_t bonuses() const {
        return conditions.onCall | (conditions.serviceUntil>time ? 1<<serviceExit(bits) : 0);
    }
    bool lit(int id) const;
    void creditHorror(int id,HorrorKind kind);
    void rollRemains(Bag &bag,HorrorKind kind);
    void damage(int target, float amount, int source, Zone zone = Zone::Auto, Impact impact = Impact::Standard,
                Harm kind=Harm::Blow,HeadPart part=HeadPart::Crown,FallImpulse impulse={},float visitorScale=0,bool distantNpcPulse=false);
    void pulseDamage(int source,const Flight &hit,float power,Impact impact,Harm cause);
    void injure(int id,Zone zone,float amount,Harm cause,bool panic=false);
    void impactVoice(int id,Zone zone,float amount,bool broke);
    void landing(int id,float speed);
    void advanceWounds(int id);
    void walkNpc(int id,Vec delta);
    void crossCover(int id);
    void pulse(int id);
    void magazine(int id,Item frame,float duration,int amount);
    void handling(int id,Item frame,float before,float after,int count);
    void reloadNPCs();
    void openContainer(int id,int index);
    static constexpr float knockDecay=.84f;
    array<Vec,actors> knock{};
    void displace();
    void shotgunImpact(const Flight &hit,Vec direction,float power);
    void scatter(int id,Vec start,float y,float yaw,float pitch,const Kit &kit,
                 WorldState state,const History *rewind,bool &hit);
    bool beginMelee(int id);
    void advanceMelee(int id);
    void think(int id);
    bool sight(int id,int target) const;
    float exposure(int id,int target) const;
    float magnification(int id) const;
    void callWatch(int id,Vec point);
    bool watchDuty(int id);
    bool followPost(int id,Vec point);
    bool joinPost(int id);
    void musterWatch();
    void relieveWatch();
    void relieveHorrors();
    void replaceCasualty(int id,int attacker);
    void relieveCasualties();
    bool unseenEntry(Vec entry,bool firstWatch=false,bool raider=false) const;
    int raidEntry(int id) const;
    bool dutyRoute(Vec from,Vec to,vector<Vec> &path,bool avoidNests) const;
    bool postRoute(int id,Vec destination,bool avoidNests);
    float nestDistance(Vec at) const;
    bool helpCall(int id);
    void perceive(int id);
    float threatCost(int id,int other,float distance) const;
    bool huntingRaiders(int id) const;
    bool guarded(Vec point,float radius) const;
    void recoilFrom(int id,int other,Vec danger,int duration);
    void wildCalls();
    void warnPatrol(int id,Vec where,Sound sound,float volume);
    bool withdraw(int id);
    bool breakContact(int id);
    bool escapeHorror(int id);
    enum class Noise : uint8_t { Other, Step, Gear, Speech, Gunshot };
    void reportShot(int id,const Kit &kit);
    void hearShot(int id,Vec apparent,float distance,float strength);
    void watchFromCover(int id);
    bool coverReload(int id,int ticks);
    void coordinate(int id);
    bool assignSupport(int id,int partner,Vec point,bool confirmed);
    void relayOrder(int id);
    bool commandVoice(int id,Directive order);
    bool bark(int id,dialogue::Bark call);
    bool sighting(int id,int target);
    void fightVoice(int id,int target,bool hit);
    void disturb(int id,int who,Vec apparent,float reach,bool lure,Noise type);
    void hear(Vec pos,float range,int who,bool lure=false,Noise type=Noise::Other);
    // Speech is selected once on the authority. Its spatial mix belongs to each ear.
    std::shared_ptr<const dialogue::Library> cast;
    struct Chatter {
        int until=0, next=0, answer=0, request=0;
        int heardAt=-500, partner=-1, gruntAt=-500;
        unsigned reactions=0;
        Vec spokenAt{};
        dialogue::Cue lastCue=dialogue::Cue::Count;
        array<int,3> repeat{};
        array<uint16_t,dialogue::cues> played{};
        array<RaidTick,dialogue::cues> after{};
        int beat=0, lastSeen=-1;
        int replyAt=0, replyTo=-1, warning=-1, warnAt=-1000;
        int dispatchAt=0, helper=-1, fightAt=0;
        Directive pending=Directive::None;
        Noise stimulus=Noise::Other;
        array<RaidTick,int(dialogue::Bark::Count)> nextBark{};
    };
    array<Chatter,actors> chatter{};
    int speaker(int id) const;
    bool say(int id,int line,uint32_t key=0);
    bool speakCue(int id,dialogue::Cue cue,int beat=-1);
    bool deliver(int id,int line,const dialogue::Reading *clip,uint8_t swallowed=0,uint8_t command=0);
    bool exchange(int id,int beat);
    void catchUp(int id);
    void scream(int id,bool enclosed=true,bool terminal=false);
    void heardBy(int id,int who,Noise type,bool fresh);
    void conversation();
    void rummage(int id,float volume);
    bool investigate(int id);
    bool fireGuard(int id,int target,float power);
    float openingAccuracy(int target,float distance);
    void react(int id,Vec origin,bool hit);
    void flyby(int source,const Flight &shot);
    bool fight(int id);
    void hazards();
    void disturb(int id, int duration, bool stuck);
    void respond(int id, Vec where, int duration);
    bool hunt(int id);
    void perform(int id,const Actor &previous);
    void creatureCue(int id,int tone,float volume);
    bool breach(int id);
    void releaseBolt(int id);
    bool fieldItem(int id,Item item);
    Beacon placeBeacon(int id,Item kind,int steps,int life) const;
    bool smoke(const Ray &ray) const;
    bool smoke(Vec from,Vec to) const {
        return smoke({from,to,elevation(from,bits)+1.55f,elevation(to,bits)+1.55f});
    }
    bool exposureClear(const Actor &v) const {
        const auto mark=v.exposureMark();
        return visitorPath(v.pos,mark,bits) && !smoke(v.pos,mark);
    }
    void spawnScavs();
    void enterScav(int slot,Vec at,int lane=-1);
    void lateScavs();
    void scavenge(int id);
    void launch(int id,Vec direction,bool cantor);
    void advanceThrow(bool cantor);
    void clearMotion(int id);
    Actor impactPose(int id) const;
    bool held(int id) const {
        return haunt.holds(id) || choir.holds(id) || (id>=0 && id<actors && a[id].fall.active());
    }
    int uncover(int id,int site,int slot);
    bool invoke(const CurseRule &rule,int id);
    bool carries(int id,Item item) const;
    int station(int id) const;
    bool touch(int id,int site);
    void relic();
    void summon(int id,bool phone=false);
    bool recall(int id);
    void quietRelics(int id);
    bool canAnswer(int id,int k) const;
    bool answer(int id,int k);
    void phones();
    void connect(int id,int k,int take);
    void hangup(int k,bool complete);
    void updateChoir();
    void hurtChoir(int id,float amount);
    void releaseChoir();
    void horrors();
    bool openBreach(int id,bool cursed=false);
    void undertide(int elapsed);
    void undertideBite();
    bool devour(int id);
    void shiftDoor(int i, int source=-1, float volume=1.f);
    void slideDoors();
    Vec aperture(int station) const;
    Portal field(int station,int viewer) const;
    void passage(const array<Actor,actors> &before);
    void step();
};
} // namespace dc
