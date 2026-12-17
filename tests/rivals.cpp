#include "game.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(e)                                                                                       \
    do {                                                                                               \
        if (!(e)) throw std::runtime_error(string(__func__) + ":" + std::to_string(__LINE__) + " " #e); \
    } while (0)

namespace {
void alone(Game &g, int district, int rival = firstScav) {
    CHECK(g.selectDistrict(district) && g.command(0, {Action::Deploy}));
    g.a[0].pos = {-80, 80};
    for (int i = clients; i < actors; ++i)
        if (i != rival) g.a[i].hp = 0;
}

// A duplicate worn helmet, a loose helmet in cargo and the second helmet
// left in the source are three separate objects through search and death.
void transfer(int district, Item item, uint8_t first, uint8_t second) {
    Game g;
    alone(g, district);
    for (auto &site : g.loot) {
        site.bag = {};
        site.packs = {};
    }
    auto &s = g.scavs[0];
    auto &source = g.loot[16];
    s.gear.worn[Backpack - Head] = Hauler;
    s.gear.wornLoss[Head - Head] = 46;
    source.bag[item] = 2;
    CHECK(source.bag.arrange());
    source.packs.setLoss(Pockets::storeKey(item, 0), first);
    source.packs.setLoss(Pockets::storeKey(item, 1), second);
    int copy = source.packs.emptyCopy(source.bag, item);
    CHECK(copy >= 0 && copy < 2);
    const uint8_t taken = copy ? second : first;
    const uint8_t left = copy ? first : second;
    while (!s.taken && g.time < 3000) g.step();
    CHECK(s.taken == 1 && source.bag[item] == 1);
    CHECK(source.packs.lossAt(Pockets::storeKey(item, 0)) == left);
    CHECK(source.packs.lossAt(Pockets::storeKey(item, 1)) == 0);
    int found = 0;
    for (int i = 0; i < cellCount; ++i)
        if (s.gear.cells[i] == item) {
            ++found;
            CHECK(s.gear.loss[i] == taken);
        }
    CHECK(found == 1 && s.gear.wornLoss[Head - Head] == 46);
    CHECK(s.gear.valid() && source.packs.valid(source.bag));

    const auto before = g.loot.size();
    g.damage(firstScav, 500, 0, Zone::LeftArm);
    CHECK(g.loot.size() == before + 1);
    const auto &corpse = g.loot.back();
    CHECK(corpse.packs.valid(corpse.bag));
    const auto pack=corpse.packs.get(Pockets::storeKey(Hauler));
    CHECK(pack && pack->cells[0]==item && pack->loss[0]==taken);
    CHECK(corpse.packs.lossAt(Pockets::storeKey(Shell))==46);
}

void protectedDrops(int district) {
    Game g;
    alone(g, district);
    const auto &sites = world(g.bits).sites;
    int drops = 0;
    for (int i = 0; i < int(sites.size()); ++i) {
        if (!sites[i].hidden()) g.loot[i].bag = {};
        else if (g.loot[i].bag.slots()) ++drops;
    }
    CHECK(drops > 0);
    for (int i = 0; i < 90 * 60 && !g.scavs[0].escaped; ++i) {
        g.step();
        CHECK(!g.scavs[0].taken && g.scavs[0].site < 0);
    }
    CHECK(g.scavs[0].escaped);
}

// A runner once spent five minutes oscillating at the edge of contact
// with a stationary player on the way to East sluice.
void standoff() {
    Game g;
    constexpr int id = firstScav + 2;
    alone(g, 1, id);
    // Keep the clock running even if the runner injures the stationary
    // player and a bleed finishes them before the extraction hold ends.
    CHECK(g.command(1, {Action::Deploy}));
    g.a[1].pos = {-80, 80};
    auto &v = g.a[id];
    auto &b = g.bots[id];
    v.pos = {57.07f, -60.93f};
    v.yaw = pi / 2;
    g.a[0].pos = {74, -63};
    b.target = b.suspect = 0;
    b.goal = g.a[0].pos;
    b.recognition = 1;
    b.seen = g.time;
    g.scavs[2].exit = 2;
    while (g.time < 90 * 60 && v.hp > 0 && g.live()) {
        Vec previous = v.pos;
        g.step();
        CHECK(!blocked(v.pos, g.bits) && dist(previous, v.pos) <= 6 * tick);
    }
    CHECK(g.scavs[2].escaped && g.scavs[2].exit == 2);
}

// Actual positions reached while dodging. The nearest one-metre grid
// point is either inside a prop or marooned with no usable neighbour.
void alcove(int district, Vec from, int exit) {
    Game g;
    alone(g, district);
    auto &v = g.a[firstScav];
    auto &s = g.scavs[0];
    v.pos = from;
    s.exit = exit;
    CHECK(!blocked(v.pos, g.bits));
    for (int i = 0; i < 120 * 60 && v.hp > 0; ++i) {
        Vec previous = v.pos;
        g.step();
        CHECK(!blocked(v.pos, g.bits) && dist(previous, v.pos) <= 4 * tick);
    }
    CHECK(s.escaped && s.exit == exit);
}
} // namespace

int main() {
    try {
        for (int district = 0; district < districtCount; ++district) {
            for (Item k : {Shell, Visor, Weave, Carapace}) {
                transfer(district, k, 0, 83);
                transfer(district, k, 92, 17);
                transfer(district, k, 35, 0);
            }
            protectedDrops(district);
        }
        alcove(0, {49.3638f, 35.1602f}, 1);
        alcove(0, {60.1621f, 23.1852f}, 2);
        alcove(0, {-12.119842f, -11.632376f}, 2);
        alcove(1, {28.7073f, -61.5215f}, 0);
        standoff();
        std::cout << "Rival armour transfers, protected caches and tight retreats passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
