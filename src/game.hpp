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
#include "gear.hpp"
#include "health.hpp"

namespace dc {
constexpr float tick = 1.f / 60, pi = 3.14159265f;
constexpr int clients = 6, actors = 26, limit = 28800;
constexpr uint8_t scavFaction = 3;
constexpr uint8_t scavSearch = 0x40, listeningWalk = 0x80;
constexpr int scavCount = 4, firstScav = actors - scavCount;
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
};
struct Room : Vec {
    float w, d, h;
    const char *name;
};
struct Door : Vec {
    int room;
    Block shape() const { return {{x, z}, 3.2f, .26f, 2.9f}; }
};
struct Light : Vec {
    float y;
    int tint; // 0 blue, 1 rose, 2 mint, 3 amber
};
enum class Pool : uint8_t {
    Search, WeaponCase, WeaponCrate, Utility, Freight, Duffel, Service, Field, Vault,
    Medic, Cooler, Suitcase, Cash, Files, Tackle, Recorder, Locker, Reliquary, Produce, Drum, Pod, Body,
    Clinic, Works, Signal, Rations, Watch, Effects, Votive
};
struct Site : Vec {
    const char *name;
    // Vec is a walkable approach. The display point is baked from the
    // actual supporting district triangles, in absolute world metres.
    float sx = 0, sy = 0, sz = 0;
    int axis = 0;
    Pool pool = Pool::Search;
    bool loose() const { return pool>=Pool::Clinic; }
    bool weapon() const { return pool==Pool::WeaponCase || pool==Pool::WeaponCrate || pool==Pool::Pod; }
    Vec display() const { return loose() ? Vec{sx,sz} : Vec{x,z}; }
    bool shelf() const { return loose() && (x!=sx || z!=sz); }
    bool hidden() const { return std::strcmp(name,"Dead drop")==0; }
};
struct RouteSegment : Vec {
    float endX, endZ, r;
    int kind;
};
using Exit = Site;
#include "world.inc"
namespace silt {
#include "silt.inc"
}
constexpr int lootLimit = 159;
struct District {
    const char *name;
    const char *region;
    const std::vector<Block> &blocks, &trunks, &bushes;
    const std::vector<Room> &rooms;
    const std::vector<Door> &doors;
    const std::vector<Vec> &spawns;
    const std::vector<Exit> &exits;
    const std::vector<Light> &lamps;
    const std::vector<Site> &sites;
    const std::vector<RouteSegment> &paths;
};
inline const District districts[] = {
   {"Kestrel", "NORTH FLOODPLAIN", blocks, trunks, bushes, rooms, doors, spawns, exits, lamps, sites, pathSegments},
   {"Silt Marsh", "SOUTH REEDBEDS", silt::blocks, silt::trunks, silt::bushes, silt::rooms, silt::doors,
     silt::spawns, silt::exits, silt::lamps, silt::sites, silt::pathSegments}
};
constexpr int districtCount = int(std::size(districts));
// Carry the district with the doors, including through prediction and rewind. Two
// simultaneous games may use entirely different collision and acoustic geometry.
struct WorldState {
    uint16_t doors;
    uint8_t district, reserved = 0;
    constexpr WorldState(uint16_t mask = 0, uint8_t area = 0) : doors(mask), district(area) {}
    WorldState &operator^=(int mask) { doors ^= mask; return *this; }
    WorldState &operator|=(int mask) { doors |= mask; return *this; }
};
inline const District &world(WorldState bits) { return districts[bits.district == 1]; }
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
    return !bits.district && inside(p, canopy);
}
inline bool sheltered(Vec p, WorldState bits) {
    return underCanopy(p, bits) || shelterRoom(p, bits) >= 0;
}
#include "terrain.hpp"
enum Floor : uint8_t { Road, Metal, Waterway, Earth, Timber };
inline Floor ground(Vec p, WorldState bits = {}) {
    if (!bits.district && inside(p, apron)) return Road;
    if (room(p,bits) >= 0) return Metal;
    Floor hit = p.x > 30 && p.z > 0 ? Waterway : Earth;
    for(const auto &s:world(bits).paths){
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
inline bool open(WorldState bits, int d) {
    return (bits.doors & (1u << d)) != 0;
}
struct Index {
    struct Cell {
        vector<const Block *> solid, brush;
    };
    array<Cell, 24 * 24> cells;
    static int at(float x) { return clamp(int((x + 96) * .125f), 0, 23); }
    const Cell &get(Vec p) const { return cells[at(p.x) + 24 * at(p.z)]; }
    explicit Index(const District &d) {
        auto add = [&](const Block &b, bool bush) {
            for (int j = at(b.z - b.d / 2 - 1); j <= at(b.z + b.d / 2 + 1); j++)
                for (int i = at(b.x - b.w / 2 - 1); i <= at(b.x + b.w / 2 + 1); i++) {
                    auto &c = cells[i + 24 * j];
                    (bush ? c.brush : c.solid).push_back(&b);
                }
        };
        for (auto &b : d.blocks)
            add(b, false);
        for (auto &b : d.trunks)
            add(b, false);
        for (auto &b : d.bushes)
            add(b, true);
    }
};
inline const Index &spatial(WorldState bits) {
    static const Index indices[]{Index(districts[0]), Index(districts[1])};
    return indices[bits.district == 1];
}
inline bool blocked(Vec p, WorldState bits, float r = .36f) {
    if (std::max(std::abs(p.x), std::abs(p.z)) > 85.65f)
        return true;
    const auto &doors = world(bits).doors;
    for (auto b : spatial(bits).get(p).solid)
        if (!b->y && inside(p, *b, r))
            return true;
    for (int i = 0; i < int(doors.size()); i++)
        if (!open(bits, i) && inside(p, doors[i].shape(), r))
            return true;
    return false;
}
inline void move(Vec &v, Vec delta, WorldState bits) {
    if (!blocked({v.x + delta.x, v.z}, bits))
        v.x += delta.x;
    if (!blocked({v.x, v.z + delta.z}, bits))
        v.z += delta.z;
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
        if (std::min(a.x,b.x) > block.x + block.w*.5f || std::max(a.x,b.x) < block.x - block.w*.5f ||
            std::min(a.z,b.z) > block.z + block.d*.5f || std::max(a.z,b.z) < block.z - block.d*.5f)
            return false;
        block.y += elevation(block,bits);
        return intersect(block,lo,hi);
    }
    float loss(WorldState bits, bool sound = false) const {
        if (terrainHit(bits) < 1) return 1;
        const auto &d = world(bits);
        const auto &doors = d.doors;
        float lo, hi, total = 0;
        for (int i = 0; i < int(doors.size()); i++)
            if (!open(bits, i) && intersect(doors[i].shape(), lo, hi))
                return 1;
        for (auto &r : d.blocks)
            if (intersectWorld(r, bits, lo, hi)) {
                if (!r.sheet || sound)
                    return 1;
                total += (hi - lo) * std::hypot(dist(a, b), h - y) * 1.42f;
            }
        if (!sound)
            for (auto &r : d.trunks)
                if (intersectWorld(r, bits, lo, hi))
                    return 1;
        return std::min(1.f, total);
    }
};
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
    All,
    Drop,
    Use,
    Move,
    Select,
    Quick,
    Bind,
    Issue,
    Unload,
    Sort,
    Light,
    Sell,
    Buy,
    List,
    Cancel,
    Purchase, Accept, Deliver, Switchboard, Call, Pickup, ChooseRaider, Speak
};
struct Command {
    Action op;
    int k = 0, value = 0;
    Slot from{}, to{};
    uint8_t rotated = 0, quantity = 0;
    Item target = None; // Exact receiving frame for a direct fit, independent of the active slot.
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
    LastSound = Dialogue
};
struct Event {
    Vec pos;
    float volume;
    Sound kind;
    int8_t who;
    Floor floor;
    uint8_t mass, hit;
    uint8_t tone = 0, take = 0;
};
// A short performance cue and five bits of progress. Only visible motion
// crosses the wire. The noise source and the quarry stay server-side.
enum class Gesture : uint8_t { Rest, Listen, Challenge, Coil, Strike, Land, Ram, Forage };
constexpr uint8_t orienting=0x40, quarrySeen=0x80;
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
    Bleed wound = Bleed::None; // visible discharge only, health remains authoritative
    // A rival skin never changes a player's faction, loadout or hit tests.
    // The two high rival AI pose flags only apply to faction 3.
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
    float eye() const { return (pose == 2 ? .39f : pose == 1 ? 1.04f : creeping() ? 1.39f : 1.62f) + jump; }
    float eye(WorldState bits) const { return eye() + elevation(pos,bits); }
    Vec view() const { return pos + right(yaw) * lean; }
};
// Cosmetic effects are downstream of the authoritative simulation. A death
// can be reconstructed from an occupied or looted body after a late join.
enum class Fx : uint8_t { Flight, Surface, Contact, Blood, Fall };
struct Strike {
    Fx kind{};
    int8_t owner = -1;
    int16_t index = -1;
    int round = 0, frame = 0;
    unsigned seed = 0;
    Vec from{}, to{}, normal{};
    float y = 0, h = 0, ny = 0;
    Actor body{};
    bool valid() const;
};
inline Item policeVest(const Actor &a) {
    const int variant=(a.look>>4)&3;
    return variant==0 ? Weave : variant==2 ? Carapace : None;
}
inline uint8_t remains(const Actor &a) {
    const int variant=(a.look>>4)&3;
    return a.faction==2 ? 9+variant : 1+a.costume();
}
Zone region(const Actor &actor, Vec at, float y);
enum class Impact : uint8_t { Standard, Militia };
struct BodyPoint { Vec pos; float y; };
BodyPoint bodyPoint(const Actor &actor,Zone zone);
Zone bodyHit(const Actor &actor,const Ray &ray,WorldState state,float &nearest);
int armourSlot(Item body,Zone zone);
int protection(Item piece,int loss,bool lined,Impact impact);
float absorb(Item helmet,Item body,bool lined,array<uint8_t,2> &loss,Zone zone,Impact impact,float amount);
struct Player {
    Loadout gear{};
    array<float, 4> xp{};
    uint16_t searchUntil = 0;
    float food = 81, water = 86, stam = 100, vy = 0, walk = 0, cd = 0, reload = 0, progress = 0;
    Health health{};
    int recovered = 0;
    int kills = 0, opened = -1, spawn = -1, result = 0, completed = 0;
    uint8_t exits = 0, tired = 0, found = 0, calling = 0;
    uint8_t torch = 0, vision = 0;
    uint16_t venom = 0, slick = 0;
    const Kit &kit() const { return gear.arms[gear.active]; }
    int energy() const { return kit().charge; }
    int reserve() const { return gear.count(ammoFor(kit().frame)); }
    float load() const { return gear.weight(); }
    float maxStam() const { return 100 + xp[0] / 50; }
};
inline float loud(const Player &p, const Actor &a) {
    return std::min(1.7f, (.36f + a.speed * .13f) *
                              (a.pose == 2   ? .42f
                               : a.pose == 1 ? .67f
                                             : 1) *
                              (.7f + p.load() / 34));
}
inline void movement(Actor &a, Player &p, const Input &i, WorldState bits) {
    a.yaw = i.yaw;
    const float mag = std::hypot(float(i.x), float(i.z)), mass = p.load();
    bool run = !p.health.legs() && i.sprint && !a.pose && !i.ads && p.stam > 0 && !p.tired && mag > 0;
    float speed = (run           ? 6.4f
                   : a.pose == 2 ? 1.18f
                   : a.pose == 1 ? 2.15f
                                 : 3.85f) *
                  (1 + p.xp[1] / 24000) * std::max(.67f, 1 - (mass - 5) * .008f) * (i.ads ? .64f : 1);
    speed *= (1 - p.health.legs() * .2f) * (p.slick ? .62f : 1.f);
    Vec before = a.pos;
    Vec step = (front(a.yaw) * i.z + right(a.yaw) * i.x) * (speed * tick / std::max(1.f, mag));
    const float base = elevation(before, bits);
    if (mag > 0 && a.jump == 0) {
        const float grade = (elevation(before + step, bits) - base) / std::max(.001f, step.len());
        // The simulation, local prediction and replay all use the same grade.
        step = step * (1.f / (std::sqrt(1.f + grade*grade) + .39f * std::max(0.f, grade)));
    }
    move(a.pos, step, bits);
    float rise = elevation(a.pos, bits) - base;
    float travel = std::hypot(dist(before, a.pos), rise);
    a.speed = travel / tick;
    p.walk += travel;
    a.lean = .29f * i.lean;
    if (blocked(a.view(), bits, .12f))
        a.lean = 0;
    if (a.jump > 0 || p.vy > 0) {
        p.vy -= 13 * tick;
        a.jump = std::max(0.f, a.jump + p.vy * tick - rise);
    }
    a.rememberMotion(before,p.vy);
    p.stam = clamp(p.stam + tick * (run && travel > 0                ? -13 - mass * .28f
                                    : a.jump                         ? 0
                                    : std::min(p.food, p.water) < 20 ? 4
                                                                     : 12),
                   0.f, p.maxStam());
    if (p.stam < 1)
        p.tired = 1;
    if (p.stam > 22)
        p.tired = 0;
    if (run)
        p.xp[0] = std::min(600.f, p.xp[0] + travel);
    p.xp[1] = std::min(1680.f, p.xp[1] + travel);
}
struct Find {
    Item item=None;
    uint8_t units=0;
};
struct Loot {
    Vec pos;
    uint8_t type = 0;
    Bag bag{};
    uint8_t outfit = 0;
    Pockets packs{};
    // Only the host retains discoveries. A replica receives a filtered grid.
    array<std::bitset<storeSize>,clients> known{};
    std::bitset<storeSize> deposited{};
    // Opening leaves a physical trace for this raid, even when the search
    // is interrupted or someone later puts something back.
    bool searched = false;
    bool unopenedStock = false;
    bool stocked() const { return unopenedStock || bag.slots()>0; }
    // Only a nearby loose site's outward appearance crosses the wire.
    // On the host the bag is authoritative, including partial transfers.
    Find shown{};
    Find find() const {
        if (unopenedStock) return shown;
        for (int i=0;i<Count;i++) if (bag[i]) return {Item(i),uint8_t(bag[i])};
        return {};
    }
};
bool isSurfaceItem(Item k);
Find rollFind(uint32_t seed,WorldState bits,int index,int surge);
void stockContainer(Loot &box,uint32_t seed,WorldState bits,int index,int surge);
// Hostile art and remains share the high two variant bits.
enum Hollow : uint8_t { Rasp, Venin, Halo, Canker };
constexpr int tellTicks[] = {39,51,72,63};
struct Cadence { float stride, roam, listen, chase; };
inline constexpr Cadence gaitTable[]={{1.78f,1.86f,3.38f,6.28f}, {1.67f,1.69f,3.12f,5.53f},
                                      {1.89f,1.78f,3.25f,5.89f}, {1.61f,1.41f,2.70f,4.81f}};
inline Hollow hollow(const Actor &a) { return Hollow((a.look>>4)&3); }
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
    float height(float frame) const {
        float t=fraction(frame);
        return y+(h-y)*t+(kind==Canker ? 6.4f : kind==Venin ? 1.15f : 0.f)*t*(1-t);
    }
};
inline constexpr int boltCount=16;
struct Bot {
    Vec home{}, goal{};
    float cd = 0, walk = 0;
    int target = -1;
    bool alert = false, investigating = false;
    int listenAt = 0, pauseUntil = 0;
    float stepDistance = 0;
    Vec waypoint{};
    int until = 0, answerAt = 0, interval = 0, answered = 0;
    // These are only updated by evidence. A hidden player's live coordinates
    // are never used as an AI destination.
    int suspect=-1, seen=-10000, heard=-10000, searchUntil=0, committed=0;
    float recognition=0;
    int dazed=0, trapped=0, rattled=0, distracted=0;
    int release=0, rushing=0, door=-1, doorAt=0, shots=0;
    int noticed=-1000, challenge=-1000, spent=-1000, land=-1000, forage=-1000;
    float gait=0, sightHeight=0;
    Vec aim{};
    float aimHeight=0;
    int post=-1, dwell=0, assistAt=0;
    Vec station{}, patrol{};
    float watchYaw=0;
    bool sentry=false, returning=false;
    array<uint8_t,2> wornLoss{};
    // A sighting starts a short pursuit. Hearing a random noise cannot.
    int pursuitUntil=0, clashUntil=0, evadeUntil=0, evadeAt=0, fearing=-1;
    Vec danger{}, retreat{};
    int nextCall=0, lastCall=-1000;
    uint8_t listeners=0;
};
// Server-only inventory and movement plans. Actor already carries the visible state.
struct Scavenger {
    Loadout gear;
    Pockets packed;
    vector<Vec> path;
    std::bitset<lootLimit> visited{};
    int site = -1, exit = -1, taken = 0, waitUntil = 0, listenUntil = 0;
    bool escaped = false;
};
struct Order {
    int id = 0, seller = 0, price = 0;
    Item item = None;
    uint8_t loss = 0, quantity = 1;
    Kit kit{};
};
struct History {
    int frame = -1;
    WorldState bits = 0;
    array<Actor, actors> pose{};
    array<int, clients> life{};
};
struct Haunting {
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
    int16_t stance=0, reserved=0;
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
struct Beacon {
    Vec pos{};
    int until = 0;
    Item kind = None;
};
struct RaidConditions {
    uint8_t watch=0;           // Exterior passage with a live alarm
    uint8_t breakers=0;        // One bit per remote service cabinet
    uint8_t onCall=0;          // A pick-up that happened to answer this raid
    uint8_t surge=1;           // One of the two heavily occupied sites
    int serviceUntil=0;
    uint8_t first=0;
    uint16_t sounded=0;
};
inline const auto &passages(WorldState bits) { return bits.district==1 ? silt::crossings : crossings; }
struct Cabinet {
    Vec centre, facing;
    Vec lens() const {return centre+facing*.282f;}
    Vec approach() const {return centre+facing*1.42f;}
};
inline constexpr Cabinet cabinets[2][2]={
    {{{-41.5f,54},{0,1}},{{-57.8f,59},{0,-1}}},
    {{{68.55f,44},{-1,0}},{{56.12f,60},{-1,0}}}
};
inline int serviceExit(WorldState bits) { return bits.district ? 1 : 3; }
int cacheWeight(Item k);
struct Game {
    RaidConditions conditions{};
    Problem problem{};
    bool fail(Problem code) { problem = code; return false; }
    bool night = false;
    array<Beacon, 12> beacons{};
    Haunting haunt{};
    array<int, clients> lastFoot{}, lastApproach{}, seepUntil{};
    array<array<uint16_t,4>,actors> variations{};
    array<Bolt,boltCount> bolts{};
    int time = 0, round = 0, nextOrder = 1;
    WorldState bits = 0;
    std::mt19937 rng;
    unsigned raidSeed;
    array<Actor, actors> a{};
    array<Player, clients> p{};
    array<Profile, clients> user{};
    array<Pockets, clients> carried{};
    array<Input, clients> input{};
    array<uint32_t, clients> acknowledged{};
    array<int, clients> rewindTicks{};
    array<History, 12> history{};
    array<Bot, actors> bots{};
    array<Scavenger, scavCount> scavs{};
    array<float, Count> prices{};
    vector<Loot> loot;
    struct SearchView {
        int site=-1;
        Bag bag{};
        Pockets packs{};
    };
    array<SearchView,clients> views{};
    const Bag &visibleBag(int id) const;
    const Pockets &visiblePacks(int id) const;
    void updateSearch(int id);
    void closeSearch(int id);
    void stockChanged(int site,const Bag &before,int owner=-1);
    bool resolveSource(int id,Command &cmd) const;
    vector<Event> events;
    vector<Strike> effects;
    void effect(Strike s) {
        if (effects.size() >= 128) effects.erase(effects.begin(), effects.begin()+32);
        effects.push_back(s);
    }
    void trace(int owner, Ray ray, bool contact, WorldState state);
    void spill(int who, int source, const Actor &before, Zone zone, int firstDrop, bool lethal);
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
    int resale(int k,uint8_t loss=0,int quantity=1,const Kit &kit={}) const {
        int credit=int(price(k)*.64f*(1-.009f*loss)*quantity);
        if (isFrame(k) && kit.frame==k) {
            for (Item part:kit.parts) if (part!=None) credit+=resale(part);
            if (kit.charge) credit+=resale(ammoFor(k),0,kit.charge);
        }
        return isAmmo(k) && quantity>0 ? std::max(credit,1) : credit;
    }
    void emit(Sound kind, int id, Vec pos, float volume = 1, float mass = 0,
              bool hit = false, bool landing = false);
    void settle(int id, bool success);
    bool command(int id, Command c);
    bool transfer(int id, Command c, bool preview = false);
    bool transferStack(int id,Command c,bool preview,int pile);
    bool use(int id, int cell, int zone = 0);
    void appearance(int id);
    bool reachable(int id, int index) const;
    bool canSwitch(int id,int k) const;
    bool operate(int id,Action op,int k);
    void routes();
    void placePatrols();
    Item cacheRoll();
    uint8_t bonuses() const {
        return conditions.onCall | (conditions.serviceUntil>time ? 1<<serviceExit(bits) : 0);
    }
    bool lit(int id) const;
    void damage(int target, float amount, int source, Zone zone = Zone::Auto, Impact impact = Impact::Standard);
    void pulse(int id);
    void think(int id);
    bool sight(int id,int target) const;
    void perceive(int id);
    bool huntingRaiders(int id) const;
    bool clash(int id,int other) const;
    bool guarded(Vec point,float radius) const;
    void recoilFrom(int id,int other,Vec danger,int duration);
    void wildCalls();
    void warnPatrol(int id,Vec where,Sound sound,float volume);
    bool withdraw(int id);
    enum class Noise : uint8_t { Other, Step, Gear, Speech };
    void hear(Vec pos,float range,int who,bool lure=false,Noise type=Noise::Other);
    // Speech is selected once on the authority. Its spatial mix belongs to each ear.
    struct Chatter {
        int until=0, next=0, answer=0, request=0, bootTick=-500, boot=-1;
        int heardAt=-500, partner=-1;
        array<int,3> repeat{};
    };
    array<Chatter,actors> chatter{};
    int speaker(int id) const;
    bool say(int id,int line);
    void heardBy(int id,int who,Noise type,bool fresh);
    void conversation();
    void rummage(int id,float volume);
    bool investigate(int id);
    bool fireGuard(int id,int target,float power);
    void hazards();
    void disturb(int id, int duration, bool stuck);
    void respond(int id, Vec where, int duration);
    bool hunt(int id);
    void perform(int id,const Actor &previous);
    void creatureCue(int id,int tone,float volume);
    bool breach(int id);
    void releaseBolt(int id);
    bool fieldItem(int id,Item item);
    bool smoke(Vec from,Vec to) const;
    void spawnScavs();
    void scavenge(int id);
    Vec detour(Vec from, Vec goal) const;
    void horrors();
    void step();
};
} // namespace dc
