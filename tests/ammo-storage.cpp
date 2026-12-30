#include "equipped.hpp"
#include "net.hpp"
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>

using namespace dc;
using P = Place;
using Op = Action;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error( \
    string(__func__) + ":" + std::to_string(__LINE__) + " " #expr); } while (false)

namespace {
constexpr Item kinds[] = {LumenShard, VesperRibbon, KiteSpark};
constexpr Slot store{P::Store}, backpack{P::Wear, Backpack}, equip{P::Equip};
Slot mainCell(int i) { return {P::Cell, readyCount + i}; }
Slot pile(const Bag &bag, Item k) { return {P::Store, k, uint32_t(bag.stackPos(k) + 1)}; }
Slot stored(Item bag, int i, int copy = 0) {
    return {P::StoredBag, i, Pockets::storeKey(bag, copy)};
}
Slot carried(int cell, int i) {
    return {P::CarriedBag, i, Pockets::cellKey(readyCount + cell)};
}
Slot nested(const Pockets &p, Slot parent, int i) {
    auto *grid = p.get(parent.bag);
    CHECK(grid && isPack(grid->cells[parent.index]));
    return {parent.place, i, grid->children[parent.index]};
}
int units(const Pockets &p, Slot where) {
    auto *grid = p.get(where.bag);
    CHECK(grid);
    return grid->units(where.index);
}

// Count physical units independently of Loadout::contents and reserve.
// Folded bags and frame charge must each contribute exactly once.
using Totals = std::array<int, Count>;
Totals total(const Game &g) {
    Totals result{};
    auto add = [&](Item k, int n) {
        if (isStackable(k)) result[k] += n;
    };
    auto loadout = [&](const Loadout &l) {
        for (int i = 0; i < cellCount; ++i) add(l.cells[i], 1 + l.extra[i]);
        for (auto &kit : l.arms) add(kit.ammo(), kit.charge);
    };
    auto pockets = [&](const Pockets &p) {
        for (auto &[key, kit] : p.kits) add(kit.ammo(), kit.charge);
        for (auto &[id, bag] : p.nodes) {
            for (auto &[key, kit] : bag.kits) add(kit.ammo(), kit.charge);
            for (int i = 0; i < maxCargo; ++i) add(bag.cells[i], 1 + bag.extra[i]);
        }
    };
    auto stock = [&](const Bag &b, const Pockets &p) {
        for (int i = 0; i < Count; ++i) add(Item(i), b[i]);
        pockets(p);
    };
    auto &u = g.user[0];
    stock(u.stash, u.stored);
    loadout(u.gear);
    pockets(u.packed);
    loadout(g.p[0].gear);
    pockets(g.carried[0]);
    for (auto &l : g.loot) stock(l.bag, l.packs);
    return result;
}

string save(const Profile &u) {
    std::ostringstream out(std::ios::binary);
    CHECK(writeProfile(out, u));
    return out.str();
}
void restore(Profile &u) {
    const string bytes = save(u);
    std::istringstream in(bytes, std::ios::binary);
    Profile recovered;
    CHECK(readProfile(in, recovered) && save(recovered) == bytes);
    u = std::move(recovered);
}
bool move(Game &g, Item k, Slot from, Slot to, int n = 0) {
    bool live = g.a[0].hp > 0;
    Command c{Op::Move, k, live ? g.p[0].opened : -1, from, to, 0, uint16_t(n)};
    auto state = [&] {
        string bytes = save(g.user[0]);
        if (live) {
            Packet packet = encodeSnapshot(g, 0);
            for (const auto &site : g.loot) {
                packet.put(site.bag);
                packet.put(site.packs);
            }
            bytes.append(reinterpret_cast<const char *>(packet.data.data()), packet.size);
        }
        return bytes;
    };
    const auto before = total(g);
    const auto bytes = state();
    bool preview = g.transfer(0, c, true);
    CHECK(state() == bytes);
    bool ok = g.command(0, c);
    CHECK(ok == preview && (ok || state() == bytes));
    CHECK(g.user[0].valid() && g.carried[0].valid(g.p[0].gear));
    CHECK(total(g) == before);
    return ok;
}
void empty(Game &g, Item pack = Courier) {
    auto &u = g.user[0];
    u.gear.clearGear();
    u.gear.worn[Backpack - Head] = pack;
    u.emptyStash();
    CHECK(u.valid());
}

void stackChoices(Item k) {
    Game g;
    empty(g);
    auto &u = g.user[0];
    const int cap = maxStack(k);
    CHECK(u.stash.putStack(k, cap, 0) && u.stash.putStack(k, 7, u.stash.capacity() - 1));
    Slot last{P::Store, k, uint32_t(u.stash.capacity())};
    CHECK(move(g, k, last, mainCell(3), 4));
    CHECK(u.stash.unitsAt(u.stash.capacity() - 1) == 3 && u.stash.unitsAt(0) == cap);
    CHECK(!move(g, k, last, mainCell(4), 4));
    CHECK(move(g, k, last, mainCell(3)));
    CHECK(!move(g, k, last, {P::Auto}));
    CHECK(u.gear.units(readyCount + 3) == 7);
    CHECK(!move(g, k, store, mainCell(3), cap));
    CHECK(move(g, k, store, mainCell(3)));
    CHECK(u.gear.units(readyCount + 3) == cap && u.stash[k] == 7);
    CHECK(move(g, k, mainCell(3), {P::Store, 0}));
    CHECK(u.gear.units(readyCount + 3) == 7 && u.stash[k] == cap);
    CHECK(move(g, k, mainCell(3), {P::Store, u.stash.capacity() - 1}));
    CHECK(!move(g, k, last, {P::Store, 0}));
    CHECK(move(g, k, last, {P::Store, 63}, 4));
    CHECK(u.stash.unitsAt(63) == 4 && u.stash.unitsAt(u.stash.capacity() - 1) == 3);
    restore(u);
    CHECK(u.stash.unitsAt(63) == 4 && u.stash.unitsAt(u.stash.capacity() - 1) == 3);
    CHECK(!move(g, k, {P::Store, k, UINT32_MAX}, {P::Auto}));
    CHECK(!move(g, k, {P::Store, k, 64}, mainCell(0), cap + 1));
    CHECK(move(g, k, {P::Store, k, 64}, {P::Auto}));
    CHECK(u.gear.units(0) == 4);
}

void nestedBags(Item k) {
    Game g;
    empty(g);
    auto &u = g.user[0];
    const int cap = maxStack(k);
    CHECK(u.stash.add(Survey) && u.stash.add(Satchel, 2) && u.stash.add(k, cap * 3));
    const auto start = total(g);
    CHECK(move(g, Satchel, store, stored(Survey, 0)));
    auto inside = nested(u.stored, stored(Survey, 0), 5);
    CHECK(move(g, k, store, inside));
    CHECK(move(g, k, store, stored(Survey, 17), 9));
    CHECK(!move(g, k, store, inside, 1));
    CHECK(!move(g, k, store, stored(Survey, 1), 1)); // Behind the nested bag.
    CHECK(move(g, k, inside, stored(Survey, 17), 2));
    CHECK(move(g, Satchel, store, mainCell(0)));
    CHECK(move(g, k, store, carried(0, 5), 6));
    CHECK(move(g, k, store, mainCell(11), 3));
    restore(u);

    CHECK(move(g, Survey, store, backpack));
    CHECK(u.gear.units(readyCount + 17) == 11);
    CHECK(units(u.packed, carried(0, 5)) == cap - 2);
    CHECK(units(u.stored, stored(Courier, 11)) == 3);
    CHECK(units(u.stored, nested(u.stored, stored(Courier, 0), 5)) == 6);
    CHECK(std::abs(u.gear.packedKg - (cap - 2) * items[k].kg) < .0001f);
    CHECK(move(g, k, mainCell(17), carried(0, 5)));
    CHECK(units(u.packed, carried(0, 5)) == cap && u.gear.units(readyCount + 17) == 9);
    CHECK(move(g, k, carried(0, 5), carried(0, 1), 4));
    CHECK(!move(g, k, carried(0, 1), carried(0, 5), 5));
    CHECK(move(g, Survey, backpack, store));
    CHECK(!u.gear.capacity() && u.packed.empty());
    restore(u);
    CHECK(units(u.stored, nested(u.stored, stored(Survey, 0), 1)) == 4);
    CHECK(move(g, Survey, store, equip));
    CHECK(units(u.packed, carried(0, 1)) == 4);
    CHECK(g.command(0, {Op::Unload}) && u.packed.empty());
    CHECK(units(u.stored, stored(Satchel, 1)) == 4);
    restore(u);
    CHECK(total(g) == start);
}

void compactAndReject() {
    Game g;
    empty(g, Survey);
    auto &u = g.user[0];
    CHECK(u.stash.add(Satchel) && u.stash.add(Courier));
    CHECK(u.stash.add(VesperRibbon, 54) && u.stash.add(KiteSpark, 32));
    CHECK(move(g, VesperRibbon, store, mainCell(17)));
    CHECK(move(g, KiteSpark, store, mainCell(16)));
    CHECK(move(g, Satchel, store, equip));
    CHECK(u.gear.count(VesperRibbon) == 54 && u.gear.count(KiteSpark) == 32);
    CHECK(u.gear.units(0) == 32 && u.gear.units(1) == 54);
    CHECK(u.stash.add(Water));
    CHECK(!move(g, Water, store, {P::Cell, 1}));
    CHECK(!move(g, KiteSpark, {P::Cell, 0}, {P::Cell, 1}));
    restore(u);
}

// When the selected copy leaves, the last bag inherits its ordinal.
// The last bag's physical position, inner grid and charges stay together.
void individualBags() {
    Game g;
    empty(g, Hauler);
    auto &u = g.user[0];
    u.done=jobMask;u.shelves=paidShelves;u.syncStash();
    CHECK(u.stash.add(Survey, 3) && u.stash.add(LumenShard, 22));
    for (int i = 0; i < 3; ++i)
        CHECK(move(g, LumenShard, store, stored(Survey, 17, i), 3 + i));
    CHECK(move(g, Survey, {P::Store, Survey, 2}, {P::Store, 230}));
    CHECK(u.stash.copyAt(247) == 2 && u.stash.owner(247) == Survey);
    CHECK(move(g, Survey, {P::Store, Survey, 1}, mainCell(0)));
    CHECK(units(u.packed, carried(0, 17)) == 4);
    CHECK(units(u.stored, stored(Survey, 17, 1)) == 5 && u.stash.anchor(Survey, 1) == 230);
    const int original = u.stash.anchor(Survey);
    CHECK(!move(g, Survey, mainCell(0), {P::Store, original}));
    CHECK(move(g, Survey, mainCell(0), {P::Store, 226}));
    CHECK(u.stash.anchor(Survey, 2) == 226 && u.stash.anchor(Survey) == original);
    CHECK(units(u.stored, stored(Survey, 17, 2)) == 4);
    restore(u);
    CHECK(move(g, Survey, {P::Store, Survey, 0}, mainCell(0)));
    CHECK(u.stash.anchor(Survey) == 226 && u.stash.anchor(Survey, 1) == 230);
    CHECK(units(u.stored, stored(Survey, 17)) == 4 && units(u.packed, carried(0, 17)) == 3);
    CHECK(g.command(0, {Op::Sort, 0, -1}));
    CHECK(units(u.stored, stored(Survey, 17, 1)) == 5);
}

// Deliberately leave holes before the selected squares. A remove/add
// implementation could otherwise appear to restore the right physical copy.
constexpr int turnedTile = 201, uprightTile = 80;
void pairedCopies(Profile &u, Item k) {
    u.done=jobMask;u.shelves=paidShelves;u.syncStash();
    CHECK(u.stash.add(k, 2));
    CHECK(u.stash.place(k, turnedTile, true) && u.stash.place(k, uprightTile, false, 1));
}
uint32_t copyAt(const Bag &b, Item k, int p) {
    const int copy = b.copyAt(p);
    CHECK(copy >= 0 && b.owner(p) == k && b.anchor(k, copy) == p);
    CHECK(b.turned(k, copy) == (p == turnedTile));
    return uint32_t(copy);
}
void swappedArmour(Item k) {
    Game g;
    empty(g);
    auto &u = g.user[0];
    const int slot = fits(k);
    u.gear.worn[slot - Head] = k;
    u.gear.wornLoss[slot - Head] = 61;
    pairedCopies(u, k);
    u.stored.setLoss(Pockets::storeKey(k, 0), 12);
    u.stored.setLoss(Pockets::storeKey(k, 1), 82);
    auto loss = [&](int p) { return u.stored.lossAt(Pockets::storeKey(k, copyAt(u.stash, k, p))); };
    CHECK(move(g, k, {P::Store, k, 0}, equip));
    CHECK(u.gear.wornLoss[slot - Head] == 12 && loss(turnedTile) == 61 && loss(uprightTile) == 82);
    restore(u);
    CHECK(move(g, k, {P::Store, k, copyAt(u.stash, k, uprightTile)}, {P::Wear, slot}));
    CHECK(u.gear.wornLoss[slot - Head] == 82 && loss(turnedTile) == 61 && loss(uprightTile) == 12);
    restore(u);
}
void swappedPacks() {
    Game g;
    empty(g, Survey);
    auto &u = g.user[0];
    pairedCopies(u, Survey);
    CHECK(u.stash.add(LumenShard, 24));
    CHECK(move(g, LumenShard, store, mainCell(17), 3));
    CHECK(move(g, LumenShard, store, stored(Survey, 17, 0), 7));
    CHECK(move(g, LumenShard, store, stored(Survey, 17, 1), 9));
    CHECK(u.stash.add(Satchel, 3) && u.stash.add(Bandage, 6));
    CHECK(move(g, Satchel, store, mainCell(0)));
    CHECK(move(g, Bandage, store, carried(0, 5), 1));
    for (int i : {0, 1}) {
        auto parent = stored(Survey, 0, i);
        CHECK(move(g, Satchel, store, parent));
        CHECK(move(g, Bandage, pile(u.stash, Bandage), nested(u.stored, parent, 5), 3 - i));
    }
    auto contents = [&](int p, int shards, int bandages) {
        int copy = copyAt(u.stash, Survey, p);
        CHECK(units(u.stored, stored(Survey, 17, copy)) == shards);
        CHECK(units(u.stored, nested(u.stored, stored(Survey, 0, copy), 5)) == bandages);
    };
    CHECK(move(g, Survey, {P::Store, Survey, 0}, backpack));
    CHECK(u.gear.units(readyCount + 17) == 7 && units(u.packed, carried(0, 5)) == 3);
    contents(turnedTile, 3, 1);
    contents(uprightTile, 9, 2);
    restore(u);
    CHECK(move(g, Survey, {P::Store, Survey, copyAt(u.stash, Survey, uprightTile)}, equip));
    CHECK(u.gear.units(readyCount + 17) == 9 && units(u.packed, carried(0, 5)) == 2);
    contents(turnedTile, 3, 1);
    contents(uprightTile, 7, 3);
    restore(u);
}

void fullStorage(Item k) {
    Game g;
    empty(g);
    auto &u = g.user[0];
    CHECK(u.stash.add(k, maxStack(k) * u.stash.capacity()));
    u.gear.set(readyCount, k, false, 0, 8);
    CHECK(!move(g, k, mainCell(0), store));
    auto bytes = save(u);
    CHECK(!g.command(0, {Op::Unload}) && save(u) == bytes);
    CHECK(u.stash.pullStack(k, 3));
    CHECK(!move(g, k, mainCell(0), store, 4));
    CHECK(move(g, k, mainCell(0), store) && u.gear.units(readyCount) == 5);
    CHECK(!move(g, k, mainCell(0), store));
    restore(u);
}

void anyStack(Item k) {
    Game g;
    empty(g);
    auto &u = g.user[0];
    const int cap = maxStack(k);
    CHECK(u.stash.add(Satchel) && u.stash.add(k, cap * 2));
    CHECK(move(g, k, pile(u.stash, k), stored(Satchel, 5)));
    CHECK(move(g, Satchel, store, mainCell(0)));
    CHECK(move(g, k, carried(0, 5), mainCell(2), 1));
    CHECK(!move(g, k, store, mainCell(2), cap));
    CHECK(move(g, k, store, mainCell(2)));
    CHECK(u.gear.units(readyCount + 2) == cap && u.stash[k] == 1);
    CHECK(units(u.packed, carried(0, 5)) == cap - 1);
    restore(u);
    CHECK(move(g, k, store, carried(0, 5)));
    CHECK(!u.stash[k] && units(u.packed, carried(0, 5)) == cap);
}

void overweight() {
    Game g;
    empty(g, Hauler);
    auto &u = g.user[0];
    equipHeavyTest(u.gear);
    CHECK(u.valid() && std::abs(u.gear.weight()-26.6f)<.0001f);
    for (int cell : {0, 2, 4, 12, 14}) u.gear.set(readyCount + cell, Motor);
    CHECK(u.stash.add(Satchel) && u.stash.add(Water, 4));
    CHECK(move(g, Satchel, store, mainCell(16)));
    CHECK(move(g, Water, store, carried(16, 1)));
    CHECK(!move(g, Water, store, carried(16, 2), 1) && g.problem == Problem::Overweight);
    CHECK(!move(g, Water, store, {P::Auto}) && g.problem == Problem::Overweight);
    // 59.1 kg plus the shards leaves exactly 324 g for 18 ribbons.
    CHECK(u.stash.add(LumenShard,24) && u.stash.add(VesperRibbon,54));
    CHECK(move(g,LumenShard,store,{P::Auto}));
    auto before=save(u);
    CHECK(!move(g,VesperRibbon,store,{P::Auto},19) && g.problem==Problem::Overweight);
    CHECK(save(u)==before);
    CHECK(move(g,VesperRibbon,store,{P::Auto}));
    CHECK(u.gear.count(VesperRibbon)==18 && u.stash[VesperRibbon]==36);
    CHECK(std::abs(u.gear.weight()-maxLoad)<.0001f);
    CHECK(!move(g,VesperRibbon,store,{P::Auto}) && g.problem==Problem::Overweight);
    restore(u);
}

void charge() {
    Game g;
    empty(g);
    auto &u = g.user[0];
    CHECK(u.stash.add(Lumen) && u.stash.add(Reservoir));
    CHECK(u.stash.add(LumenShard, 24) && u.stash.add(KiteSpark, 4));
    const auto before = total(g);
    CHECK(move(g, Lumen, store, equip));
    CHECK(u.gear.arms[Sling].charge == 12 && u.stash[LumenShard] == 12);
    CHECK(move(g, Reservoir, store, equip));
    CHECK(!move(g, KiteSpark, store, {P::Wear, Sling}));
    CHECK(!move(g, LumenShard, store, {P::Wear, Sling}, 9));
    CHECK(move(g, LumenShard, store, {P::Wear, Sling}));
    CHECK(u.gear.arms[Sling].charge == 20 && u.stash[LumenShard] == 4);
    restore(u);
    CHECK(move(g, Reservoir, {P::Mount, mount(Sling, 1)}, store));
    CHECK(u.gear.arms[Sling].charge == 12 && u.stash[LumenShard] == 12);
    CHECK(move(g, Lumen, {P::Wear, Sling}, store));
    CHECK(!u.gear.arms[Sling].charge && u.stash[LumenShard] == 12 && total(g) == before);
    CHECK(u.stored.kitAt(Pockets::storeKey(Lumen)).charge == 12);
}

void raid(bool extract) {
    Game g;
    empty(g);
    auto &u = g.user[0];
    u.gear.arms[Sling].frame = Lumen;
    CHECK(u.stash.add(Satchel) && u.stash.add(LumenShard, 24));
    CHECK(u.stash.add(Bandage, 4) && u.stash.add(Pearl, 5));
    CHECK(move(g, LumenShard, store, stored(Satchel, 2)));
    CHECK(move(g, Bandage, store, stored(Satchel, 3)));
    CHECK(move(g, Satchel, store, mainCell(0)));
    CHECK(move(g, Pearl, store, mainCell(2)));
    const auto start = total(g);
    CHECK(g.command(0, {Op::Deploy}) && total(g) == start);
    for (int id = clients; id < actors; ++id) g.a[id].hp = 0;
    auto &player = g.p[0];
    CHECK(!player.energy() && !player.reserve());
    CHECK(!g.command(0, {Op::Reload}) && g.problem == Problem::NoAmmo);
    CHECK(move(g, LumenShard, carried(0, 2), {P::Cell, 0}, 10));
    CHECK(g.command(0, {Op::Reload}));
    CHECK(!move(g, LumenShard, {P::Cell, 0}, {P::Ground}) && g.problem == Problem::Busy);
    for (int t = 0; t < 150 && player.reload; ++t) g.step();
    CHECK(player.energy() == 10 && !player.reserve() && total(g) == start);
    CHECK(move(g, LumenShard, carried(0, 2), {P::Ground}, 3));
    CHECK(move(g, Bandage, carried(0, 3), {P::Ground}, 2));
    CHECK(player.opened<0 && !g.command(0,{Op::Take,LumenShard}));
    CHECK(g.command(0,{Op::Inspect,int(g.loot.size())-1}));
    Snapshot snapshot;
    CHECK(decodeSnapshot(encodeSnapshot(g, 0), snapshot));
    CHECK(snapshot.inspected[LumenShard] == 3 && snapshot.inspected[Bandage] == 2);
    CHECK(units(snapshot.carried, carried(0, 2)) == 11);
    CHECK(g.command(0, {Op::Take,LumenShard}) && total(g) == start);
    CHECK(!player.gear.ready(Bandage) && g.loot[player.opened].bag[Bandage]==2);
    CHECK(g.command(0, {Op::Take,Bandage}) && total(g) == start);
    CHECK(player.reserve() == 3 && player.gear.ready(Bandage) == 2);
    if (extract) {
        g.settle(0, true);
        CHECK(u.gear.arms[Sling].charge == 10 && u.gear.count(LumenShard) == 3);
        CHECK(units(u.stored, stored(Satchel, 2)) == 11 && u.stash[Pearl] == 5);
    } else {
        CHECK(g.command(0, {Op::Abandon}));
        auto &body = g.loot.back();
        CHECK(body.bag[LumenShard] == 3 && body.bag[Courier] == 1);
        CHECK(!body.bag[Pearl] && units(body.packs,stored(Courier,2))==5);
        CHECK(body.packs.kitAt(Pockets::storeKey(Lumen)).charge == 10);
        CHECK(units(body.packs,nested(body.packs,stored(Courier,0),2))==11 && body.packs.valid(body.bag));
    }
    restore(u);
    CHECK(total(g) == start);
}

void consumption() {
    Game g;
    empty(g);
    auto &gear = g.user[0].gear;
    gear.set(0, Water, false, 0, 2);
    gear.set(1, Ration, false, 0, 3);
    gear.set(2, Cell);
    CHECK(g.command(0, {Op::Deploy}));
    auto &b = g.p[0];
    b.water = b.food = 12;
    CHECK(g.command(0, {Op::Use, Water}) && b.gear.count(Water) == 1);
    CHECK(g.command(0, {Op::Quick, 3}) && b.gear.ready(Ration) == 2);
    CHECK(g.command(0, {Op::Use, Cell}) && b.gear.units(2) == 18 && b.gear.cells[2] == LumenShard);
    b.food = 100;
    CHECK(!g.command(0, {Op::Quick, 3}) && b.gear.ready(Ration) == 2);
}

void trading(Item k) {
    Game g;
    empty(g);
    auto &seller = g.user[0];
    auto &buyer = g.user[1];
    buyer.emptyStash();
    // Reserve two real squares per runner. Leave the seller room for
    // the payment even when every merchandise square is occupied.
    CHECK(seller.stash.putStack(Credits,500,seller.stash.capacity()-3));
    CHECK(seller.stash.putStack(Credits,400,seller.stash.capacity()-2));
    CHECK(buyer.stash.add(Credits,1000));
    int cap = maxStack(k), lot = stockLot(k), cost = sold(k) ? g.lotPrice(k) : 0;
    if (sold(k)) {
        if(!unlocked(k,0)){
            CHECK(!g.command(0,{Op::Buy,k,stockist(k)}) && g.problem==Problem::Locked);
            CHECK(seller.stash[Credits]==900 && !seller.stash[k]);
            seller.done=buyer.done=jobMask;
            seller.syncStash();buyer.syncStash();
        }
        CHECK(g.command(0, {Op::Buy, k, stockist(k)}));
    }
    else CHECK(seller.stash.add(k, lot));
    CHECK(seller.stash[k] == lot && seller.stash[Credits] == 900 - cost);
    CHECK(seller.stash.add(k, cap - lot) && seller.stash.putStack(k, cap - 1, seller.stash.capacity() - 1));
    Slot last{P::Store, k, uint32_t(seller.stash.capacity())};
    const int ask = 57;
    const auto snapshot = save(seller);
    CHECK(!g.command(0, {Op::List, k, ask, last, {}, 0, uint8_t(cap)}));
    CHECK(save(seller) == snapshot && g.orders.empty());
    if(k==MatMarrow) {
        CHECK(!items[k].value && !g.command(0, {Op::List, k, ask, last}));
        CHECK(!g.command(0,{Op::Sell,k}) && save(seller)==snapshot && g.orders.empty());
        return;
    }
    CHECK(g.command(0, {Op::List, k, ask, last}));
    CHECK(g.orders.size() == 1 && g.orders.front().quantity == cap - 1);
    CHECK(!seller.stash.unitsAt(seller.stash.capacity() - 1) && seller.stash.unitsAt(0) == cap);
    int order = g.orders.front().id;
    CHECK(!g.command(0, {Op::Purchase, order}) && !g.command(1, {Op::Cancel, order}));
    CHECK(g.command(0, {Op::Cancel, order}) && seller.stash[k] == cap * 2 - 1);
    CHECK(g.orders.empty() && seller.stash[Credits] == 900 - cost);

    // An order cannot partially arrive if only a few units fit. Neither
    // credits nor the listing change on a failed purchase or cancellation.
    CHECK(g.command(0, {Op::List, k, ask, pile(seller.stash, k)}));
    CHECK(g.orders.size() == 1 && g.orders.front().quantity == cap);
    order = g.orders.front().id;
    int full = cap * (seller.stash.capacity()-2);
    CHECK(buyer.stash.add(k, full - 1));
    CHECK(seller.stash.add(k, full - 1 - seller.stash[k]));
    auto a = save(seller), b = save(buyer);
    CHECK(!g.command(0, {Op::Cancel, order}));
    CHECK(!g.command(1, {Op::Purchase, order}));
    CHECK(save(seller) == a && save(buyer) == b && g.orders.size() == 1);
    CHECK(buyer.stash.pullStack(k, cap - 1));
    CHECK(g.command(1, {Op::Purchase, order}) && g.orders.empty());
    CHECK(buyer.stash[k] == full && buyer.stash[Credits] == 1000 - ask);
    CHECK(seller.stash[k] == full - 1 && seller.stash[Credits] == 900 - cost + ask);
    CHECK(!g.command(1, {Op::Purchase, order}));
    int payout = g.traderOffer(2,k, 0, cap);
    CHECK(!g.command(1, {Op::Sell, k, payout+1, last,{},0,0,None,2}) && g.problem==Problem::QuoteChanged);
    CHECK(buyer.stash[k]==full && buyer.stash[Credits]==1000-ask);
    // A high-value sale may pay more than the space in the existing
    // cash stacks and the single square freed by selling this item.
    if (payout>ask+maxStack(Credits)) {
        const auto before=save(buyer);
        CHECK(!g.command(1, {Op::Sell, k, payout, last,{},0,0,None,2}) && g.problem==Problem::NoRoom);
        CHECK(save(buyer)==before);
        const int clear=(payout-ask-1)/maxStack(Credits)*cap;
        CHECK(buyer.stash.pullStack(k,clear));
        full-=clear;
    }
    CHECK(g.command(1, {Op::Sell, k, payout, last,{},0,0,None,2}));
    CHECK(buyer.stash[k] == full - cap && buyer.stash[Credits] == 1000 - ask + payout);
    restore(seller);
    restore(buyer);
}

void mixedTransfers() {
    Game g;
    empty(g, Hauler);
    auto &u = g.user[0];
    // Three stacks of every resource now require the extended stash.
    u.done=jobMask;
    u.shelves=paidShelves;
    u.syncStash();
    u.gear.worn[Rig - Head] = Webbing;
    CHECK(u.stash.add(Satchel, 3) && u.stash.add(Survey));
    for (int k = 0; k < Count; ++k)
        if (isStackable(k) && !raidOnly(k)) CHECK(u.stash.add(k, 2 * maxStack(k) + 1));
    CHECK(move(g, Satchel, store, stored(Survey, 0)));
    CHECK(move(g, Satchel, store, mainCell(0)));
    CHECK(move(g, Satchel, store, carried(0, 0)));
    const auto start = total(g);
    std::mt19937 rng(1986);
    auto choose = [&](int n) { return int(rng() % n); };
    int accepted = 0;
    for (int i = 0; i < 2000; ++i) {
        vector<std::pair<Item, Slot>> choices;
        auto offer = [&](Item k, Slot s) {
            if (isStackable(k)) choices.emplace_back(k, s);
        };
        for (int j = 0; j < storeSize; ++j)
            offer(u.stash.stackAt(j), {P::Store, u.stash.owner(j), uint32_t(j + 1)});
        for (int j = 0; j < cellCount; ++j) offer(u.gear.cells[j], {P::Cell, j});
        auto offerPacks = [&](const Pockets &p, P place) {
            for (const auto &[key, grid] : p.nodes)
                for (int j = 0; j < grid.capacity(); ++j) offer(grid.cells[j], {place, j, key});
        };
        offerPacks(u.stored, P::StoredBag);
        offerPacks(u.packed, P::CarriedBag);
        CHECK(!choices.empty());
        auto [k, source] = choices[choose(int(choices.size()))];
        Slot targets[] = {store, {P::Auto}, {P::Cell, choose(cellCount)}, {P::Store, choose(storeSize)},
                          stored(Survey, choose(18)), carried(0, choose(6)),
                          nested(u.stored, stored(Survey, 0), choose(6)),
                          nested(u.packed, carried(0, 0), choose(6))};
        accepted += move(g, k, source, targets[choose(8)], choose(2) ? 1 + choose(maxStack(k) + 1) : 0);
        if (i % 100 == 0) {
            CHECK(g.command(0, {Op::Sort, 0, -1}));
            restore(u);
            CHECK(total(g) == start);
        }
    }
    CHECK(accepted > 300 && accepted < 1700 && total(g) == start);
}
} // namespace

int main() {
    try {
        for (Item k : kinds) {
            stackChoices(k);
            nestedBags(k);
            fullStorage(k);
        }
        compactAndReject();
        individualBags();
        for (Item k : {Shell, Visor, Weave, Carapace}) swappedArmour(k);
        swappedPacks();
        for (int k = 0; k < Count; ++k) {
            if (!isStackable(k) || raidOnly(k)) continue;
            anyStack(Item(k));
            if (k!=Credits) trading(Item(k));
        }
        overweight();
        charge();
        raid(true);
        raid(false);
        consumption();
        mixedTransfers();
        std::cout << "Nested storage, stack trading, settlement and 2000 mixed transfers passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
