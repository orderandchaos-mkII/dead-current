#include "gear.hpp"

namespace dc {
namespace {
bool within(int p, Size s, int width, int height) {
    return p >= 0 && p < width * height && p % width + s.w <= width && p / width + s.h <= height;
}
bool covers(int origin, Size s, int point, int width) {
    return origin >= 0 && point >= origin && point % width >= origin % width &&
           point % width < origin % width + s.w && point / width < origin / width + s.h;
}
constexpr bool stackDefinitionsFit() {
    for (int k = 0; k < Count; ++k)
        if (isStackable(k) && (maxStack(k) > 511 || footprint(Item(k)).w != 1 || footprint(Item(k)).h != 1))
            return false;
    return true;
}
static_assert(stackDefinitionsFit());
constexpr bool inStore(int pos) { return pos >= 0 && pos < storeSize; }
// Stacks are always 1x1. They can use the rotation bit as the ninth
// quantity bit without changing any existing item IDs or equipment copies.
constexpr uint16_t rotation = 0x8000;
uint16_t encode(Item k, int units) {
    return units ? uint16_t(((int(k) & 127) << 8) | (units & 255) | ((units & 256) << 7)) : 0;
}
int stackUnits(uint16_t raw) { return (raw & 255) + ((raw & rotation) ? 256 : 0); }
constexpr int longestSide() {
    int side = 1;
    for (int k = 0; k < Count; ++k) {
        auto s = footprint(Item(k));
        side = std::max(side, std::max(s.w, s.h));
    }
    return side;
}
static_assert(Count <= 255 && storeSize <= 256 && storeSize%8==0 && storeWidth <= 8);
uint16_t position(int pos, bool turn) { return uint16_t((pos + 1) | (turn ? 512 : 0)); }
int extraAnchor(const Bag &bag, Item k, int copy) {
    if (copy <= 0 || copy >= storeSize) return -1;
    const auto wanted = encode(k, copy);
    for (int p = 0; p < storeSize; ++p)
        if ((bag.stacks[p] & ~rotation) == wanted && bag.recordedType(p)==k) return p;
    return -1;
}
struct Hit { int item = -1, copy = -1; };
Hit identify(const Bag &bag, int pos) {
    if (!inStore(pos)) return {};
    if (Item k = bag.stackAt(pos); k != None) return {k, 0};
    for (int k = 0; k < Count; ++k) {
        if (!bag.places[k] || isStackable(k) || !bag[k]) continue;
        if (covers(bag.anchor(k), footprint(Item(k), bag.turned(k)), pos, storeWidth)) return {k, 0};
    }
    // An additional anchor must be at most one footprint up and left.
    // Never scan all duplicate ordinals to hit-test a single UI cell.
    const int x = pos % storeWidth, y = pos / storeWidth;
    constexpr int span = longestSide() - 1;
    for (int row = y; row >= std::max(0, y - span); --row)
        for (int col = x; col >= std::max(0, x - span); --col) {
            const int anchor = row * storeWidth + col;
            const auto entry = bag.stacks[anchor];
            if (!entry) continue;
            Item k = bag.recordedType(anchor);
            if (!isItem(k) || isStackable(k)) continue;
            if (covers(anchor, footprint(k, entry & rotation), pos, storeWidth))
                return {k, entry & 255};
        }
    return {};
}
void updateAnchor(Bag &bag, Item k) {
    bag.places[k] = 0;
    for (int p = 0; p < storeSize; ++p)
        if (bag.stackAt(p) == k) {
            bag.places[k] = uint16_t(p + 1);
            return;
        }
}

// A temporary occupancy mask accounts for every covered square. Ordinals
// are indexed cumulatively so even a store full of single-cell copies
// needs only one fixed array of 256 flags and no heap allocation.
struct Layout {
    Bag output{};
    std::array<uint8_t, storeRows> rows{};
    std::array<bool, storeSize> placed{};
    std::array<int, Count> base{}, left{};
    int cursor = 0, largest = 0;

    bool begin(const Bag &source) {
        if(!source.rowLimit || source.rowLimit>storeRows)return false;
        output.rowLimit=source.rowLimit;
        int area = 0, offset = 0;
        for (int k = 0; k < Count; ++k) {
            if (source[k]<0 || source[k]>storeSize*maxStack(k)) return false;
            output[k] = source[k];
            left[k] = source[k];
            if (isStackable(k)) area += (source[k] + maxStack(k) - 1) / maxStack(k);
            else {
                const int cells = footprint(Item(k)).area();
                area += source[k] * cells;
                if (source[k]) largest = std::max(largest, cells);
                base[k] = offset;
                offset += source[k];
            }
        }
        return area <= output.capacity();
    }
    bool occupied(int p) const { return rows[p / storeWidth] & (1u << (p % storeWidth)); }
    int freeCell() {
        while (cursor < output.capacity() && occupied(cursor)) ++cursor;
        return cursor < output.capacity() ? cursor++ : -1;
    }
    bool claim(int p, Size s) {
        if (!within(p, s, storeWidth, output.rowLimit)) return false;
        const uint8_t bits = uint8_t(((1u << s.w) - 1) << (p % storeWidth));
        const int row = p / storeWidth;
        for (int dy = 0; dy < s.h; ++dy)
            if (rows[row + dy] & bits) return false;
        for (int dy = 0; dy < s.h; ++dy) rows[row + dy] |= bits;
        return true;
    }
    bool gear(Item k, int copy, int p, bool turn) {
        const int index = base[k] + copy;
        if (copy >= output[k] || placed[index] || !claim(p, footprint(k, turn))) return false;
        placed[index] = true;
        --left[k];
        if (copy) output.record(p,k,copy,turn);
        else output.places[k] = position(p, turn);
        return true;
    }
    bool stack(Item k, int n, int p) {
        if (!n || n > left[k] || n > maxStack(k) || !claim(p, {1, 1})) return false;
        output.record(p,k,n);
        if (!output.places[k] || output.places[k] > p + 1) output.places[k] = uint16_t(p + 1);
        left[k] -= n;
        return true;
    }
    bool read(const Bag &source, bool strict) {
        for (int i = 0; i < Count; ++i) {
            if (isStackable(i) || !source.places[i]) continue;
            if (!source[i] && !strict) continue;
            if (source.places[i] >= 1024 ||
                !gear(Item(i), 0, source.anchor(i), source.turned(i))) return false;
        }
        for (int p = 0; p < storeSize; ++p) {
            auto raw = source.stacks[p];
            Item k = source.recordedType(p);
            if (!raw) {
                if (strict && int(k)>=128) return false; // Stray high bit in an empty cell.
                continue;
            }
            if (!isItem(k)) return false;
            int n = isStackable(k) ? stackUnits(raw) : raw & 255;
            if (!n) return false;
            if (isStackable(k)) {
                if (n > maxStack(k)) return false;
                // Direct writes to totals may shrink or remove a stack.
                if (!strict) n = std::min(n, left[k]);
                if (n && !stack(k, n, p)) return false;
            } else {
                if (!strict && n >= source[k]) continue;
                if (!gear(k, n, p, raw & rotation)) return false;
            }
        }
        if (strict) {
            for (int k = 0; k < Count; ++k)
                if (left[k] || output.places[k] != source.places[k]) return false;
        }
        return true;
    }
    bool packGear() {
        for (int area = largest; area > 0; --area)
            for (int i = 0; i < Count; ++i) {
                Item k = Item(i);
                if (isStackable(k) || !left[k] || footprint(k).area() != area) continue;
                int start = 0;
                for (int c = 0; c < output[k]; ++c) {
                    if (placed[base[k] + c]) continue;
                    // No earlier square can become available during this pass.
                    while (start < output.capacity()) {
                        int p = start++;
                        if (!occupied(p) && (gear(k, c, p, false) || gear(k, c, p, true))) break;
                    }
                    if (!placed[base[k] + c]) return false;
                }
            }
        return true;
    }
    bool fillStacks() {
        for (int p = 0; p < storeSize; ++p) {
            Item k = output.stackAt(p);
            if (k == None || !left[k]) continue;
            int n = std::min(left[k], maxStack(k) - output.unitsAt(p));
            output.record(p,k,output.unitsAt(p) + n);
            left[k] -= n;
        }
        for (int k = 0; k < Count; ++k)
            while (left[k]) {
                if (!isStackable(k) || !stack(Item(k), std::min(left[k], maxStack(k)), freeCell())) return false;
            }
        return true;
    }
};
} // namespace

Item Bag::recordedType(int pos) const {
    const int high=(upper[pos/8]>>(pos%8))&1;
    return Item(((stacks[pos]&~rotation)>>8) | (high<<7));
}
void Bag::record(int pos, Item k, int units, bool turn) {
    const auto mask=uint8_t(1u<<(pos%8));
    if (units && int(k)>=128) upper[pos/8]|=mask;
    else upper[pos/8]&=~mask;
    stacks[pos]=units ? uint16_t(encode(k,units) | (turn ? rotation : 0)) : 0;
}
int Bag::copyAt(int pos) const { return identify(*this, pos).copy; }
int Bag::owner(int pos) const { return identify(*this, pos).item; }
int Bag::anchor(int k, int copy) const {
    if (!isItem(k) || copy < 0 || copy >= (*this)[k]) return -1;
    if (!copy) return (places[k] & 511) - 1;
    return isStackable(k) ? -1 : extraAnchor(*this, Item(k), copy);
}
bool Bag::turned(int k, int copy) const {
    if (!isItem(k) || copy < 0 || copy >= (*this)[k] || isStackable(k)) return false;
    if (!copy) return places[k] & 512;
    int pos = extraAnchor(*this, Item(k), copy);
    return pos >= 0 && (stacks[pos] & rotation);
}
Item Bag::stackAt(int pos) const {
    if (!inStore(pos)) return None;
    Item k = recordedType(pos);
    return isStackable(k) && stackUnits(stacks[pos]) ? k : None;
}
int Bag::unitsAt(int pos) const {
    return stackAt(pos) == None ? 0 : stackUnits(stacks[pos]);
}
int Bag::stackPos(Item k, uint32_t key) const {
    if (!isStackable(k) || key > storeSize) return -1;
    int pos = key ? int(key - 1) : anchor(k);
    return stackAt(pos) == k ? pos : -1;
}
int Bag::stackCount(Item k) const {
    if (!isStackable(k)) return 0;
    int n = 0;
    for (int p = 0; p < storeSize; ++p) n += stackAt(p) == k;
    return n;
}
bool Bag::add(int k, int n) {
    if (!isItem(k) || n < 0 || (*this)[k]<0 || n > storeSize*maxStack(k) - (*this)[k]) return false;
    if (!n) return true;
    if (isStackable(k)) return putStack(Item(k), n);
    Bag next = *this;
    next[k] += n;
    if (!next.arrange()) return false;
    *this = next;
    return true;
}
// Recovery may partially fit. Purchases and rewards use add instead, which
// commits the entire payment or leaves the destination unchanged.
int Bag::depositCredits(int amount) {
    if (amount<=0) return 0;
    if (add(Credits,amount)) return amount;
    int room=0;
    for (int i=0;i<capacity();++i) {
        if (stackAt(i)==Credits) room+=maxStack(Credits)-unitsAt(i);
        else if (owner(i)<0) room+=maxStack(Credits);
    }
    const int n=std::min(room,amount);
    return n && add(Credits,n) ? n : 0;
}
bool Bag::take(int k, int copy) {
    if (!isItem(k) || !(*this)[k] || copy < -1 || copy >= (*this)[k]) return false;
    if (isStackable(k)) return copy <= 0 && pullStack(Item(k), 1);
    const int last = (*this)[k] - 1;
    if (copy < 0) copy = last;
    int old = anchor(k, copy), tail = anchor(k, last);
    if (!inStore(old) || !inStore(tail)) return false;
    // Match Pockets' swap-with-last numbering. Only the ordinal changes
    // on the surviving last item, never its position or orientation.
    const bool turn = last && (stacks[tail] & rotation);
    if (copy) record(old,None,0);
    if (!copy) {
        places[k] = last ? position(tail, turn) : 0;
        if (last) record(tail,None,0);
    } else if (copy != last) record(tail,Item(k),copy,turn);
    --(*this)[k];
    return true;
}
bool Bag::putStack(Item k, int count, int pos) {
    if (!isStackable(k) || count <= 0 || (*this)[k]<0 || count > capacity() * maxStack(k) - (*this)[k] ||
        pos < -1 || pos >= capacity()) return false;
    Bag next = *this;
    if (pos >= 0) {
        // Honour the exact target without spilling into adjacent cells.
        if (count > maxStack(k) - unitsAt(pos) || (owner(pos) != -1 && stackAt(pos) != k)) return false;
        next.record(pos,k,unitsAt(pos)+count);
    }
    next[k] += count;
    if (!next.arrange() || (pos >= 0 && (next.stackAt(pos) != k || next.unitsAt(pos) != unitsAt(pos) + count)))
        return false;
    *this = next;
    return true;
}
bool Bag::pullStack(Item k, int count, int pos) {
    if (!isStackable(k) || count <= 0 || count > (*this)[k] || pos < -1 || pos >= storeSize) return false;
    if (pos >= 0 && (stackAt(pos) != k || unitsAt(pos) < count)) return false;
    Bag next = *this;
    int left = count;
    for (int p = pos < 0 ? 0 : pos; p < storeSize && left; ++p) {
        if (stackAt(p) != k) continue;
        int used = std::min(left, unitsAt(p));
        next.record(p,k,unitsAt(p)-used);
        left -= used;
    }
    if (left) return false;
    next[k] -= count;
    updateAnchor(next, k);
    *this = next;
    return true;
}
bool Bag::moveStack(Item k, int count, int from, int to) {
    if (!isStackable(k) || count <= 0 || from == to || stackAt(from) != k || !inStore(to) || to>=capacity() ||
        unitsAt(from) < count || count > maxStack(k) - unitsAt(to) ||
        (owner(to) != -1 && stackAt(to) != k)) return false;
    record(from,k,unitsAt(from)-count);
    record(to,k,unitsAt(to)+count);
    updateAnchor(*this, k);
    return true;
}
bool Bag::fitsAt(Item k, int pos, bool rotate, int copy) const {
    if (!isItem(k) || copy < 0 || copy >= storeSize || (copy && copy >= (*this)[k])) return false;
    Size size = footprint(k, rotate);
    if (!within(pos, size, storeWidth, rowLimit)) return false;
    if (isStackable(k))
        return !copy && (owner(pos) < 0 || (stackAt(pos) == k &&
               (anchor(k) == pos || unitsAt(anchor(k)) <= maxStack(k) - unitsAt(pos))));
    for (int y = 0; y < size.h; ++y)
        for (int x = 0; x < size.w; ++x) {
            auto hit = identify(*this, pos + y * storeWidth + x);
            if (hit.item >= 0 && (hit.item != k || hit.copy != copy)) return false;
        }
    return true;
}
bool Bag::place(Item k, int pos, bool rotate, int copy) {
    if (!isItem(k) || !(*this)[k] || !fitsAt(k, pos, rotate, copy)) return false;
    if (isStackable(k)) {
        int from = stackPos(k);
        return from == pos || moveStack(k, unitsAt(from), from, pos);
    }
    if (!copy) places[k] = position(pos, rotate);
    else {
        int old = anchor(k, copy);
        if (old >= 0) record(old,None,0);
        record(pos,k,copy,rotate);
    }
    return true;
}
bool Bag::arrange(bool sort) {
    Layout layout;
    if (!layout.begin(*this) || (!sort && !layout.read(*this, false))) return false;
    if (!layout.packGear()) {
        if (sort) return false;
        // Fragmentation can strand a larger item. Repack the equipment
        // before replacing each existing split stack with its exact count.
        const Bag previous = layout.output;
        layout = {};
        if (!layout.begin(*this) || !layout.packGear()) return false;
        for (int p = 0; p < storeSize; ++p) {
            Item k = previous.stackAt(p);
            if (k != None && !layout.stack(k, previous.unitsAt(p), layout.freeCell())) return false;
        }
    }
    if (!layout.fillStacks()) return false;
    *this = layout.output;
    return true;
}
bool Bag::validLayout() const {
    Layout layout;
    return layout.begin(*this) && layout.read(*this, true);
}
int Bag::rows() const {
    int count = 0;
    for (int i = 0; i < Count; ++i)
        if (places[i] && !isStackable(i))
            count = std::max(count, anchor(i) / storeWidth + footprint(Item(i), turned(i)).h);
    for (int p = 0; p < storeSize; ++p) {
        if (!stacks[p]) continue;
        Item k = recordedType(p);
        count = std::max(count, p / storeWidth + footprint(k, stacks[p] & rotation).h);
    }
    return count;
}
int Loadout::cargo() const {
    int n = 0;
    for (int i = readyCount; i < cellCount; i++)
        if (cells[i] != None) n += footprint(cells[i]).area();
    return n;
}
uint64_t Loadout::mask(int i, Item k, bool rotate) const {
    if (!accepts(i, k)) return 0;
    Size s = footprint(k, rotate);
    if (i < pocketCount) return uint64_t(1) << i;
    if (i < readyCount) {
        if (!within(i - pocketCount, s, rigCount, 1)) return 0;
    } else if (!within(i - readyCount, s, packWidth, capacity() / packWidth))
        return 0;
    uint64_t result = 0;
    for (int y = 0; y < s.h; y++)
        result |= ((uint64_t(1) << s.w) - 1) << (i + packWidth * y);
    return result;
}
int Loadout::owner(int index) const {
    if (index < 0 || index >= cellCount) return -1;
    for (int i = 0; i <= index; i++)
        if (cells[i] != None && (mask(i, cells[i], turned(i)) & (uint64_t(1) << index)))
            return i;
    return -1;
}
uint64_t Loadout::occupied() const {
    uint64_t bits = 0;
    for (int i = 0; i < cellCount; i++)
        if (cells[i] != None)
            bits |= mask(i, cells[i], turned(i));
    return bits;
}
bool Loadout::fitsAt(int index, Item k, bool rotate) const {
    if(pending(index))return false;
    auto bits = mask(index, k, rotate);
    return bits && !(bits & occupied());
}
int Loadout::space(Item k, bool &rotate) const {
    uint64_t taken = occupied();
    return findPickupCell(k, [&](int i) {
        for (bool turn : {rotate, !rotate}) {
            auto bits = mask(i, k, turn);
            if (bits && !(bits & taken)) {
                rotate = turn;
                return true;
            }
        }
        return false;
    });
}
bool Loadout::compact(std::array<int,cellCount> *moved) {
    if (moved) for (int i=0;i<cellCount;++i) (*moved)[i] = i;
    // A smaller pack can leave an item's anchor inside the new grid but the
    // rest outside. Remove all such items before first-fit can overwrite one.
    Loadout next = *this;
    std::array<int, cellCount> displaced{};
    int n = 0;
    for (int i = pocketCount; i < cellCount; i++) {
        Item k = cells[i];
        if (k == None || mask(i, k, turned(i)))
            continue;
        displaced[n++] = i;
        next.set(i, None);
    }
    std::sort(displaced.begin(), displaced.begin() + n, [&](int a, int b) {
        int x = footprint(cells[a]).area(), y = footprint(cells[b]).area();
        return x != y ? x > y : a < b;
    });
    for (int j = 0; j < n; j++) {
        int i = displaced[j];
        bool turn = turned(i);
        int dst = next.space(cells[i], turn);
        if (dst < 0) return false;
        next.set(dst, cells[i], turn, loss[i], units(i));
        if (moved) (*moved)[i] = dst;
    }
    *this = next;
    return true;
}
} // namespace dc
