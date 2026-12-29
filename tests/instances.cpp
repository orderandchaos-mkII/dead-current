#include "gear.hpp"
#include <iostream>
#include <random>
#include <stdexcept>

using namespace dc;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error( \
    std::string(__func__) + ":" + std::to_string(__LINE__) + " " #expr); } while (false)

namespace {
bool same(const Bag &a, const Bag &b) {
    return a == b && a.places == b.places && a.stacks == b.stacks && a.upper==b.upper;
}

// Expand each shape independently of the game's mask and hit test.
void check(const Bag &b) {
    CHECK(b.validLayout());
    std::array<int, storeSize> items{}, copies{};
    items.fill(-1);
    copies.fill(-1);
    int rows = 0;
    for (int i = 0; i < Count; ++i) {
        Item k = Item(i);
        if (isStackable(k)) {
            int total = 0;
            for (int p = 0; p < storeSize; ++p) if (b.stackAt(p) == k) {
                CHECK(items[p] == -1);
                if (!total) CHECK(b.anchor(k) == p);
                total += b.unitsAt(p);
                items[p] = k;
                copies[p] = 0;
            }
            CHECK(total == b[k]);
            continue;
        }
        for (int c = 0; c < b[k]; ++c) {
            int p = b.anchor(k, c);
            bool turn = b.turned(k, c);
            auto s = footprint(k, turn);
            CHECK(p >= 0 && p % storeWidth + s.w <= storeWidth && p / storeWidth + s.h <= storeRows);
            CHECK(!b.unitsAt(p) && b.stackAt(p) == None);
            if (c) CHECK(b.stacks[p] == ((((int(k)&127) | (turn ? 128 : 0)) << 8) | c) && b.recordedType(p)==k);
            for (int y = 0; y < s.h; ++y)
                for (int x = 0; x < s.w; ++x) {
                    int pos = p + x + y * storeWidth;
                    CHECK(items[pos] == -1);
                    items[pos] = k;
                    copies[pos] = c;
                }
        }
        CHECK(b.anchor(k, b[k]) == -1);
    }
    for (int p = 0; p < storeSize; ++p) {
        CHECK(items[p] == b.owner(p) && copies[p] == b.copyAt(p));
        if (items[p] >= 0) rows = p / storeWidth + 1;
    }
    CHECK(b.rows() == rows);
    Bag copy = b;
    CHECK(copy.arrange() && same(b, copy));
}

void copies() {
    Bag b{};
    CHECK(b.add(Survey, 4) && b.add(Water, 3));
    const int end = storeSize - storeWidth - 3;
    CHECK(b.place(Survey, end, true, 3));
    CHECK(b.owner(storeSize - 1) == Survey && b.copyAt(storeSize - 1) == 3);
    CHECK(b.place(Survey, end - 1, true, 3)); // Move across its own footprint.
    CHECK(b.place(Survey, end, true, 3));
    CHECK(b.place(Survey, 160, false, 2));
    const Bag before = b;
    CHECK(!b.place(Survey, end, true, 1));
    CHECK(!b.place(Survey, 161, true, 3));
    CHECK(!b.putStack(Water, 1, storeSize - 1));
    CHECK(!b.moveStack(Water, 1, b.anchor(Water), storeSize - 1));
    CHECK(!b.place(Survey, end + 1, true, 3));
    CHECK(!b.take(Survey, 4) && !b.take(Survey, -2) && same(before, b));
    CHECK(b.take(Survey, 1));
    CHECK(b.anchor(Survey, 1) == end && b.turned(Survey, 1));
    CHECK(b.anchor(Survey, 2) == 160 && b.anchor(Survey) == before.anchor(Survey));
    CHECK(b.owner(before.anchor(Survey, 1)) == -1);
    check(b);
    CHECK(b.take(Survey, 0) && b.anchor(Survey) == 160 && !b.turned(Survey));
    CHECK(b.take(Survey, 0) && b.anchor(Survey) == end && b.turned(Survey));
    CHECK(b.copyAt(storeSize - 1) == 0 && !b.stacks[end]);
    CHECK(b.take(Survey) && !b[Survey] && !b.places[Survey]);
    CHECK(b.copyAt(-1) == -1 && b.copyAt(storeSize) == -1);
    check(b);
}

void fullGrid() {
    Bag b{};
    CHECK(b.add(Prism, storeSize));
    CHECK(b.copyAt(storeSize - 1) == 255 && b.anchor(Prism, 255) == storeSize - 1);
    check(b);
    Bag before = b;
    CHECK(!b.add(Prism) && !b.add(KiteSpark) && !b.add(Shell) && same(b, before));
    CHECK(b.take(Prism, 0) && b.anchor(Prism) == storeSize - 1);
    CHECK(b.add(KiteSpark, 32) && b.anchor(KiteSpark) == 0 && b.copyAt(0) == 0);
    CHECK(b.take(Prism) && b.owner(254) < 0 && b.owner(255) == Prism);
    check(b);
    b = {};
    CHECK(b.add(Lumen, 32));
    check(b);
    before = b;
    CHECK(!b.add(Torch) && same(b, before));
    b = {};
    CHECK(b.add(Hauler, 20));
    before = b;
    CHECK(!b.add(Hauler) && same(b, before));
    check(b);
}

void malformed() {
    Bag b{};
    CHECK(b.add(Shell, 3) && b.add(KiteSpark, 4));
    const int p = b.anchor(Shell, 1);
    auto fail = [&](Bag test) { CHECK(!test.validLayout()); };
    Bag bad = b;
    bad.stacks[b.anchor(Shell, 2)] = b.stacks[p]; // Duplicate with a missing ordinal.
    fail(bad);
    bad = b;
    bad.stacks[p] = 0;
    fail(bad);
    bad = b;
    bad.stacks[p] = (int(Shell) << 8) | 3;
    fail(bad);
    bad = b;
    std::swap(bad.stacks[p], bad.stacks[b.anchor(Shell) + 1]);
    fail(bad);
    bad = b;
    std::swap(bad.stacks[p], bad.stacks[storeSize - 1]);
    fail(bad);
    bad = b;
    bad.stacks[b.anchor(KiteSpark)] |= 0x8000;
    fail(bad);
    bad = b;
    bad.places[Shell] = p + 1;
    fail(bad);
    bad = b;
    bad.places[Shell] = 0;
    fail(bad);
    bad = b;
    bad.stacks[storeSize - 1] = 0xff02;
    fail(bad);
    bad = b;
    bad[Shell] = UINT16_MAX;
    fail(bad);
    const auto before = bad;
    CHECK(!bad.arrange() && !bad.arrange(true) && same(before, bad));
}

void rolledLoot() {
    Bag b{};
    CHECK(b.add(Survey) && b.place(Survey, 200, true));
    CHECK(b.putStack(Bandage, 1, 120));
    b[Survey] += 2;
    b[Shell] = 2;
    b[Bandage] += 8;
    CHECK(!b.validLayout() && b.arrange());
    CHECK(b.anchor(Survey) == 200 && b.turned(Survey));
    CHECK(b.unitsAt(120) == 4 && b.stackCount(Bandage) == 3);
    CHECK(b.moveStack(Bandage, 2, 120, 250));
    CHECK(b.add(Courier, 2) && b.stackCount(Bandage) == 4);
    CHECK(b.anchor(Survey) == 200 && b.turned(Survey));
    check(b);
    CHECK(b.arrange(true) && b.stackCount(Bandage) == 3);
    check(b);
}

void randomPlacement() {
    std::mt19937 rng(1986);
    auto pick = [&](int n) { return int(rng() % n); };
    const Item kinds[] = {Shell, Survey, Trauma, NightGlass, Motor, Hauler, Prism, Lumen, Vesper, Water, VesperRibbon};
    Bag b{};
    for (int trial = 0; trial < 3000; ++trial) {
        const auto before = b;
        Item k = kinds[pick(int(std::size(kinds)))];
        int count = b[k];
        int copy = count && !isStackable(k) ? pick(count) : 0;
        bool success;
        switch (pick(6)) {
        case 0: case 1: success = b.add(k); break;
        case 2: success = b.take(k, copy); break;
        case 3: success = b.arrange(true); break;
        default: {
            int p = pick(storeSize);
            bool rotated = pick(2);
            success = b.place(k, p, rotated, copy);
            break;
        }
        }
        if (!success) CHECK(same(b, before));
        if (trial % 10 == 0) check(b);
    }
    check(b);
}
} // namespace

int main() {
    try {
        copies();
        fullGrid();
        malformed();
        rolledLoot();
        randomPlacement();
        std::cout << "Equipment footprints, copy selection, rollback and 3000 placements passed\n";
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
