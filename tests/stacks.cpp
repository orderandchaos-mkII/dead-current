#include "gear.hpp"
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>

using namespace dc;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(                                \
    std::string(__func__) + ":" + std::to_string(__LINE__) + " " #expr); } while (false)

namespace {
constexpr Item kinds[] = {LumenShard, VesperRibbon, KiteSpark};
bool same(const Bag &a, const Bag &b) {
    return a == b && a.places == b.places && a.stacks == b.stacks && a.upper==b.upper;
}
void checkGrid(const Bag &bag) {
    CHECK(bag.validLayout());
    std::array<int, Count> total{}, stacks{};
    int lastRow = 0;
    for (int pos = 0; pos < storeSize; ++pos) {
        int owner = bag.owner(pos);
        if (owner >= 0) lastRow = pos / storeWidth + 1;
        if (!isStackable(owner)) {
            CHECK(bag.stackAt(pos) == None && !bag.unitsAt(pos));
            continue;
        }
        Item k = bag.stackAt(pos);
        int n = bag.unitsAt(pos);
        CHECK(isStackable(k) && k == owner && n > 0 && n <= maxStack(k));
        CHECK(bag.stackPos(k, pos + 1) == pos);
        if (!stacks[k]++) CHECK(pos == bag.anchor(k) && bag.stackPos(k) == pos);
        total[k] += n;
    }
    CHECK(lastRow == bag.rows());
    for (int i = 0; i < Count; ++i) {
        if (!isStackable(i)) continue;
        Item k = Item(i);
        CHECK(total[k] == bag[k] && stacks[k] == bag.stackCount(k));
        if (!total[k]) CHECK(bag.anchor(k) == -1 && bag.stackPos(k) == -1);
    }
}

void firstFit() {
    Bag bag{};
    CHECK(maxStack(LumenShard) == 24 && maxStack(VesperRibbon) == 54 && maxStack(KiteSpark) == 32);
    CHECK(bag.add(Hauler) && bag.place(Hauler, 0, false));
    CHECK(bag.add(LumenShard, 24 * 7 + 1));
    CHECK(bag.stackCount(LumenShard) == 8 && bag.stackPos(LumenShard) == 3);
    CHECK(bag.unitsAt(7) == 24 && bag.owner(8) == Hauler && bag.unitsAt(13) == 1);
    CHECK(bag.add(VesperRibbon, 55) && bag.stackPos(VesperRibbon) == 14);
    CHECK(bag.add(KiteSpark, 33) && bag.stackPos(KiteSpark) == 19);
    CHECK(bag.pullStack(LumenShard, 25) && bag.anchor(LumenShard) == 4 && bag.unitsAt(4) == 23);
    // Top off an existing stack before using the earlier gap.
    CHECK(bag.add(LumenShard, 25));
    CHECK(bag.unitsAt(4) == 24 && bag.unitsAt(13) == 24 && bag.unitsAt(3) == 1);
    CHECK(bag.take(LumenShard) && bag.anchor(LumenShard) == 4);
    CHECK(bag.stackPos(VesperRibbon, 5) < 0 && bag.stackPos(KiteSpark, UINT32_MAX) < 0);
    CHECK(bag.stackPos(Hauler) == -1 && !bag.stackCount(Hauler));
    checkGrid(bag);
}

void splitMerge(Item k) {
    const int cap = maxStack(k), end = storeSize - 1;
    Bag bag{};
    CHECK(bag.add(k, cap) && bag.place(k, end, true));
    CHECK(bag.rows() == storeRows && bag.stackPos(k, storeSize) == end);
    CHECK(bag.moveStack(k, 3, end, 10) && bag.moveStack(k, 2, 10, 0));
    CHECK(bag.unitsAt(10) == 1 && bag.unitsAt(0) == 2);
    Bag before = bag;
    CHECK(bag.arrange() && same(bag, before));
    CHECK(!bag.moveStack(k, 2, 10, end) && !bag.moveStack(k, 2, 0, 0));
    CHECK(!bag.pullStack(k, 3, 0) && !bag.putStack(k, 4, end));
    CHECK(!bag.putStack(k, cap + 1, 9) && same(bag, before));
    CHECK(bag.moveStack(k, 2, 0, end) && bag.anchor(k) == 10);
    CHECK(bag.pullStack(k, 1, end) && bag.unitsAt(end) == cap - 2);
    CHECK(bag.putStack(k, 1, 10) && bag.unitsAt(10) == 2);
    CHECK(bag.arrange(true) && bag.stackCount(k) == 1 && bag.unitsAt(0) == cap);
    CHECK(bag.rows() == 1 && bag.stackPos(k, storeSize) < 0);
    CHECK(bag.pullStack(k, cap) && !bag.slots() && !bag.rows());
    checkGrid(bag);
}

void mixedRun(bool samples) {
    Bag bag{};
    int units = 0;
    for (int i = 0; i < Count; ++i) {
        if(samples ? (!specimen(i) && !isStackable(i) && i!=Hauler && i!=Torch) : i>=ChoirLarynx)continue;
        bag[i] = isStackable(i) ? 3 : 1;
        units += bag[i];
    }
    CHECK(bag.arrange() && bag.slots() == units);
    for (int i = 0; i < Count; ++i) if(bag[i])CHECK(bag.owner(bag.anchor(i)) == i);
    checkGrid(bag);
    bag[LumenShard] = 49;
    bag[VesperRibbon] = 0;
    CHECK(bag.arrange() && bag.stackCount(LumenShard) == 3 && !bag.stackCount(VesperRibbon));
    bag[LumenShard] = 5;
    CHECK(bag.arrange() && bag.unitsAt(bag.anchor(LumenShard)) == 5);
    Bag before = bag;
    int p = bag.anchor(Hauler) + storeWidth + 1;
    CHECK(!bag.putStack(KiteSpark, 3, p) && !bag.moveStack(LumenShard, 2, bag.anchor(LumenShard), p));
    CHECK(!bag.moveStack(LumenShard, 1, bag.anchor(LumenShard), bag.anchor(KiteSpark)));
    CHECK(!bag.place(Torch, bag.anchor(KiteSpark), false) && same(bag, before));
    checkGrid(bag);
}

void mixed() { mixedRun(false); mixedRun(true); }

void capacity(Item k) {
    Bag bag{};
    int full = maxStack(k) * storeSize;
    CHECK(bag.add(k, full));
    CHECK(bag.stackCount(k) == storeSize && bag.rows() == storeRows);
    CHECK(bag.take(k));
    Bag before = bag;
    CHECK(!bag.add(k, 2) && !bag.add(Prism) && !bag.add(Hauler));
    CHECK(!bag.pullStack(k, full) && !bag.moveStack(k, 1, 0, 1));
    CHECK(same(bag, before));
    CHECK(bag.add(k) && bag.pullStack(k, maxStack(k), 8) && bag.add(Prism));
    CHECK(bag.owner(8) == Prism && !bag.add(k));
    checkGrid(bag);
    bag[k] = std::max(full+1,int(UINT16_MAX));
    before = bag;
    CHECK(!bag.arrange() && same(bag, before));
    CHECK(!bag.arrange(true) && same(bag, before));
}

void rolledLoot(Item k) {
    Bag bag{};
    const int cap = maxStack(k);
    CHECK(bag.putStack(k, 1, storeSize - 1));
    bag[k] += cap;
    CHECK(bag.arrange() && bag.stackCount(k) == 2);
    CHECK(bag.unitsAt(storeSize - 1) == cap && bag.unitsAt(0) == 1);
    CHECK(bag.stackAt(0) == k && bag.anchor(k) == 0);
    CHECK(bag.stacks[0] == (((int(k)&127) << 8) | 1) && (bag.upper[0]&1)==(int(k)>>7));
    CHECK(bag.take(k) && bag.stackCount(k) == 1 && bag.anchor(k) == storeSize - 1);
    CHECK(bag.moveStack(k, 1, storeSize - 1, 6));
    auto split = bag;
    CHECK(bag.arrange() && same(bag, split));
    CHECK(bag.arrange(true) && bag.stackCount(k) == 1 && bag.unitsAt(0) == cap);
    checkGrid(bag);
}

void fragmented() {
    Bag bag{};
    for (int p = 0; p < storeSize; p += 2)
        CHECK(bag.putStack(KiteSpark, 1 + p % 7, p));
    int units = bag[KiteSpark];
    CHECK(bag.add(Hauler) && bag.stackCount(KiteSpark) == storeSize / 2);
    int index = 0;
    for (int p = 0; p < storeSize; ++p)
        if (bag.stackAt(p) == KiteSpark) {
            CHECK(bag.unitsAt(p) == 1 + index % 7);
            index += 2;
        }
    checkGrid(bag);
    CHECK(bag.arrange(true) && bag[KiteSpark] == units);
    CHECK(bag.stackCount(KiteSpark) == (units + 31) / 32);
    checkGrid(bag);
}

void invalid() {
    Bag bag{};
    CHECK(bag.add(KiteSpark, 3) && bag.add(Cable));
    const auto before = bag;
    for (int n : {std::numeric_limits<int>::min(), -2, storeSize, std::numeric_limits<int>::max()}) {
        CHECK(bag.stackAt(n) == None && bag.unitsAt(n) == 0 && bag.owner(n) == -1);
        CHECK(!bag.putStack(KiteSpark, 1, n) && !bag.pullStack(KiteSpark, 1, n));
        CHECK(!bag.moveStack(KiteSpark, 1, n, 1) && !bag.moveStack(KiteSpark, 1, 0, n));
        CHECK(!bag.putStack(KiteSpark, n, 1) && !bag.pullStack(KiteSpark, n));
    }
    CHECK(!bag.putStack(KiteSpark, 0) && !bag.pullStack(KiteSpark, 0));
    CHECK(!bag.putStack(None, 1) && !bag.pullStack(Torch, 1) && !bag.moveStack(None, 1, -1, 1));
    CHECK(same(bag, before));
    for (int code : {int(KiteSpark) << 8, (int(Prism) << 8) | 1, (int(KiteSpark) << 8) | 33, 65535}) {
        auto damaged = bag;
        damaged.stacks[22] = uint16_t(code);
        CHECK(!damaged.validLayout());
    }
    auto damaged = bag;
    ++damaged[KiteSpark];
    CHECK(!damaged.validLayout());
    damaged = bag;
    damaged.places[KiteSpark] |= 512;
    CHECK(!damaged.validLayout());
    damaged = bag;
    damaged.places[Cable] = 1;
    CHECK(!damaged.validLayout());
}

void conservation() {
    Bag bag{};
    CHECK(bag.add(Hauler) && bag.add(Cable) && bag.arrange());
    std::array<int, Count> expected{};
    std::vector<Item> stock;
    for (int i = 0; i < Count; ++i)
        if (isStackable(i)) stock.push_back(Item(i));
    std::mt19937 random(79);
    for (int i = 0; i < 5000; ++i) {
        const Bag before = bag;
        Item k = stock[random() % stock.size()];
        int n = int(random() % (maxStack(k) + 3)) + 1;
        int src = random() % 2 ? bag.stackPos(k) : int(random() % storeSize);
        int dst = int(random() % storeSize);
        bool ok;
        switch (random() % 7) {
        case 0: case 1: case 2:
            ok = bag.putStack(k, n, random() % 2 ? dst : -1);
            if (ok) expected[k] += n;
            break;
        case 3: case 4:
            ok = bag.pullStack(k, n, src);
            if (ok) expected[k] -= n;
            break;
        case 5: ok = bag.moveStack(k, n, src, dst); break;
        default: ok = bag.arrange(random() % 3 == 0); break;
        }
        if (!ok) CHECK(same(before, bag));
        for (Item item : stock) CHECK(bag[item] == expected[item]);
        CHECK(bag[Hauler] == 1 && bag[Cable] == 1);
        if (i % 25 == 0) checkGrid(bag);
    }
    checkGrid(bag);
}
} // namespace

int main() {
    try {
        firstFit();
        for (Item k : kinds) splitMerge(k);
        splitMerge(Credits);
        for (int i = 0; i < Count; ++i) if (isStackable(i)) {
            capacity(Item(i));
            rolledLoot(Item(i));
        }
        mixed();
        fragmented();
        invalid();
        conservation();
        std::cout << "Stack limits, splits, sorting, full containers and 5000 transfers passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
