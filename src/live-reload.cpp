#include "game.hpp"
#include "studio-bundle.hpp"
#include "navigation.hpp"
#include "acoustic-space.hpp"
#include "puddles.hpp"
#include <cstdio>
#include <cstring>
#include <deque>
#include <fstream>
#include <vector>

namespace dc {
#ifdef DC_FULL_DISTRICTS
namespace {

struct BinReader {
    const uint8_t *data = nullptr;
    size_t size = 0;
    size_t pos = 0;
    bool ok = true;

    bool need(size_t n) {
        if (!ok || pos + n > size) {
            ok = false;
            return false;
        }
        return true;
    }
    template <class T>
    T read() {
        T v{};
        if (need(sizeof(T))) {
            std::memcpy(&v, data + pos, sizeof(T));
            pos += sizeof(T);
        }
        return v;
    }
    uint32_t u32() { return read<uint32_t>(); }
    int32_t i32() { return read<int32_t>(); }
    uint8_t u8() { return read<uint8_t>(); }
    float f32() { return read<float>(); }
    Vec vec2() {
        float x = f32(), z = f32();
        return {x, z};
    }
    void skip(size_t n) {
        if (need(n)) pos += n;
    }
};

// Keep string storage alive across the lifetime of the loaded live district so
// every `const char*` inside `trial::Layout` points to stable NUL-terminated memory.
std::array<std::vector<std::string>, districtCount> liveStrings;

const char *resolveStr(const std::vector<std::string> &pool, uint32_t idx) {
    return idx < pool.size() ? pool[idx].c_str() : "";
}

Vec findNearestClear(Vec target, WorldState bits, float maxRad = 14.f) {
    if (!blocked(target, bits, .42f)) return target;
    constexpr float step = .45f;
    const int rings = int(maxRad / step);
    for (int r = 1; r <= rings; ++r) {
        const float rad = r * step;
        const int steps = std::max(12, r * 12);
        for (int k = 0; k < steps; ++k) {
            const float ang = k * (2.f * pi / steps);
            Vec cand{target.x + std::cos(ang) * rad, target.z + std::sin(ang) * rad};
            if (!blocked(cand, bits, .42f)) return cand;
        }
    }
    const auto &sp = world(bits).spawns;
    return sp.empty() ? Vec{0, 0} : sp.front();
}

} // namespace

namespace trial {

bool loadLiveLayout(int area, const string &path) {
    return loadLiveLayout(area,studio::readLayout(path));
}

bool loadLiveLayout(int area, const vector<uint8_t> &buf) {
    if (area < 0 || area >= districtCount || buf.size()<16) return false;
    BinReader rd{buf.data(), buf.size(), 0, true};
    char magic[4]{};
    for (char &ch : magic) ch = char(rd.u8());
    const uint32_t version = rd.u32();
    if (!rd.ok || std::memcmp(magic, "DCLY", 4) != 0 || (version < 1 || version > 5)) return false;

    // 1. Heightfield (513 x 513 int16)
    constexpr size_t heightCount = size_t(terrain::side) * size_t(terrain::side);
    std::vector<int16_t> heights(heightCount);
    if (!rd.need(heightCount * sizeof(int16_t))) return false;
    std::memcpy(heights.data(), rd.data + rd.pos, heightCount * sizeof(int16_t));
    rd.pos += heightCount * sizeof(int16_t);

    // 2. String table
    const uint32_t strCount = rd.u32();
    if (!rd.ok || strCount > 200000) return false;
    std::vector<std::string> strings;
    strings.reserve(strCount);
    for (uint32_t i = 0; i < strCount && rd.ok; ++i) {
        const uint32_t slen = rd.u32();
        if (!rd.need(slen)) return false;
        strings.emplace_back(reinterpret_cast<const char *>(rd.data + rd.pos), slen);
        rd.pos += slen;
    }

    auto readBlocks = [&](vector<Block> &dst) {
        const uint32_t n = rd.u32();
        // Oblique walls and plant use several thin collision slices.
        // Bound the allocation by both the pack size and a hard budget.
        if (!rd.ok || n>512000 || !rd.need(size_t(n)*28)) { rd.ok=false;return; }
        dst.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            float x = rd.f32(), z = rd.f32(), w = rd.f32(), d = rd.f32(), h = rd.f32(), y = rd.f32();
            int32_t sheet = rd.i32();
            dst[i] = {{x, z}, w, d, h, y, sheet};
        }
    };
    auto readVec2s = [&](vector<Vec> &dst) {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 200000) { rd.ok = false; return; }
        dst.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) dst[i] = rd.vec2();
    };
    auto readEdges = [&](vector<Edge> &dst) {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 200000) { rd.ok = false; return; }
        dst.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) dst[i] = {rd.vec2(), rd.vec2()};
    };
    auto readFixtures = [&](vector<Fixture> &dst) {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 20000) { rd.ok = false; return; }
        dst.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            Vec p = rd.vec2(), f = rd.vec2();
            float h = rd.f32();
            dst[i] = {p, f, h};
        }
    };

    Layout tmp;
    readBlocks(tmp.blocks);
    readBlocks(tmp.trunks);
    readBlocks(tmp.bushes);

    {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 50000) return false;
        tmp.cover.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            float x = rd.f32(), z = rd.f32(), w = rd.f32(), d = rd.f32(), s = rd.f32(), c = rd.f32();
            tmp.cover[i] = {{x, z}, w, d, s, c};
        }
    }
    readVec2s(tmp.aisles);

    std::vector<uint32_t> roomNameIdx, exitNameIdx, siteNameIdx;
    std::vector<std::pair<uint32_t, uint32_t>> camStrIdx, viewStrIdx;

    {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 4096) return false;
        tmp.rooms.resize(n);
        roomNameIdx.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            float x = rd.f32(), z = rd.f32(), w = rd.f32(), d = rd.f32(), h = rd.f32();
            roomNameIdx[i] = rd.u32();
            tmp.rooms[i] = {{x, z}, w, d, h, ""};
        }
    }
    {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 4096) return false;
        tmp.doors.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            float x = rd.f32(), z = rd.f32();
            int32_t room = rd.i32();
            bool cross = rd.u8() != 0;
            rd.skip(3);
            float width = rd.f32();
            tmp.doors[i] = {{x, z}, room, cross, width};
        }
    }

    readVec2s(tmp.spawns);
    readVec2s(tmp.approaches);
    readVec2s(tmp.homes);
    readVec2s(tmp.nests);
    readVec2s(tmp.rivals);
    readVec2s(tmp.visits);
    readEdges(tmp.watches);

    {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 256) return false;
        tmp.exits.resize(n);
        exitNameIdx.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            float x = rd.f32(), z = rd.f32(), lx = rd.f32(), ly = rd.f32(), lz = rd.f32();
            exitNameIdx[i] = rd.u32();
            tmp.exits[i] = {{x, z}, lx, ly, lz, ""};
        }
    }
    {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 50000) return false;
        tmp.lamps.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            float x = rd.f32(), z = rd.f32(), y = rd.f32();
            int32_t tint = rd.i32();
            tmp.lamps[i] = {{x, z}, y, tint};
        }
    }
    {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > size_t(siteLimit)) return false;
        tmp.sites.resize(n);
        siteNameIdx.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            float ax = rd.f32(), az = rd.f32();
            siteNameIdx[i] = rd.u32();
            float sx = rd.f32(), sy = rd.f32(), sz = rd.f32();
            int32_t axis = rd.i32();
            Pool pool = Pool(rd.u8());
            if (pool>Pool::LooseAmmo) return false;
            const int level=rd.u8();
            if(version==4 && (level>1 || (level && pool!=Pool::Medic)))return false;
            if(version>=5 && (level>31 || (level && !(pool==Pool::Medic || pool==Pool::Cash ||
                pool==Pool::Service || pool==Pool::Files || pool==Pool::Recorder || pool==Pool::Utility || pool==Pool::Tackle ||
                pool==Pool::AmmoBox || pool==Pool::LooseAmmo || (pool>=Pool::Clinic && pool<=Pool::Votive)))))
                return false;
            const int rack=rd.u8();
            rd.skip(1);
            if(rack>3)return false;
            int32_t first = rd.i32(), verts = rd.i32();
            tmp.sites[i] = {{ax, az}, "", sx, sy, sz, axis, pool, first, verts, version>=4?level:0, rack};
        }
    }
    {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 200000) return false;
        tmp.pathSegments.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            float x = rd.f32(), z = rd.f32(), ex = rd.f32(), ez = rd.f32(), r = rd.f32();
            int32_t kind = rd.i32();
            tmp.pathSegments[i] = {{x, z}, ex, ez, r, kind};
        }
    }
    for (int i = 0; i < 6; ++i) tmp.crossings[i] = rd.vec2();
    for (int i = 0; i < 6; ++i) tmp.crossingWidths[i] = rd.f32();
    for (int i = 0; i < 12; ++i) tmp.crossingPosts[i] = rd.vec2();

    {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 1024) return false;
        tmp.cameras.resize(n);
        camStrIdx.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            Vec st = rd.vec2(), ins = rd.vec2();
            float hdg = rd.f32(), fac = rd.f32();
            uint32_t pi = rd.u32(), ri = rd.u32();
            camStrIdx[i] = {pi, ri};
            tmp.cameras[i] = {st, ins, hdg, fac, "", ""};
        }
    }
    {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 1024) return false;
        tmp.views.resize(n);
        viewStrIdx.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            Vec p = rd.vec2();
            float yaw = rd.f32(), pitch = rd.f32();
            uint32_t ti = rd.u32(), ni = rd.u32();
            viewStrIdx[i] = {ti, ni};
            tmp.views[i] = {p, yaw, pitch, "", ""};
        }
    }

    readEdges(tmp.perimeter);
    readEdges(tmp.routes);

    {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 50000) return false;
        tmp.thresholds.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            Vec at = rd.vec2(), out = rd.vec2();
            float w = rd.f32();
            int32_t gate = rd.i32();
            tmp.thresholds[i] = {at, out, w, gate};
        }
    }
    {
        const uint32_t n = rd.u32();
        if (!rd.ok || n > 50000) return false;
        tmp.interiors.resize(n);
        for (uint32_t i = 0; i < n && rd.ok; ++i) {
            int32_t first = rd.i32(), doors = rd.i32(), job = rd.i32(), jobs = rd.i32();
            Vec c = rd.vec2();
            float w = rd.f32(), d = rd.f32(), s = rd.f32(), cs = rd.f32(), ceil = rd.f32();
            auto &room=tmp.interiors[i];
            room = {first, doors, job, jobs, c, w, d, s, cs, ceil};
            if(version>=3) {
                uint32_t count=rd.u32();
                if(!rd.ok || count>8192 || !rd.need(count*16))return false;
                room.slabs.resize(count);
                for(auto &cell:room.slabs) {
                    cell={rd.vec2(),rd.f32(),rd.f32()};
                    if(!std::isfinite(cell.centre.x) || !std::isfinite(cell.centre.z)
                       || !(cell.w>0 && cell.w<=w && cell.d>0 && cell.d<=d))return false;
                }
            }
        }
    }
    readVec2s(tmp.workplaces);
    readFixtures(tmp.phones);
    readFixtures(tmp.mounts);
    readFixtures(tmp.pilots);
    readFixtures(tmp.breakers);
    readFixtures(tmp.lifts);
    readFixtures(tmp.receivers);
    if (version >= 2) {
        const auto n = rd.u32();
        if (!rd.ok || n > 50000) return false;
        tmp.sources.resize(n);
        for (auto &s : tmp.sources) {
            s.pos = rd.vec2();
            s.height = rd.f32();
            s.kind = rd.u8();
            s.seed = rd.u8();
            if (!rd.ok || s.kind > trial::trafficSignal || !std::isfinite(s.pos.x) ||
                !std::isfinite(s.pos.z) || !std::isfinite(s.height)) return false;
        }
    }

    if (version >= 4) {
        const auto n = rd.u32();
        if (!rd.ok || n > 8192) return false;
        tmp.stairs.resize(n);
        for(auto &s:tmp.stairs) {
            s.at=rd.vec2();
            s.axis=rd.vec2();
            s.base=rd.f32();
            s.storey=rd.f32();
            s.levels=rd.i32();
            if(!rd.ok || !(std::abs(s.at.x)<=512 && std::abs(s.at.z)<=512 &&
                std::abs(s.axis.len()-1.f)<.001f && std::abs(s.base)<64.f &&
                s.storey>=2.f && s.storey<=12.f && s.levels>=2 && s.levels<=32))return false;
        }
    }

    if(version>=4 && rd.ok && rd.size-rd.pos>=4 && !std::memcmp(rd.data+rd.pos,"STEP",4)) {
        rd.skip(4);
        const auto count=rd.u32();
        if(!rd.ok || count>tmp.stairs.size())return false;
        auto straight=[](Vec a,Vec b){
            return std::abs(a.x)<=32 && std::abs(a.z)<=32 &&
                   std::abs(b.x)<=32 && std::abs(b.z)<=32 &&
                   ((a.x==b.x)!=(a.z==b.z)) && dist(a,b)>=.05f;
        };
        for(unsigned i=0;i<count;++i) {
            const auto index=rd.u32();
            if(!rd.ok || index>=tmp.stairs.size())return false;
            auto &s=tmp.stairs[index];
            s.landing=rd.f32();
            const auto n=rd.u32();
            if(!rd.ok || !s.runs.empty() || n<1 || n>16 ||
               !(s.landing>=1.f && s.landing<=6.f))return false;
            s.runs.resize(n);
            bool arrival=false;
            for(auto &r:s.runs) {
                r.a=rd.vec2();
                r.b=rd.vec2();
                r.span=rd.f32();
                r.lo=rd.f32();
                r.hi=rd.f32();
                if(!rd.ok || !straight(r.a,r.b) || !(r.span>=1 && r.span<=10 &&
                   r.lo>=0 && r.lo<=r.hi && r.hi<=1 && r.lo<1 && r.hi>0))return false;
                arrival|=r.hi==1;
            }
            const auto g=rd.u32();
            if(!rd.ok || g<2 || g>64 || s.runs[0].lo!=0 || !arrival)return false;
            s.guards.resize(g);
            for(auto &e:s.guards) {
                e.a=rd.vec2();
                e.b=rd.vec2();
                e.gate=rd.u8();
                if(!rd.ok || e.gate>2 || !straight(e.a,e.b))return false;
            }
        }
    }

    if(version>=5)for(const auto &site:tmp.sites) {
        if(!site.level) continue;
        if(std::none_of(tmp.stairs.begin(),tmp.stairs.end(),[&](const auto &stair){
            return site.level<stair.levels && std::abs(stair.height(site.level)-site.standY())<.015f;
        }))return false;
    }

    // The optional road fixture index follows v4 stairs. Legacy bundles
    // have no index. Never interpret an arbitrary light as a streetlight.
    if (version>=4 && rd.ok && rd.size-rd.pos>=4 && !std::memcmp(rd.data+rd.pos,"SLMP",4)) {
        rd.skip(4);
        const auto count=rd.u32();
        if(!rd.ok || count>tmp.lamps.size() || !rd.need(count*4))return false;
        tmp.streetlights.resize(count);
        for(auto &i:tmp.streetlights) {
            i=rd.u32();
            if(i>=tmp.lamps.size())return false;
        }
    }
    if (version>=4 && rd.ok && rd.size-rd.pos>=4 && !std::memcmp(rd.data+rd.pos,"BEAM",4)) {
        rd.skip(4);
        const auto count=rd.u32();
        if(!rd.ok || count!=tmp.streetlights.size() || !rd.need(count*9))return false;
        tmp.beams.resize(count);
        for(auto &b:tmp.beams) {
            b.direction=rd.vec2();
            const auto kind=rd.u8();
            if(!(std::abs(b.direction.len()-1.f)<.002f) || kind>1)return false;
            b.yard=kind==1;
        }
    }
    // Floor finishes are optional in v4. Validate the entire extension
    // before swapping a running Studio preview to its new layout.
    if (version>=4 && rd.ok && rd.size-rd.pos>=4 && !std::memcmp(rd.data+rd.pos,"FLRS",4)) {
        rd.skip(4);
        if (rd.u32()!=tmp.stairs.size()) return false;
        for(auto &stair:tmp.stairs) {
            stair.tread=rd.u8();
            if(stair.tread!=3 && stair.tread!=57 && stair.tread!=55)return false;
        }
        if(rd.u32()!=tmp.interiors.size())return false;
        for(auto &room:tmp.interiors) {
            room.columns=rd.u32();
            const auto count=rd.u32();
            if(!room.columns || !count || count>65536 || count%room.columns ||
               !rd.need(count))return false;
            room.finishes.resize(count);
            for(auto &id:room.finishes)id=rd.u8();
            if(version>=5) {
                room.story=rd.f32();
                const auto n=rd.u32();
                if(!(room.story>=2 && room.story<=12) || n>count*30 || n%count || !rd.need(n))return false;
                room.upper.resize(n);
                for(auto &id:room.upper)id=rd.u8();
            }
        }
    }
    if(version>=5) {
        if(!rd.need(8) || std::memcmp(rd.data+rd.pos,"PANE",4))return false;
        rd.skip(4);
        const auto count=rd.u32();
        if(count>Glazing::capacity || !rd.need(count*28))return false;
        tmp.panes.resize(count);
        for(auto &p:tmp.panes) {
            p={rd.vec2(),rd.vec2(),rd.f32(),rd.f32(),rd.f32()};
            if(!(std::abs(p.pos.x)<=mapSize::half && std::abs(p.pos.z)<=mapSize::half &&
                std::abs(p.normal.len()-1)<.002f && std::abs(p.sill)<64 &&
                p.width>.24f && p.width<3 && p.height>.24f && p.height<=4))return false;
        }
        if(rd.pos!=rd.size)return false;
    }
    // Sanity check essential arrays before touching live district memory!
    if (!rd.ok || tmp.spawns.size() < size_t(clients) || tmp.approaches.size() != tmp.spawns.size() ||
        tmp.spawns.size()>128 || tmp.perimeter.size()<3 ||
        tmp.exits.size() < 4 || tmp.rooms.size() < 7 || tmp.doors.size() < 14 ||
        tmp.phones.size() < 3 || tmp.breakers.size() < 2 || tmp.lifts.empty() ||
        tmp.watches.size() < 16 || tmp.homes.size() < 16 || tmp.nests.size() < size_t(hollowCount) ||
        tmp.visits.size() < 12 || tmp.rivals.size() < size_t(scavCount)) {
        return false;
    }

    // Commit string pool FIRST so all resolved `const char*` pointers remain permanently valid!
    auto &pool = liveStrings[area];
    pool = std::move(strings);
    for (size_t i = 0; i < tmp.rooms.size(); ++i) tmp.rooms[i].name = resolveStr(pool, roomNameIdx[i]);
    for (size_t i = 0; i < tmp.exits.size(); ++i) tmp.exits[i].name = resolveStr(pool, exitNameIdx[i]);
    for (size_t i = 0; i < tmp.sites.size(); ++i) tmp.sites[i].name = resolveStr(pool, siteNameIdx[i]);
    for (size_t i = 0; i < tmp.cameras.size(); ++i) {
        tmp.cameras[i].place = resolveStr(pool, camStrIdx[i].first);
        tmp.cameras[i].room = resolveStr(pool, camStrIdx[i].second);
    }
    for (size_t i = 0; i < tmp.views.size(); ++i) {
        tmp.views[i].tag = resolveStr(pool, viewStrIdx[i].first);
        tmp.views[i].name = resolveStr(pool, viewStrIdx[i].second);
    }

    // Swap terrain heightfield & mutable layout atomically on main thread!
    std::memcpy(terrain::samples[area], heights.data(), heightCount * sizeof(int16_t));
    tmp.cordon.build(tmp.perimeter);
    mutableLayout(area) = std::move(tmp);

    // Refresh EVERY derived engine cache for this district!
    resetSpatial(area);
    refreshExchanges(area);
    refreshCabinets(area);
    nav::reset(area);
    acoustic::reset(area);
    rainfall::reset(area);
    return true;
}

} // namespace trial

void Game::refreshLiveDistrict() {
    // 1. Nudge players and living AI out of any newly placed wall/obstacle without moving clear players!
    for (int i = 0; i < actors; ++i) {
        if (a[i].hp > 0 && blocked(a[i].pos, bits, .40f)) {
            a[i].pos = findNearestClear(a[i].pos, bits, 14.f);
        }
    }
    // 2. Clear cached bot routes so AI immediately replans around newly edited buildings/roads!
    for (auto &b : bots) {
        b.route.corners.clear();
        b.route.last = -2;
        b.route.yielded = -9999;
    }
    // A fixture index is local to its export. A road edit can leave the
    // same number pointing at a different lamp or an interior fitting.
    for(int i=firstVisitor;i<firstScav;++i)if(a[i].visitor()==Visitor::Moth) {
        auto &e=encounter[i-firstVisitor];
        e.streetlight=-1;e.checkLight=e.baskUntil=0;
        auto &b=bots[i];
        b.home=a[i].pos;
        if(e.attention<=time)b.until=0;
    }
    // 3. Close any open container search so no stale site index survives across reload!
    for (int i = 0; i < clients; ++i) closeSearch(i);
    bags = {};

    // 4. Rebuild world loot sites to match the newly loaded district layout!
    const auto &sites = world(bits).sites;
    loot.clear();
    loot.reserve(sites.size() + actors + carriedBags);
    views = {};
    unseen = {};
    for (const Site &s : sites) {
        const int index = int(loot.size());
        Loot c{s};
        if (s.loose()) {
            const auto find = rollFind(raidSeed, bits, index, conditions.surge);
            if (find.units) c.bag[find.item] = find.units;
        } else if (s.hidden()) {
            c.bag[cacheRoll()]++;
            c.bag[cacheRoll()]++;
        } else {
            stockContainer(c, raidSeed, bits, index, conditions.surge);
        }
        c.bag.arrange();
        loot.push_back(std::move(c));
    }
}
#endif
} // namespace dc
