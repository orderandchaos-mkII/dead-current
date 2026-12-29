#include "gear.hpp"
#include <cmath>
#include <set>
#include <utility>

namespace dc {
namespace {
// Only four stock item types can have a condition. Validate the whole
// prefix before narrowing to an Item. Ordinals run from 0 to 65534.
Item armourKey(uint32_t key) {
    uint32_t tag=key>>16;
    if (tag<(Pockets::storeKey(Shell)>>16) || tag>(Pockets::storeKey(Carapace)>>16) ||
        (key & 65535u)==65535u) return None;
    return Item(Satchel-1+tag);
}
bool stockKitKey(uint32_t key,Item frame) {
    return isFrame(frame) && (key&65535u)<storeSize &&
           key==Pockets::storeKey(frame,key&65535u);
}
bool cargoKitKey(uint32_t key) { return key>readyCount && key<=cellCount; }
}
float KitIndex::kitWeight() const {
    float kg=0;
    for (const auto &[key,kit]:kits) kg+=kit.extraWeight();
    return kg;
}
Kit Pockets::assembly(Slot s, Item k, const Loadout &gear) const {
    if (!isFrame(k)) return {};
    if (s.place==Place::Wear && s.index>=Holster && s.index<Head && gear.wear(s.index)==k) return gear.arms[s.index];
    if (stockSlot(s.place)) return kitAt(storeKey(k,s.bag));
    if (s.place==Place::Cell) return kitAt(cellKey(s.index));
    if (insideBag(s.place))
        if (const auto *grid=get(s.bag)) return grid->kitAt(s.index);
    return {};
}
void Pocket::set(int i, Item k, bool turn, uint32_t child, uint8_t damage, int units, const Kit &kit) {
    if (cells[i]!=k) {
        for (auto &mask:seen) mask &= ~(1u<<i);
        deposited&=~(1u<<i);
    }
    setKit(i,kit);
    extra[i]=isStackable(k)?uint16_t(units-1):0;
    cells[i] = k;
    loss[i] = isArmour(k) ? damage : 0;
    children[i] = child;
    turns &= ~(1u << i);
    if (k != None && turn) turns |= 1u << i;
}
uint32_t Pocket::mask(int i, Item k, bool turn) const {
    if (i < 0 || i >= capacity() || !isItem(k) || (type==Webbing && !fitsRig(k))) return 0;
    auto s = footprint(k, turn);
    if (i % packWidth + s.w > packWidth || i + (s.h-1)*packWidth + s.w > capacity()) return 0;
    uint32_t result = 0;
    for (int y=0; y<s.h; ++y) result |= ((1u << s.w)-1) << (i + packWidth*y);
    return result;
}
uint32_t Pocket::occupied() const {
    uint32_t result = 0;
    for (int i=0; i<capacity(); ++i)
        if (cells[i] != None) result |= mask(i,cells[i],turned(i));
    return result;
}
int Pocket::used() const {
    int total = 0;
    for (Item k : cells) if (k != None) total += footprint(k).area();
    return total;
}
int Pocket::owner(int at) const {
    if (at < 0 || at >= capacity()) return -1;
    for (int i=0; i<=at; ++i)
        if (cells[i] != None && (mask(i,cells[i],turned(i)) & (1u<<at))) return i;
    return -1;
}
bool Pocket::fitsAt(int i, Item k, bool turn) const {
    auto area = mask(i,k,turn);
    return area && !(occupied() & area);
}
int Pocket::space(Item k, bool &turn) const {
    auto taken = occupied();
    for (int i=0; i<capacity(); ++i)
        for (bool orientation : {turn,!turn}) {
            auto area = mask(i,k,orientation);
            if (area && !(taken & area)) {
                turn = orientation;
                return i;
            }
        }
    return -1;
}

const Pocket *Pockets::get(uint32_t key) const {
    auto it = nodes.find(key);
    return it == nodes.end() ? nullptr : &it->second;
}
Item Pockets::type(uint32_t key, const Bag *stock, const Loadout *gear) const {
    if (key >= childBase) {
        const auto *p = get(key);
        return p ? p->type : None;
    }
    if (stock) {
        Item k = stockType(key);
        if (holdsItems(k) && stock->hasCopy(k,key&65535u)) return k;
    } else if (gear && key > readyCount && key <= cellCount && holdsItems(gear->cells[key-1]))
        return gear->cells[key-1];
    return None;
}
float Pockets::weight() const {
    double kg = kitWeight();
    for (const auto &node : nodes) {
        kg+=node.second.kitWeight();
        for(int i=0;i<node.second.capacity();i++) {
            Item k=node.second.cells[i];
            if(isItem(k)) kg+=items[k].kg*node.second.units(i);
        }
    }
    return float(kg);
}
bool Pockets::valid(const Bag &stock) const { return check(&stock,nullptr); }
bool Pockets::valid(const Loadout &gear) const {
    return std::abs(weight()-gear.packedKg) < .0001f && check(nullptr,&gear);
}
bool Pockets::check(const Bag *stock, const Loadout *gear) const {
    for (auto [key,amount]:damage) {
        Item k=armourKey(key);
        if (!stock || !stock->hasCopy(k,key&65535u) || !amount || amount>100)
            return false;
    }
    for (const auto &[key,kit]:kits) {
        if (!isFrame(kit.frame) || !kit.valid()) return false;
        if (stock) {
            if (!stockKitKey(key,kit.frame) || !stock->hasCopy(kit.frame,key&65535u)) return false;
        } else if (!gear || !cargoKitKey(key) || gear->cells[key-1]!=kit.frame) return false;
    }
    if (nodes.empty()) return true;
    std::vector<uint32_t> queue;
    std::set<uint32_t> reached;
    for (const auto &[id,grid] : nodes) {
        if (id >= childBase) break;
        if (!holdsItems(grid.type) || grid.type != type(id,stock,gear)) return false;
        queue.push_back(id);
    }
    for (size_t j=0; j<queue.size(); ++j) {
        const auto &grid = nodes.at(queue[j]);
        if (grid.turns >> grid.capacity()) return false;
        for (const auto &[slot,kit]:grid.kits)
            if (slot>=uint32_t(grid.capacity()) || !isFrame(kit.frame) ||
                grid.cells[slot]!=kit.frame || !kit.valid()) return false;
        uint32_t used = 0;
        for (int i=0; i<maxCargo; ++i) {
            Item k = grid.cells[i];
            if (grid.extra[i]>=maxStack(k)) return false;
            if (grid.loss[i] > (isArmour(k) ? 100 : 0)) return false;
            auto child = grid.children[i];
            if (holdsItems(k)) {
                if (child < childBase || type(child,stock,gear) != k || !reached.insert(child).second)
                    return false;
                queue.push_back(child);
            } else if (child) return false;
            if (k == None) {
                if (grid.turned(i)) return false;
                continue;
            }
            auto area = grid.mask(i,k,grid.turned(i));
            if (!area || (area & used)) return false;
            used |= area;
        }
    }
    // This also rejects detached cycles, including a graph with no roots.
    return queue.size() == nodes.size();
}
void Pockets::prune() {
    for (auto it=nodes.begin(); it!=nodes.end() && it->first<childBase;) {
        if (!it->second.used() && !it->second.searchTag && !it->second.partial) it = nodes.erase(it);
        else ++it;
    }
}
uint32_t Pockets::allocate() {
    while (nodes.count(next)) next = (next+1) | childBase;
    uint32_t id = next;
    next = (next+1) | childBase;
    return id;
}
void Pockets::rename(uint32_t src, uint32_t dst) {
    if (src == dst) return;
    auto node = nodes.extract(src);
    if (!node.empty()) {
        node.key() = dst;
        nodes.insert(std::move(node));
    }
}
// Transit uses key 0 for the detached root. Detach before checking the target
// so every descendant of the moving bag is automatically unavailable.
void Pockets::detach(uint32_t key, Pockets &out) {
    if (!nodes.count(key)) return;
    std::vector<uint32_t> work{key};
    for (size_t i=0; i<work.size(); ++i) {
        auto n = nodes.extract(work[i]);
        for (auto child : n.mapped().children) if (child) work.push_back(child);
        if (!i) n.key() = 0;
        out.nodes.insert(std::move(n));
    }
}
void Pockets::attach(uint32_t key, Pockets &branch, Item k) {
    if (branch.empty()) {
        if (key>=childBase) nodes.try_emplace(key,k);
        return;
    }
    // Parents in two independent containers may use identical child keys.
    // Rebase only the branch being transferred, in parent-first order.
    std::vector<std::pair<uint32_t,uint32_t>> work{{0,key}};
    for (size_t i=0; i<work.size(); ++i) {
        auto [from,to] = work[i];
        auto n = branch.nodes.extract(from);
        n.key() = to;
        for (auto &child : n.mapped().children) {
            if (!child) continue;
            uint32_t dest = allocate();
            work.emplace_back(child,dest);
            child = dest;
        }
        nodes.insert(std::move(n));
    }
}
void Pockets::fold(Loadout &gear, Pockets &branch, int slot) {
    auto &root = branch.nodes.try_emplace(0,gear.wear(slot)).first->second;
    const int start=slot==Rig ? pocketCount : readyCount;
    for (int i=start; i<start+root.capacity(); ++i) {
        Item k = gear.cells[i];
        if (k == None) continue;
        uint32_t key = 0;
        if (holdsItems(k)) {
            Pockets child;
            detach(cellKey(i),child);
            key = branch.allocate();
            branch.attach(key,child,k);
        }
        root.set(i-start,k,gear.turned(i),key,gear.loss[i],gear.units(i),kitAt(cellKey(i)));
        kits.erase(cellKey(i));
        gear.set(i,None);
    }
    root.searchTag=gear.unsearched[slot-Rig];
    gear.unsearched[slot-Rig]=0;
    if (!root.used() && !root.searchTag) branch.nodes.clear();
}
void Pockets::unfold(Loadout &gear, Pockets &branch) {
    auto root = branch.nodes.extract(0);
    if (root.empty()) return;
    const auto &grid = root.mapped();
    const int start=grid.type==Webbing ? pocketCount : readyCount;
    gear.unsearched[grid.type!=Webbing]=grid.searchTag;
    for (int i=0; i<grid.capacity(); ++i) {
        Item k = grid.cells[i];
        if (k == None) continue;
        gear.set(i+start,k,grid.turned(i),grid.loss[i],grid.units(i));
        if (isFrame(k)) setKit(cellKey(i+start),grid.kitAt(i));
        if (holdsItems(k)) {
            Pockets child;
            branch.detach(grid.children[i],child);
            attach(cellKey(i+start),child,k);
        }
    }
}
// Each nested bag is indexed exactly once in nodes. Unsearched contents
// join these grids at settlement before we count or transfer any currency.
int Pockets::credits(const Loadout &gear) const {
    int amount=gear.count(Credits);
    for (const auto &[key,grid]:nodes)
        for (int i=0;i<grid.capacity();++i)
            if (grid.cells[i]==Credits) amount+=grid.units(i);
    return amount;
}
void Pockets::stashCredits(Loadout &gear, Bag &stash) {
    int moved=stash.depositCredits(credits(gear));
    if (!moved) return;
    // Only remove units that made it to the stash. Any overflow keeps its
    // original slot, even inside a bag recovered without searching it.
    auto transfer=[&](auto &grid) {
        for (int i=0;i<int(grid.cells.size()) && moved;++i) {
            if (grid.cells[i]!=Credits) continue;
            const int n=std::min(moved,grid.units(i));
            if (n==grid.units(i)) grid.set(i,None);
            else grid.extra[i]-=n;
            moved-=n;
        }
    };
    transfer(gear);
    for (auto &[key,grid]:nodes) transfer(grid);
    prune();
    gear.packedKg=weight();
}
bool Pockets::consume(Item k) {
    if (!isItem(k) || holdsItems(k)) return false;
    for (auto &node : nodes) {
        auto &p = node.second;
        for (int i=0; i<p.capacity(); ++i)
            if (p.cells[i]==k) {
                if(p.extra[i]) --p.extra[i];
                else p.set(i,None);
                return true;
            }
    }
    return false;
}
int Pockets::emptyCopy(const Bag &stock, Item k) const {
    if (!isItem(k) || !stock[k]) return -1;
    if (!holdsItems(k)) return 0;
    for (int i=stock[k]-1; i>=0; --i) {
        auto p = get(storeKey(k,uint32_t(i)));
        if (!p || !p->used()) return i;
    }
    return -1;
}
bool Pockets::removeEmpty(Bag &stock, Item k, uint32_t copy) {
    if (!stock.hasCopy(k,copy)) return false;
    if (holdsItems(k)) {
        auto p=get(storeKey(k,copy));
        if (p && p->used()) return false;
    }
    if (!stock.take(k,int(copy))) return false;
    if (isArmour(k)) {
        auto last=storeKey(k,stock[k]);
        if (stock.hasCopy(k,copy)) setLoss(storeKey(k,copy),lossAt(last));
        damage.erase(last);
    } else if (isFrame(k)) {
        auto last=storeKey(k,stock[k]);
        if (stock.hasCopy(k,copy)) setKit(storeKey(k,copy),kitAt(last));
        kits.erase(last);
    } else if (holdsItems(k)) {
        auto dest=storeKey(k,copy);
        nodes.erase(dest);
        rename(storeKey(k,stock[k]),dest);
    }
    return true;
}
void Pockets::addLoss(const Loadout &gear, const Bag &existing) {
    // Match Loadout::contents() order exactly. Loose cargo may already be
    // in this stack when a worn helmet or vest drops alongside it.
    Bag ordinals=existing;
    auto add=[&](Item k,uint8_t amount) {
        if (isArmour(k) && ordinals[k]<UINT16_MAX)
            setLoss(storeKey(k,ordinals[k]++),amount);
    };
    for (int i=0; i<cellCount; ++i) add(gear.cells[i],gear.loss[i]);
    for (int i=Head; i<=Body; ++i) add(gear.wear(i),gear.wornLoss[i-Head]);
}

// Packed sparse grids, shared between save files and the playtest protocol.
// Counted records and fixed-width little-endian fields, never raw containers.
void Pockets::encode(std::vector<uint8_t> &out) const {
    auto word = [&](uint32_t v) {
        for (int i=0; i<4; ++i) out.push_back(uint8_t(v >> (8*i)));
    };
    auto writeKit = [&](const Kit &kit) {
        out.push_back(kit.frame);
        out.insert(out.end(),kit.parts.begin(),kit.parts.begin()+coilSlot);
        out.push_back(kit.charge);
        out.push_back(kit.payload);
        out.push_back(kit.coilRecord());
    };
    // Bits 31 and 30 announce the two sparse tables after the grids.
    word(uint32_t(nodes.size()) | (damage.empty() ? 0u : (1u<<31)) | (kits.empty() ? 0u : (1u<<30)));
    for (auto &[id,grid] : nodes) {
        word(id);
        out.push_back(grid.type);
        size_t count = out.size();
        out.push_back(grid.searchTag ? 0x40 : grid.partial ? 0x80 : 0);
        if(grid.searchTag)word(grid.searchTag);
        for (int i=0; i<grid.capacity(); ++i) {
            Item k = grid.cells[i];
            if (k==None) continue;
            ++out[count];
            // A cell can hold either an armour condition or a frame record.
            const auto kit=grid.kitAt(i);
            const bool detail=grid.loss[i] || kit.frame!=None;
            out.push_back(uint8_t(i | (grid.turned(i) ? 32 : 0) | (detail ? 64 : 0) | (grid.extra[i] ? 128 : 0)));
            out.push_back(k);
            if (holdsItems(k)) word(grid.children[i]);
            if (grid.loss[i]) out.push_back(grid.loss[i]);
            if (kit.frame!=None) writeKit(kit);
            if (grid.extra[i]) {
                out.push_back(uint8_t(grid.extra[i]));
                if (maxStack(k)>256) out.push_back(uint8_t(grid.extra[i]>>8));
            }
        }
    }
    if (!damage.empty()) {
        word(uint32_t(damage.size()));
        for (auto [key,amount]:damage) {
            word(key);
            out.push_back(amount);
        }
    }
    if (!kits.empty()) {
        word(uint32_t(kits.size()));
        for (const auto &[key,kit]:kits) {
            word(key);
            writeKit(kit);
        }
    }
}
bool Pockets::decode(const uint8_t *data, size_t size, size_t &offset) {
    size_t at = offset;
    auto word = [&](uint32_t &v) {
        if (at>size || size-at < 4) return false;
        v = 0;
        for (int i=0; i<4; ++i) v |= uint32_t(data[at++]) << (8*i);
        return true;
    };
    constexpr size_t kitBytes=coilSlot+4;
    auto readKit = [&](Kit &kit) {
        if (at>size || size-at<kitBytes) return false;
        kit.frame=Item(data[at++]);
        for(int i=0;i<coilSlot;++i)kit.parts[i]=Item(data[at++]);
        kit.charge=data[at++];
        kit.payload=Item(data[at++]);
        return kit.restoreCoil(data[at++]) && isFrame(kit.frame) && kit.valid();
    };
    Pockets result;
    uint32_t count;
    if (!word(count)) return false;
    bool hasDamage=bool(count>>31);
    bool hasKits=bool(count & (1u<<30));
    count&=0x3fffffffu;
    if (count > (size-at)/6) return false;
    for (uint32_t j=0; j<count; ++j) {
        uint32_t id;
        if (!word(id) || !id || size-at<2) return false;
        Item type = Item(data[at++]);
        int n = data[at++];
        const bool partial=n&0x80;
        const bool carried=n&0x40;
        if(carried && partial)return false;
        n &= 0x3f;
        if (!holdsItems(type) || n > cargoSize(type)) return false;
        auto [it,fresh] = result.nodes.try_emplace(id,type);
        if (!fresh) return false;
        auto &grid = it->second;
        grid.partial=partial;
        if(carried && (!word(grid.searchTag) || !grid.searchTag))return false;
        for (int i=0; i<n; ++i) {
            if (size-at<2) return false;
            uint8_t pos = data[at++];
            int slot = pos & 31;
            Item k = Item(data[at++]);
            bool turn = (pos & 32)!=0;
            uint32_t key = 0;
            if (!grid.fitsAt(slot,k,turn) || (holdsItems(k) && !word(key))) return false;
            uint8_t amount=0;
            Kit kit;
            if ((pos&64) && isFrame(k)) {
                if (!readKit(kit) || kit.frame!=k) return false;
            } else if (pos&64) {
                if (!isArmour(k) || at==size || !data[at] || data[at]>100) return false;
                amount=data[at++];
            }
            int quantity=1;
            if (pos&128) {
                if (!isStackable(k) || at==size) return false;
                quantity+=data[at++];
                if (maxStack(k)>256) {
                    if (at==size) return false;
                    quantity+=int(data[at++])<<8;
                }
                if (quantity<=1 || quantity>maxStack(k)) return false;
            }
            grid.set(slot,k,turn,key,amount,quantity,kit);
        }
    }
    if (hasDamage) {
        uint32_t n;
        if (!word(n) || !n || n>(size-at)/5 || n>4u*UINT16_MAX) return false;
        for (uint32_t i=0;i<n;++i) {
            uint32_t key;
            if (!word(key) || armourKey(key)==None) return false;
            auto amount=data[at++];
            if (!amount || amount>100 || !result.damage.emplace(key,amount).second) return false;
        }
    }
    if (hasKits) {
        uint32_t n;
        if (!word(n) || !n || n>storeSize || n>(size-at)/(4+kitBytes)) return false;
        for (uint32_t i=0;i<n;++i) {
            uint32_t key;
            Kit kit;
            if (!word(key) || !readKit(kit) ||
                (!stockKitKey(key,kit.frame) && !cargoKitKey(key)) ||
                !result.kits.emplace(key,kit).second) return false;
        }
    }
    *this = std::move(result);
    offset = at;
    return true;
}
} // namespace dc
