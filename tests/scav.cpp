#include "search-fixture.hpp"
#include "net.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
using Op = Action;
#define CHECK(e)                                                                                            \
    do {                                                                                                    \
        if (!(e))                                                                                           \
            throw std::runtime_error(string(__func__) + ":" + std::to_string(__LINE__) + " " + #e);         \
    } while (0)

static void setup(Game &g, int district, int count = 1) {
    CHECK(g.selectDistrict(district));
    CHECK(g.command(0, {Op::Deploy}));
    // Keep a player in the round while isolating scavenger navigation from combat.
    g.a[0].pos = {-80, 80};
    for (int j = clients; j < actors; j++)
        if (j < firstScav || j >= firstScav + count) g.a[j].hp = 0;
}

static Bag withBuilds(Bag bag, const Pockets &packed) {
    auto fitted=[&](const KitIndex &data) {
        for (const auto &[key,kit]:data.kits) {
            bag[kit.ammo()]+=kit.charge;
            for (Item part:kit.parts) if (part!=None) ++bag[part];
        }
    };
    fitted(packed);
    for (const auto &[key,grid]:packed.nodes) {
        fitted(grid);
        for(int i=0;i<grid.capacity();i++) if (grid.cells[i]!=None) bag[grid.cells[i]]+=grid.units(i);
    }
    return bag;
}

static auto inventory(const Game &g) {
    array<int, Count> total{};
    auto add = [&](const Bag &b) {
        for (int i = 0; i < Count; i++) total[i] += b[i];
    };
    for (auto &c : g.loot) add(withBuilds(c.bag,c.packs));
    for (auto &s : g.scavs) add(withBuilds(s.gear.contents(),s.packed));
    add(withBuilds(g.p[0].gear.contents(),g.carried[0]));
    return total;
}

static void placementAndNetwork(int district) {
    Game g;
    CHECK(g.selectDistrict(district));
    const auto &d = world(g.bits);
    int patrol = 0, beasts = 0;
    for (int id = clients; id < actors; id++) {
        auto &a = g.a[id];
        patrol += a.faction == 1;
        beasts += a.faction == 2;
        if (a.faction == 1) CHECK((a.look >> 4) == (id - clients) % 3);
        CHECK((a.faction == scavFaction) == (id >= firstScav));
        if (id < firstScav) continue;
        auto &s = g.scavs[id - firstScav];
        CHECK(a.hp > 0 && (a.look & 4) && !blocked(a.pos, g.bits));
        CHECK(s.gear.valid() && s.gear.capacity() > 0 && s.gear.wear(Holster) == Kite);
        CHECK(bool(a.look & 1) == (s.gear.wear(Head) != None));
        CHECK(bool(a.look & 2) == (s.gear.wear(Body) != None));
        for (Vec spawn : d.spawns) CHECK(dist(a.pos, spawn) >= 30);
        for (int j = clients; j < id; j++) if(g.a[j].hp>0) CHECK(dist(a.pos, g.a[j].pos) > 24);
    }
    CHECK(patrol && beasts==6+residents && patrol + beasts == firstVisitor-clients+residents);
    CHECK(!g.a[firstScav-1].hp);
    g.night = true;
    CHECK(g.command(0, {Op::Deploy}));
    g.step();
    Snapshot s;
    auto wire = encodeSnapshot(g, 0);
    CHECK(wire.size < 1100 && decodeSnapshot(wire, s));
    Game replica;
    applySnapshot(s, replica, 0);
    int outfits = 0;
    for (int j = firstScav; j < actors; j++) {
        CHECK(replica.a[j].faction == scavFaction && replica.a[j].look == g.a[j].look);
        CHECK((replica.a[j].look >> 4) == j - firstScav);
        outfits |= 1 << (replica.a[j].look >> 4);
        // Cautious rivals keep their headlamps off, including between waypoints.
        CHECK(bool(g.a[j].look & 8) == (!g.a[j].pose && g.scavs[j-firstScav].gear.lamp()));
    }
    CHECK(outfits == 15);
    g.a[firstScav].faction = scavFaction + 1;
    CHECK(!decodeSnapshot(encodeSnapshot(g, 0), s));
}

static void trips(int district, unsigned seed) {
    Game g(seed);
    setup(g, district, scavCount);
    // This is a route and stock conservation test. Suppress perception so
    // the four independent rivals cannot fire on one another or spend fog.
    for (int j=firstScav;j<actors;++j)g.bots[j].distracted=limit;
    // Distance alone no longer hides a spectator on a clear road. Use the
    // same off-map observation point as the garrison simulation.
    g.a[0].pos={-440,-450};
    const auto before = g.loot;
    const auto total = inventory(g);
    array<int, scavCount> held{};
    array<bool, scavCount> searched{};
    const auto &d = world(g.bits);
    for (int t = 0; t < 460 * 60; t++) {
        g.step();
        int left = 0;
        for (int i = 0; i < scavCount; i++) {
            auto &s = g.scavs[i];
            auto &a = g.a[firstScav + i];
            if (s.escaped) continue;
            left++;
            CHECK(a.hp > 0 && !blocked(a.pos, g.bits));
            if (s.site >= 0) {
                CHECK(s.site != 28 && s.site != 29);
                for (auto &job : jobs) CHECK(s.site != job.site);
                for (int j = 0; j < i; j++) CHECK(g.scavs[j].site != s.site);
                if (a.pose == 1 && s.waitUntil > g.time) searched[i] = true;
            }
            if (s.exit >= 0 && dist(a.pos, d.exits.at(s.exit)) < 4) held[i]++;
        }
        if (!left) break;
    }
    CHECK(g.loot.size() == before.size() && inventory(g) == total);
    for (int i = 0; i < scavCount; i++) {
        auto &s = g.scavs[i];
        CHECK(searched[i] && s.taken > 0 && s.taken <= 9 && s.gear.valid());
        CHECK(s.escaped && !g.a[firstScav + i].hp && held[i] >= 240);
        CHECK(dist(g.a[firstScav + i].pos, d.exits.at(s.exit)) < 4);
    }
    for (int i : {28, 29}) CHECK(g.loot[i].bag == before[i].bag);
    for (auto &job : jobs) CHECK(g.loot[job.site].bag == before[job.site].bag);
    g.reset();
    for (auto &s : g.scavs) CHECK(!s.taken && !s.escaped && s.visited.none() && s.path.empty());
}

static void livePacing(int district) {
    // Leave all patrols and monsters active. Some rivals should finish early,
    // while others should still be competing for containers at four minutes.
    // Keep both sampling points independent of the extraction deadline.
    constexpr int observation = 240 * 60;
    int early = 0, midway = 0;
    for (int seed : {0, 7, 17, 1986}) {
        Game g(seed);
        g.night = seed % 2;
        CHECK(g.selectDistrict(district) && g.command(0, {Op::Deploy}));
        for (int t = 1; t <= observation; t++) {
            g.step();
            if (!g.live()) std::cerr << "district " << district << " seed " << seed << " tick " << t << '\n';
            CHECK(g.live());
            if (t == 15 * 60) {
                CHECK(g.a[0].hp == maxHealth);
                // Do not end the observation early by leaving a stationary
                // player in a firing lane for the rest of the observation.
                g.a[0].pos={-440,-450};
            }
            if (t == 120 * 60)
                early += std::any_of(g.scavs.begin(), g.scavs.end(), [](auto &s) { return s.escaped; });
        }
        if (g.time == observation)
            midway += std::any_of(g.a.begin() + firstScav, g.a.end(), [](auto &v) { return v.hp > 0; });
    }
    std::cout << "District " << district << " with exits at 120s " << early << ", active at 240s " << midway << '\n';
    CHECK(early >= 2 && midway >= 2);
}

// Arrange a single contested container. An oversized motor cannot fit in
// the one-row satchel even when there are six free squares.
static void sharedLoot(int district, bool playerFirst) {
    Game g;
    setup(g, district);
    const int id = firstScav;
    auto &s = g.scavs[0];
    s.gear.worn[Backpack - Head] = Satchel;
    for (auto &c : g.loot) c.bag = {};
    auto &bag = g.loot[16].bag;
    bag[Pearl] = bag[Motor] = 1;
    CHECK(bag.arrange());
    const auto all = inventory(g);
    if (playerFirst) {
        g.a[0].pos=g.loot[16].pos;
        CHECK(g.command(0,{Op::Inspect,16}));
        finishSearch(g);
        CHECK(g.command(0,{Op::Close}));
        g.a[0].pos={-80,80};
    }
    while (!s.waitUntil && g.time < 2400) g.step();
    CHECK(s.site == 16 && s.waitUntil > g.time && g.a[id].pose == 1 && !s.taken);
    CHECK((g.a[id].look & scavSearch) != 0);
    Snapshot searchFrame;
    CHECK(decodeSnapshot(encodeSnapshot(g, 0),searchFrame) && (searchFrame.a[id].look&scavSearch));
    while (g.time + 1 < s.waitUntil) g.step();
    if (playerFirst) {
        g.a[0].pos = g.loot[16].pos;
        CHECK(g.command(0, {Op::Inspect, 16}) && g.command(0, {Op::Take, Pearl}));
        CHECK(g.command(0, {Op::Close}));
        g.a[0].pos = {-80, 80};
    }
    g.step();
    CHECK(!bag[Pearl] && bag[Motor] && bag.validLayout());
    CHECK(s.gear.count(Pearl) == !playerFirst && g.p[0].gear.count(Pearl) == playerFirst);
    // The player's clink interrupts the search for 80 ticks. An
    // unopposed runner checks the next object for a full search interval.
    if (playerFirst) {
        CHECK(s.waitUntil==0 && s.listenUntil>g.time && !(g.a[id].look&scavSearch));
    } else CHECK(s.waitUntil==g.time+searchTicks(0));
    for (int i=0;i<searchTicks(0)+86;++i) g.step();
    CHECK(s.taken == !playerFirst && !s.gear.count(Motor) && inventory(g) == all);
    CHECK(!(g.a[id].look&scavSearch));
    auto carried = s.gear.contents();
    auto prior = g.loot.size();
    g.damage(id, 500, 0);
    CHECK(g.loot.size() == prior + 1 && g.loot.back().type == 1);
    CHECK(withBuilds(g.loot.back().bag,g.loot.back().packs)==carried && g.loot.back().bag.validLayout());
    CHECK(g.loot.back().packs.kitAt(Pockets::storeKey(Kite)).charge==stockLot(KiteSpark));
    CHECK(!s.gear.contents().slots() && inventory(g) == all);
    g.damage(id, 500, 0);
    CHECK(g.loot.size() == prior + 1 && g.p[0].kills == 1);
    g.a[0].pos = g.loot.back().pos;
    CHECK(g.command(0, {Op::Inspect, int(prior)}));
    CHECK(g.p[0].searching() && g.visibleBag(0)[Kite]);
    for(int k=0;k<Count;k++)if(!isGear(k))CHECK(!g.visibleBag(0)[k]);
    finishSearch(g);
    Snapshot snap;
    CHECK(decodeSnapshot(encodeSnapshot(g, 0), snap) && withBuilds(snap.inspected,snap.inspectedPacks)==carried);
}

static void scavengedBuild(int district) {
    Game g;
    setup(g,district);
    auto &s=g.scavs[0];
    s.gear.worn[Backpack-Head]=Courier;
    for (auto &site:g.loot) site.bag={};
    auto &site=g.loot[16];
    CHECK(site.bag.add(Vesper,2));
    const Kit loaded{Vesper,{Prism,Flux,Surge,Echo,Torch},11};
    site.packs.setKit(Pockets::storeKey(Vesper,1),loaded);
    const auto before=inventory(g);
    const float kg=s.gear.weight();
    for (int i=0;i<2400 && !s.taken;++i) g.step();
    CHECK(s.taken==1 && s.gear.count(Vesper)==1 && s.packed.valid(s.gear));
    CHECK(site.bag[Vesper]==1 && site.packs.empty() && before==inventory(g));
    CHECK(std::abs(s.gear.weight()-kg-items[Vesper].kg-loaded.extraWeight())<.0001f);
    g.damage(firstScav,500,0);
    const auto &remains=g.loot.back();
    CHECK(remains.type==1 && remains.packs.valid(remains.bag) && before==inventory(g));
    auto pack=remains.packs.get(Pockets::storeKey(Courier));
    CHECK(pack && pack->cells[0]==Vesper);
    const auto found=pack->kitAt(0);
    CHECK(found.parts==loaded.parts && found.charge==loaded.charge);
}

static void hearingAndRetreat(bool fog) {
    Game g;
    setup(g, 0);
    auto &v = g.a[firstScav];
    auto &s = g.scavs[0];
    g.a[0].pos = {0, 73};
    v.pos = {-6, 73}; // Keep the direct footstep test clear of the bus shelter.
    CHECK(!blocked(v.pos,g.bits) && clear(v.pos,g.a[0].pos,g.bits));
    g.p[0].walk = 2;
    g.input[0].z = 1;
    g.step(); // Before the first visibility update, a moving player makes a sound.
    CHECK(g.bots[firstScav].target < 0 && s.listenUntil > g.time);
    CHECK(dist(g.bots[firstScav].goal, g.a[0].pos) < .01f && v.speed > 0);
    g.input[0] = {};
    s.gear.set(1,fog?FogCapsule:None);
    g.damage(firstScav, 56, 0);
    CHECK(v.hp > 0 && v.hp <= 26);
    // This isolated encounter should not depend on random numbers used
    // to place the disabled patrols. Track attempts separately from hits.
    g.rng.seed();
    g.events.clear();
    g.step();
    CHECK(s.exit >= 0 && s.site == -1);
    if(fog) {
        for(int t=0;t<42;++t)g.step();
        CHECK(s.gear.cells[1]==None && g.smoke(v.pos,g.a[0].pos));
        CHECK(!g.sight(firstScav,0) && g.bots[firstScav].target<0 && s.exit>=0);
        return;
    }
    for (int t = 0; t < 120 && g.a[0].hp == maxHealth; t++) g.step();
    CHECK(std::any_of(g.events.begin(), g.events.end(), [](auto &event) {
        return event.kind == Sound::Pulse && event.who == firstScav;
    }));
    CHECK(g.a[0].hp < maxHealth && s.exit >= 0);
}

static void interruptedRoute(int district) {
    Game g;
    setup(g, district);
    const auto &d = world(g.bits);
    for (auto &c : g.loot) c.bag = {};
    auto &bag = g.loot[1].bag;
    bag[Pearl] = 1;
    CHECK(bag.arrange());
    auto &v = g.a[firstScav];
    v.pos = d.doors[1] + Vec{0, 1.5f};
    g.bits |= 1 << 1;
    while (v.pos.z - d.doors[1].z > .65f && g.time < 120) g.step();
    CHECK(g.time < 120 && g.scavs[0].site == 1);
    // Shut the near door while the scavenger is approaching. The other
    // entrance stays open, so a new route should go around this building.
    g.bits ^= 1 << 1;
    CHECK(!blocked(v.pos, g.bits));
    bool usedOtherDoor = false;
    while (bag[Pearl] && g.time < 3000) {
        g.step();
        CHECK(!blocked(v.pos, g.bits));
        usedOtherDoor |= dist(v.pos, d.doors[0]) < 1.7f;
    }
    CHECK(usedOtherDoor && !bag[Pearl] && g.scavs[0].gear.count(Pearl) == 1);
}

static void combat(int opponent) {
    Game g;
    setup(g, 0, 2);
    auto &v = g.a[firstScav];
    auto &enemy = g.a[opponent];
    v.pos = {0, 73};
    // The other runner is an independent combatant. Keep him out of
    // this line of fire to exercise the intended one-on-one encounter.
    g.a[firstScav + 1].pos = {-58, -65};
    enemy.pos = {1.2f, 73};
    // Face the encounter. A guard still looking back at its old post can
    // lose sight of a retreating rival before the final perception update.
    v.yaw = g.a[firstScav + 1].yaw = pi / 2;
    enemy.yaw = -pi / 2;
    enemy.hp = 100;
    g.bots[opponent].cd = g.bots[firstScav].cd = 0;
    for (int i = 0; i < 25; i++) g.step();
    CHECK(g.bots[firstScav].target == opponent && enemy.hp < 100);
    CHECK(g.bots[opponent].target == firstScav);
    // A guard can miss the first round against a moving competitor.
    // Require a prompt attack and an actual hit within the next exchange.
    CHECK(v.hp<72 || g.bots[opponent].shots>0);
    for(int i=0;i<125 && v.hp>=72;++i)g.step();
    CHECK(v.hp<72);
    CHECK(g.a[firstScav + 1].hp == 72);
}

int main() {
    try {
        for (int district = 0; district < districtCount; district++) {
            placementAndNetwork(district);
            trips(district, 1986);
            trips(district, 17);
            livePacing(district);
            sharedLoot(district, true);
            sharedLoot(district, false);
            scavengedBuild(district);
            interruptedRoute(district);
        }
        hearingAndRetreat(true);
        hearingAndRetreat(false);
        combat(clients);
        combat(clients + 1);
        std::cout << "Scavenger routes, contested loot, death, extraction, hearing and combat passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
