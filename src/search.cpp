#include "game.hpp"

namespace dc {
namespace {
using Anchors = array<Item,storeSize>;
// One discovery per physical object, regardless of tile area or stack count.
// A copy can change its ordinal when another raider takes its neighbour.
Anchors anchors(const Bag &bag) {
    Anchors result;
    for (int cell=0;cell<storeSize;++cell) result[cell]=bag.stackAt(cell);
    for (int k=0;k<Count;++k) if (!isStackable(k)) {
        for (int copy=0;copy<bag[k];++copy) {
            const int pos=bag.anchor(k,copy);
            if (pos>=0 && pos<storeSize) result[pos]=Item(k);
        }
    }
    return result;
}
// Remove whole branches, wear and fitted parts with the hidden root. This
// projected grid is the only one serialized or exposed to the local UI.
void project(const Loot &source,int id,Game::SearchView &view) {
    const auto &known=source.known[id];
    view.bag=source.bag;
    view.packs=source.packs;
    for (int pos=0;pos<storeSize;++pos) {
        const auto k=view.bag.stackAt(pos);
        if (k!=None && !known[pos]) view.bag.pullStack(k,view.bag.unitsAt(pos),pos);
    }
    for (int k=0;k<Count;++k) if (!isStackable(k)) {
        for (int copy=view.bag[k]-1;copy>=0;--copy) {
            const int pos=view.bag.anchor(k,copy);
            if (pos>=0 && known[pos]) continue;
            if (holdsItems(k)) {
                Pockets removed;
                view.packs.detach(Pockets::storeKey(Item(k),copy),removed);
            }
            view.packs.removeEmpty(view.bag,Item(k),copy);
        }
    }
}
} // namespace

const Bag &Game::visibleBag(int id) const {
    const int n=p[id].opened;
    return views[id].site==n ? views[id].bag : loot[n].bag;
}
const Pockets &Game::visiblePacks(int id) const {
    const int n=p[id].opened;
    return views[id].site==n ? views[id].packs : loot[n].packs;
}
void Game::rummage(int id,float volume) {
    // The noise follows the hands at the container, including NPC searches.
    // The gear and search samples share a family but have different textures.
    const Vec pos=a[id].pos;
    emit(Sound::Clink,id,pos,volume);
    events.back().tone=1;
    hear(pos,5.8f*volume,id,false,Noise::Gear);
}
void Game::closeSearch(int id) {
    p[id].opened=-1;
    p[id].searchUntil=0;
    views[id]={};
}
void Game::updateSearch(int id) {
    auto &b=p[id];
    const int n=b.opened;
    if (n<0 || !reachable(id,n) || a[id].hp<=0) {
        closeSearch(id);
        return;
    }
    auto &box=loot[n];
    auto &view=views[id];
    auto &known=box.known[id];
    const auto at=anchors(box.bag);
    bool due=view.site==n && b.searchUntil && time>=b.searchUntil;
    for (int pos=0;pos<storeSize;++pos) {
        if (at[pos]==None || known[pos]) continue;
        if (!due) {
            if (view.site!=n || !b.searchUntil || b.searchUntil<=time)
                b.searchUntil=uint16_t(time+searchTicks(b.xp[3]));
            view.site=n;
            project(box,id,view);
            return;
        }
        const int special=uncover(id,n,pos);
        if (special>=0) {
            // The new find consumes this search beat, not the ordinary item
            // underneath it. All other open views keep their own clocks.
            known.set(special);
            b.searchUntil=uint16_t(time+searchTicks(b.xp[3]));
            view.site=n;
            project(box,id,view);
            rummage(id,.78f);
            return;
        }
        known.set(pos);
        due=false;
        if (box.type!=2 && !box.deposited[pos] && b.xp[3]<user[id].xp[3]+raidSearchCredit)
            b.xp[3]=std::min(float(searchMastery),b.xp[3]+1);
        rummage(id,.78f);
    }
    b.searchUntil=0;
    view={};
}

void Game::stockChanged(int n,const Bag &before,int owner) {
    auto &box=loot[n];
    const auto old=anchors(before),now=anchors(box.bag);
    for (int pos=0;pos<storeSize;++pos) {
        if (old[pos]==now[pos]) continue;
        box.deposited[pos]=owner>=0 && now[pos]!=None;
        for (int id=0;id<clients;++id) box.known[id][pos]=id==owner && now[pos]!=None;
    }
    // A simultaneous grab, removal of a whole branch or deposit by someone
    // else must reach open views even in the tick before a discovery.
    for (int id=0;id<clients;++id) if (p[id].opened==n) updateSearch(id);
}

bool Game::resolveSource(int id,Command &cmd) const {
    using P=Place;
    if (!p[id].searchUntil) return true;
    const auto &visible=visibleBag(id);
    const auto &stock=loot[p[id].opened].bag;
    auto resolve=[&](Slot &slot,Item k) {
        if (slot.place==P::Store) {
            if (!isItem(k)) return false;
            if (isStackable(k)) {
                const int pos=visible.stackPos(k,slot.bag);
                if (pos<0 || stock.stackAt(pos)!=k) return false;
                slot.bag=uint32_t(pos+1);
                return true;
            }
            if (slot.bag>=visible[k]) return false;
            const int pos=visible.anchor(k,int(slot.bag));
            if (pos<0 || stock.owner(pos)!=k) return false;
            slot.bag=uint32_t(stock.copyAt(pos));
        } else if (slot.place==P::StoredBag) {
            if (slot.bag>=Pockets::childBase)
                return visiblePacks(id).get(slot.bag)!=nullptr;
            const Item type=Pockets::stockType(slot.bag);
            const int copy=slot.bag & 65535;
            if (!holdsItems(type) || copy>=visible[type]) return false;
            const int pos=visible.anchor(type,copy);
            if (pos<0 || stock.owner(pos)!=type) return false;
            slot.bag=Pockets::storeKey(type,stock.copyAt(pos));
        }
        return true;
    };
    // A still-hidden tile must not be probed by sorting, merging into
    // apparently empty space, or guessing a particular fitted copy.
    if (cmd.to.place==P::Store && cmd.target==None) return false;
    return resolve(cmd.from,Item(cmd.k)) && resolve(cmd.to,cmd.target);
}
} // namespace dc
