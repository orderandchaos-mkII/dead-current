#include "return-fixture.hpp"
#include "puddles.hpp"
#include "audio.hpp"
#include "net.hpp"
#include <cstring>
#include <iostream>
#include <queue>
#include <sstream>
#include <stdexcept>

using namespace dc;
using Op = Action;
#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        if (!(expr))                                                                                       \
            throw std::runtime_error(string(__func__) + ":" + std::to_string(__LINE__) + " " + #expr);     \
    } while (0)

// No time skips here. Weather, gates, ambushes and the network snapshot
// all refer to the same simulation tick while rummaging.
static void finishSearch(Game &g,int id=0) {
    int left=storeSize*133;
    while(g.p[id].searchUntil) {
        CHECK(left-- > 0 && g.a[id].hp>0);
        g.step();
    }
    CHECK(g.p[id].opened>=0);
}

// Plan on a half-metre grid, then follow each waypoint with the actual movement,
// collision, survival and extraction code. The player is never teleported.
static void walk(Game &g, int id, Vec target) {
    constexpr int side = 361, centre = side / 2;
    auto cell = [](Vec v) {
        return int(std::round(v.x * 2)) + centre + side * (int(std::round(v.z * 2)) + centre);
    };
    auto point = [](int n) { return Vec{.5f * (n % side - centre), .5f * (n / side - centre)}; };
    const auto &a = g.a[id];
    const int start = cell(a.pos), end = cell(target);
    vector<int> prev(side * side, -1);
    std::queue<int> todo;
    prev.at(start) = start;
    todo.push(start);
    while (!todo.empty() && prev.at(end) < 0) {
        int n = todo.front();
        todo.pop();
        for (int adj : {n - 1, n + 1, n - side, n + side}) {
            if (prev.at(adj) >= 0 || blocked(point(adj), g.bits, .58f)) continue;
            prev[adj] = n;
            todo.push(adj);
        }
    }
    CHECK(prev[end] >= 0);
    vector<Vec> route;
    for (int i = end; i != start; i = prev[i]) route.push_back(point(i));
    for (auto it = route.rbegin(); it != route.rend(); ++it) {
        for (int frame = 0; dist(*it, a.pos) > .095f; frame++) {
            CHECK(frame < 60 && a.hp > 0);
            // A loud splash can summon the Undertide on the way to a
            // landing. Take the quiet route through water like a player.
            Vec delta = *it - a.pos;
            g.input[id] = {std::atan2(delta.x, -delta.z), 0, 0, 1};
            // Thin puddle edges can fit between two grid samples. Look
            // one actual standing step ahead, including slope and load.
            Actor next=a;
            Player stats=g.p[id];
            next.pose=0;
            movement(next,stats,g.input[id],g.bits);
            auto wet=[&](Vec p){return rainfall::surface(p,g.bits,g.time+1)==Waterway;};
            const bool wade=wet(a.pos) || wet(next.pos) || wet(*it);
            if ((a.pose==1)!=wade)CHECK(g.command(id,{Op::Pose,1}));
            g.step();
            CHECK(g.haunt.breachAt<0);
        }
    }
    g.input[id] = {};
    CHECK(dist(a.pos, target) < .5f);
}

static void snapshot(const Game &g, int id) {
    Snapshot s;
    auto packet = encodeSnapshot(g, id);
    CHECK(decodeSnapshot(packet, s));
    Game client;
    CHECK(client.selectDistrict(1 - g.bits.district));
    client.night = !g.night;
    applySnapshot(s, client, id);
    CHECK(client.bits.district == g.bits.district && client.bits.doors == g.bits.doors);
    CHECK(client.night == g.night && client.time == g.time && client.round == g.round);
    CHECK(client.p[id].found == g.p[id].found && client.p[id].exits == g.p[id].exits);
    CHECK(client.p[id].gear.contents() == g.p[id].gear.contents());
    CHECK(dist(client.a[id].pos, g.a[id].pos) < .01f && client.lit(id) == g.lit(id));
    CHECK(client.loot.size() == g.loot.size());
    for (size_t i = 0; i < g.loot.size(); i++) {
        CHECK(dist(client.loot[i].pos, g.loot[i].pos) < .01f);
        CHECK(client.loot[i].type == g.loot[i].type);
        CHECK(client.loot[i].stocked() == bool(g.loot[i].bag.slots()));
        CHECK(client.loot[i].bag.validLayout());
        if (int(i) != g.p[id].opened) CHECK(!client.loot[i].bag.slots());
    }
    int opened = g.p[id].opened;
    CHECK(opened >= 0 && client.p[id].opened == opened);
    CHECK(client.loot[opened].bag == g.loot[opened].bag);
    CHECK(client.loot[opened].bag.places == g.loot[opened].bag.places);
    packet.size--;
    CHECK(!decodeSnapshot(packet, s));
}

static void reload(Profile &u) {
    std::ostringstream out(std::ios::binary);
    CHECK(writeProfile(out, u));
    CHECK(out.str().substr(0, 4) == "DC17");
    std::istringstream in(out.str());
    Profile restored;
    CHECK(readProfile(in, restored));
    CHECK(restored.accepted == u.accepted && restored.secured == u.secured && restored.done == u.done);
    CHECK(restored.stash[Credits] == u.stash[Credits] && restored.runs == u.runs && restored.xp == u.xp);
    CHECK(restored.stash == u.stash && restored.stash.places == u.stash.places);
    CHECK(restored.gear.contents() == u.gear.contents() && restored.gear.turns == u.gear.turns);
    u = restored;
}

static void extract(Game &g, int id, int choice) {
    const auto &p = g.p[id];
    const auto &exits = world(g.bits).exits;
    vector<int> available;
    for (int i = 0; i < int(exits.size()); i++)
        if (p.exits & (1 << i)) available.push_back(i);
    CHECK(available.size() == 2);
    walk(g,id,returnTest::approach(exits[available[choice]],g.bits));
    CHECK(p.portal.ticks && !p.portal.open() && !p.result);
    for (int i = 0; i < 241 && !p.result; i++) g.step();
    returnTest::cross(g,id);
    CHECK(p.result == 1 && g.time < limit && !g.live());
}

static int raid(int district, int id, int exitChoice) {
    // Hold the world seed constant as we vary client number. A new seed now
    // also rotates the first spawn, which would confound coverage of all six.
    Game g(1234);
    auto &u = g.user[id];
    int mask = 0, payout = 0, initialCash = u.stash[Credits];
    for (int j = 0; j < jobCount; j++) {
        auto &job = jobs[j];
        CHECK(!g.command(id, {Op::Accept, j, (job.vendor + 1) % 3}));
        CHECK(g.command(id, {Op::Accept, j, job.vendor}));
        CHECK(!g.command(id, {Op::Accept, j, job.vendor}));
        CHECK(!g.command(id, {Op::Deliver, j, job.vendor}));
        if (job.district == district) {
            mask |= 1 << j;
            payout += job.reward;
        }
    }
    CHECK(mask && u.accepted == jobMask);
    g.night = exitChoice == 1;
    if(g.night) u.gear.arms[Sling].parts[4]=Torch;
    CHECK(g.selectDistrict(district) && g.bits.district == district);
    const auto &d = world(g.bits);
    CHECK(g.loot.size() == d.sites.size());
    // Use normal spawn allocation, then isolate navigation from combat.
    for (int i = 0; i < clients; i++) CHECK(g.command(i, {Op::Deploy}));
    for (int i = 0; i < clients; i++)
        if (i != id) CHECK(g.command(i, {Op::Abandon}));
    for (int i = clients; i < actors; i++) g.a[i].hp = 0;
    CHECK(!g.selectDistrict(1 - district) && g.bits.district == district);
    const auto &p = g.p[id];
    const auto &a = g.a[id];
    CHECK(dist(a.pos, d.spawns.at(p.spawn)) < .01f && !blocked(a.pos, g.bits));
    CHECK(g.night == bool(exitChoice) && g.lit(id) == !g.night);
    if (g.night) CHECK(g.command(id, {Op::Light, 0}) && g.lit(id));
    if (p.spawn == 0) {
        walk(g, id, d.doors[1] + Vec{0, 2});
        CHECK(!open(g.bits, 1) && g.command(id, {Op::Door, 1}) && open(g.bits, 1));
    }
    for (int j = 0; j < jobCount; j++) {
        const auto &job = jobs[j];
        if (job.district != district) continue;
        walk(g, id, d.sites.at(job.site));
        CHECK(room(a.pos, g.bits) == job.building);
        CHECK(g.command(id, {Op::Inspect, job.site}));
        finishSearch(g,id);
        CHECK(g.command(id, {Op::Take, job.item}));
        CHECK(p.gear.count(job.item) && (p.found & (1 << j)));
        CHECK(!g.command(id, {Op::Deliver, j, job.vendor}));
        snapshot(g, id);
        CHECK(g.command(id, {Op::Close}));
    }
    CHECK(p.found == mask && !u.secured && !u.done && u.stash[Credits] == initialCash);
    extract(g, id, exitChoice);
    CHECK(p.completed == mask);
    CHECK(u.accepted == (jobMask ^ mask) && u.secured == mask && !u.done && u.stash[Credits] == initialCash);
    reload(u);
    for (int j = 0; j < jobCount; j++) {
        if (!(mask & (1 << j))) continue;
        const auto &job = jobs[j];
        CHECK(!g.command(id, {Op::Deliver, j, (job.vendor + 1) % 3}));
        CHECK(g.command(id, {Op::Deliver, j, job.vendor}));
        CHECK(!g.command(id, {Op::Deliver, j, job.vendor}));
    }
    CHECK(u.done == mask && !u.secured && u.stash[Credits] == initialCash + payout);
    reload(u);
    return p.spawn;
}

static void lostDelivery() {
    // Picking up a matching item in the wrong place, dropping the objective
    // before extraction, or losing the raid must all leave the contract open.
    constexpr int j = 3;
    const auto &job = jobs[j];
    for (bool abandon : {false, true}) {
        Game g;
        auto &u = g.user[0];
        int cash = u.stash[Credits];
        CHECK(g.selectDistrict(job.district) && g.command(0, {Op::Accept, j, job.vendor}));
        const auto &d = world(g.bits);
        CHECK(u.stash.add(job.item) && u.stash.arrange());
        CHECK(g.command(0, {Op::Move, job.item, -1, {Place::Store}, {Place::Auto}}));
        CHECK(g.command(0, {Op::Deploy}));
        for (int i = clients; i < actors; i++) g.a[i].hp = 0;
        CHECK(g.command(0,{Op::Drop,job.item}) && !g.command(0,{Op::Take,job.item}));
        CHECK(g.command(0,{Op::Inspect,int(g.loot.size())-1}) && g.command(0,{Op::Take,job.item}));
        CHECK(!g.p[0].found);
        CHECK(g.command(0, {Op::Drop, job.item}) && g.command(0, {Op::Close}));
        walk(g, 0, d.doors[1] + Vec{0, 2});
        CHECK(g.command(0, {Op::Door, 1}));
        walk(g, 0, d.sites.at(job.site));
        CHECK(g.command(0, {Op::Inspect, job.site}));
        finishSearch(g);
        CHECK(g.command(0, {Op::Take, job.item}));
        CHECK(g.p[0].found == (1 << j) && g.command(0, {Op::Close}));
        if (abandon) {
            CHECK(g.command(0, {Op::Abandon}) && g.p[0].result == -1);
        } else {
            CHECK(g.command(0, {Op::Drop, job.item}));
            extract(g, 0, 0);
        }
        const auto &drop=g.loot.back();
        CHECK((abandon ? drop.packs.contains(Item(job.item)) : drop.bag[job.item]==1) && !u.stash[job.item]);
        CHECK(!g.command(0, {Op::Deliver, j, job.vendor}));
        CHECK(u.accepted == (1 << j) && !u.done && !u.secured && u.stash[Credits] == cash);
        reload(u);
    }
}

static void environment() {
    Game a, b;
    CHECK(!a.selectDistrict(-1) && !a.selectDistrict(districtCount));
    CHECK(a.selectDistrict(0) && b.selectDistrict(1));
    a.night = b.night = true;
    for (Game *g : {&a, &b}) {
        auto &other = g == &a ? b : a;
        const auto &d = world(g->bits);
        Vec door = d.doors[1], ear = door + Vec{0, 2}, source = door - Vec{0, 2};
        CHECK(blocked(door, g->bits) && !blocked(door, other.bits));
        CHECK(!clear(ear, source, g->bits));
        auto closed = acoustics(ear, 0, source, g->bits);
        g->bits |= 1 << 1;
        CHECK(!blocked(door, g->bits) && clear(ear, source, g->bits));
        auto direct = acoustics(ear, 0, source, g->bits);
        CHECK(direct.count == 1 && closed.count >= 1);
        CHECK(direct.route[0].gain > closed.route[0].gain && direct.route[0].cutoff > closed.route[0].cutoff);
        // Move the source behind the wall. Its longer route must arrive via the doorway.
        auto around = acoustics(ear, 0, source - Vec{3.5f, 0}, g->bits);
        CHECK(around.count == 2 && around.route[1].delay > around.route[0].delay);
        CHECK(around.route[1].cutoff > around.route[0].cutoff);
        Vec centre = d.rooms[1];
        CHECK(ground(centre, g->bits) == Metal && ground(centre, other.bits) != Metal);
        g->a[0].pos = other.a[0].pos = centre;
        CHECK(g->lit(0) && !other.lit(0));
    }
}

static void serviceStation() {
    WorldState city{0, 0}, marsh{0, 1};
    const Vec till{19, -34.6f}, outside{19, -30.6f};
    CHECK(shelterRoom(till, city) == int(rooms.size()) && room(till, city) == -1);
    CHECK(sheltered(till, city) && !sheltered(till, marsh));
    CHECK(ground(till, city) == Road && ground(outside, city) == Road);
    CHECK(underCanopy({15, -26}, city) && !underCanopy({15, -26}, marsh));
    CHECK(!sheltered({15, -23}, city) && sheltered(outside, city));
    CHECK(shelterRoom(outside, city) == -1 && !sheltered({15, -31.82f}, city));
    CHECK(!blocked(kioskOpenings[0], city) && !blocked(kioskOpenings[1], city));
    // The serving hatch carries sound above the sill, but cannot be walked through.
    CHECK(blocked(kioskOpenings[2], city) && clear(till, outside, city));
    auto direct = acoustics(till, 0, outside, city);
    CHECK(direct.count == 1 && direct.route[0].cutoff > 5000);
    Vec ear{14.8f, -34.5f}, hidden{11, -30};
    CHECK(!clear(ear, hidden, city));
    auto bent = acoustics(ear, 0, hidden, city);
    CHECK(bent.count == 2 && bent.route[1].delay > bent.route[0].delay);
    CHECK(bent.route[1].pan > 0 && bent.route[0].pan < 0);
    CHECK(bent.route[1].cutoff > bent.route[0].cutoff);
    auto opposite = acoustics(hidden, 0, ear, city);
    CHECK(opposite.count == 2 && std::abs(opposite.route[1].delay-bent.route[1].delay)<.00001f);
    // Reach the extra toolbox from a true player start, go through both portals.
    Game g(239);
    CHECK(g.selectDistrict(0) && g.command(0, {Op::Deploy}));
    for (int i = clients; i < actors; i++) g.a[i].hp = 0;
    walk(g, 0, kioskOpenings[0] + Vec{0,1});
    walk(g, 0, kioskOpenings[0] - Vec{0,1});
    walk(g, 0, sites.at(33));
    CHECK(g.command(0, {Op::Inspect, 33}));
    finishSearch(g,0);
    snapshot(g, 0);
    CHECK(g.command(0, {Op::Close}));
    walk(g, 0, kioskOpenings[1] - Vec{0,1});
    CHECK(!sheltered(g.a[0].pos, g.bits));
}

int main() {
    try {
        environment();
        serviceStation();
        lostDelivery();
        for (int d = 0; d < districtCount; d++) {
            int seen = 0;
            for (int i = 0; i < clients; i++) {
                int spawn = raid(d, i, 0);
                CHECK(raid(d, i, 1) == spawn);
                seen |= 1 << spawn;
            }
            CHECK(seen == (1 << clients) - 1);
            std::cout << districts[d].name << " verified all spawns, both assigned exits and deliveries\n";
        }
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
