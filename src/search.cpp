#include "game.hpp"
#include "locks.hpp"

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
    // Hide a pocket one anchor at a time. Never send the name, weapon,
    // wear or child grid behind an unrevealed square.
    for (auto &[key,grid]:view.packs.nodes) {
        for (int j=0;j<grid.capacity();++j) {
            if (grid.cells[j]==None || (grid.seen[id] & (1u<<j))) continue;
            if (grid.children[j]) {
                Pockets remove;
                view.packs.detach(grid.children[j],remove);
            }
            grid.set(j,None);
            grid.partial=true;
        }
    }
}
// A projected store may renumber duplicate bags while their neighbours
// are still hidden. Map root keys via the same physical anchor as a drag.
uint32_t actualPocket(const Bag &visible,const Bag &source,uint32_t key) {
    if(key>=Pockets::childBase)return key;
    Item k=Pockets::stockType(key);
    if(!holdsItems(k) || !visible.hasCopy(k,key&65535u))return 0;
    int pos=visible.anchor(k,key&65535u);
    if(pos<0 || source.owner(pos)!=k)return 0;
    return Pockets::storeKey(k,source.copyAt(pos));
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
void Game::openContainer(int id,int index) {
    auto &container=loot[index];
    if(container.searched)return;
    container.searched=true;
    auto &sites=world(bits).sites;
    if(index>=int(sites.size()))return;
    const auto &site=sites[index];
    if(site.pool==Pool::Duffel || site.pool==Pool::Field || site.pool==Pool::Suitcase) {
        emit(Sound::Zip,id,site.display(),site.pool==Pool::Suitcase?.86f:1.f);
        events.back().tone=site.pool==Pool::Duffel ? 0 : 1;
    }
}
void Game::rummage(int id,float volume) {
    // The noise follows the hands at the container, including NPC searches.
    // The gear and search samples share a family but have different textures.
    const Vec pos=a[id].pos;
    emit(Sound::Clink,id,pos,volume);
    events.back().tone=1;
    hear(pos,5.8f*volume,id,false,Noise::Gear);
    for(int j=firstVisitor;j<firstScav;++j)
        if(a[j].hp>0 && a[j].visitor()==Visitor::Porter && dist(a[j].pos,pos)<14 &&
           (room(a[j].pos,bits)==room(pos,bits) || clear(a[j].pos,pos,bits)))provoke(j,id,pos);
}
// A raider may take a closed bag and search it in cover. Keep everything
// still hidden in server memory. The loadout contains the known cells,
// the mass of the rest and a handle which follows the physical container.
float Game::Unsearched::weight() const {
    float kg=0;
    for(const auto &[tag,c]:hidden)kg+=c.branch.weight();
    return kg;
}
namespace {
void moveSquare(Pockets &from,Pocket &source,int i,Pockets &to,Pocket &dest) {
    Item k=source.cells[i];
    uint32_t key=0;
    if(holdsItems(k)) {
        Pockets child;
        from.detach(source.children[i],child);
        key=to.allocate();
        to.attach(key,child,k);
    }
    dest.set(i,k,source.turned(i),key,source.loss[i],source.units(i),source.kitAt(i));
    for(int id=0;id<clients;id++)dest.seen[id]|=source.seen[id]&(1u<<i);
    dest.deposited|=source.deposited&(1u<<i);
    source.set(i,None);
}
}
void Game::Unsearched::conceal(Pockets &moving,int owner,bool credit) {
    if(!moving.get(0))return;
    vector<uint32_t> pending{0};
    for(size_t n=0;n<pending.size();++n) {
        auto &grid=moving.nodes.at(pending[n]);
        for(int i=0;i<grid.capacity();++i) {
            if(grid.cells[i]==None)continue;
            if(grid.seen[owner]&(1u<<i)) {
                if(grid.children[i])pending.push_back(grid.children[i]);
                continue;
            }
            if(!grid.searchTag) {
                do {++serial;} while(!serial || hidden.count(serial));
                grid.searchTag=serial;
                auto &c=hidden[serial];
                c.credit=credit;
                c.branch.nodes.emplace(0,grid.type);
            }
            auto &branch=hidden.at(grid.searchTag).branch;
            moveSquare(moving,grid,i,branch,branch.nodes.at(0));
        }
    }
}
void Game::Unsearched::restore(Pockets &moving,int owner) {
    // Mark visible deposits before merging the unknown cells, so dropping
    // a bag and picking it up again never grants a free discovery.
    vector<uint32_t> pending;
    for(auto &[key,grid]:moving.nodes) {
        for(int i=0;i<grid.capacity();++i)if(grid.cells[i]!=None) {
            grid.seen[owner]|=1u<<i;
            grid.deposited|=1u<<i;
        }
        if(grid.searchTag)pending.push_back(key);
    }
    for(auto key:pending) {
        auto &grid=moving.nodes.at(key);
        auto record=hidden.extract(grid.searchTag);
        grid.searchTag=0;
        if(record.empty())continue; // A remote preview has no private stock.
        auto &branch=record.mapped().branch;
        auto &source=branch.nodes.at(0);
        for(int i=0;i<source.capacity();++i)
            if(source.cells[i]!=None)moveSquare(branch,source,i,moving,grid);
    }
}
void Game::Unsearched::unpack(Loadout &gear,Pockets &packs,int owner) {
    if(hidden.empty())return;
    for(int slot:{Rig,Backpack})if(gear.unsearched[slot-Rig]) {
        Pockets branch;
        packs.fold(gear,branch,slot);
        restore(branch,owner);
        packs.unfold(gear,branch);
    }
    restore(packs,owner);
    gear.packedKg=packs.weight();
    gear.hiddenKg=0;
}
bool Game::Unsearched::reveal(Loadout &gear,Pockets &packs,uint32_t tag,int owner) {
    auto it=hidden.find(tag);
    if(it==hidden.end())return false;
    const auto &slots=gear.unsearched;
    int wear=slots[0]==tag?Rig:slots[1]==tag?Backpack:-1;
    Pocket *pocket=nullptr;
    if(wear<0) {
        for(auto &[key,p]:packs.nodes)if(p.searchTag==tag) {pocket=&p;break;}
        if(!pocket)return false;
    }
    auto &branch=it->second.branch;
    auto &grid=branch.nodes.at(0);
    for(int i=0;i<grid.capacity();i++) {
        Item k=grid.cells[i];
        if(k==None)continue;
        uint32_t child=0;
        int j=i+(wear==Rig?pocketCount:readyCount);
        if(holdsItems(k)) {
            Pockets part;
            branch.detach(grid.children[i],part);
            conceal(part,owner,it->second.credit);
            child=pocket?packs.allocate():Pockets::cellKey(j);
            packs.attach(child,part,k);
        }
        if(pocket) {
            pocket->set(i,k,grid.turned(i),child,grid.loss[i],grid.units(i),grid.kitAt(i));
            pocket->seen[owner]|=1u<<i;
        } else {
            gear.set(j,k,grid.turned(i),grid.loss[i],grid.units(i));
            packs.setKit(Pockets::cellKey(j),grid.kitAt(i));
        }
        grid.set(i,None);
        break;
    }
    if(!grid.used()) {
        if(pocket)pocket->searchTag=0;
        else gear.unsearched[wear-Rig]=0;
        hidden.erase(it);
    }
    gear.hiddenKg=weight();
    gear.packedKg=packs.weight();
    return true;
}
bool Game::startCarried(int id,Command c) {
    auto &b=p[id];
    if(!c.k) {
        b.searchTag=b.carryUntil=0;
        return true;
    }
    if(c.k!=1)return false;
    uint32_t tag=0;
    if(c.from.place==Place::Wear && (c.from.index==Rig || c.from.index==Backpack))
        tag=b.gear.unsearched[c.from.index-Rig];
    if(c.from.place==Place::CarriedBag)
        if(auto grid=carried[id].get(c.from.bag))tag=grid->searchTag;
    if(!tag || !unseen[id].hidden.count(tag))return fail(Problem::Missing);
    if(tag==b.searchTag)return true;
    if(b.searchUntil && b.xp[3]<searchMastery) {
        b.searchUntil=0;
        b.searchPaused=1;
    }
    b.searchTag=tag;
    b.carryUntil=time+searchTicks(b.xp[3]);
    rummage(id,.85f);
    return true;
}
void Game::searchCarried(int id) {
    auto &b=p[id];
    auto &stock=unseen[id];
    auto item=stock.hidden.find(b.searchTag);
    if(item!=stock.hidden.end() && b.carryUntil>time) {
        if(b.carryUntil-time==searchTicks(b.xp[3])/2)rummage(id,.52f);
        return;
    }
    if(item!=stock.hidden.end()) {
        bool earned=item->second.credit;
        if(stock.reveal(b.gear,carried[id],b.searchTag,id)) {
            if(earned && b.xp[3]<user[id].xp[3]+raidSearchCredit)
                b.xp[3]=std::min(float(searchMastery),b.xp[3]+1);
            rummage(id,.78f);
            if(stock.hidden.count(b.searchTag)) {
                b.carryUntil=time+searchTicks(b.xp[3]);
                return;
            }
        }
    }
    b.searchTag=b.carryUntil=0;
}

void Game::closeSearch(int id) {
    auto &b=p[id];
    b.opened=-1;
    b.searchUntil=b.searchPaused=b.searchPocket=0;
    views[id]={};
}
bool Game::directSearch(int id,Command c) {
    if(c.value==-1)return startCarried(id,c);
    auto &b=p[id];
    auto &view=views[id];
    if (b.opened<0 || c.value!=b.opened || view.site!=b.opened || !reachable(id,b.opened))
        return fail(Problem::OutOfReach);
    if (c.k==0 && b.searchUntil) {
        b.searchPaused=1;
        b.searchUntil=0;
        return true;
    }
    if (c.k!=1) return false;
    if (c.from.place==Place::StoredBag) {
        const auto *grid=view.packs.get(c.from.bag);
        if (!grid || !grid->partial) return fail(Problem::Missing);
        if (b.searchPocket==c.from.bag && b.searchUntil) return true;
        view.focus=actualPocket(view.bag,loot[b.opened].bag,c.from.bag);
    } else if (!b.searchPaused) return false;
    if(b.xp[3]<searchMastery)b.searchTag=b.carryUntil=0;
    b.searchPaused=0;
    b.searchUntil=0;
    updateSearch(id);
    rummage(id,.85f);
    return true;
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
    const bool due=view.site==n && b.searchUntil && time>=b.searchUntil;
    auto credit=[&](bool earned) {
        if (box.type!=2 && earned && b.xp[3]<user[id].xp[3]+raidSearchCredit)
            b.xp[3]=std::min(float(searchMastery),b.xp[3]+1);
        rummage(id,.78f);
    };
    // The outer pockets, a rig and each actual backpack are distinct
    // searches. Opening a particular bag brings it to the front of the
    // queue. A mastered runner can work two different grids per beat.
    uint32_t previous=0;
    const int beats=due ? (b.xp[3]>=searchMastery ? 2 : 1) : 0;
    for (int step=0;;++step) {
        view.site=n;
        project(box,id,view);
        auto at=anchors(box.bag);
        int outer=-1;
        for(int i=0;i<storeSize;i++) if (at[i]!=None && !known[i]) {outer=i; break;}
        uint32_t raw=0,shown=0,other=0,otherRaw=0;
        for (const auto &[key,pocket]:view.packs.nodes) {
            if (!pocket.partial) continue;
            const auto root=actualPocket(view.bag,box.bag,key);
            if (!root) continue;
            if (root==view.focus || (!raw && outer<0)) {shown=key;raw=root;}
            if (root!=previous && !other) {other=key;otherRaw=root;}
        }
        if (outer<0 && !raw) {
            // Reading the records requires finishing this search. A teammate
            // taking the last item must not make the clue disappear.
            for (int j=0;j<jobCount;++j) {
                const auto &mission=jobs[j];
                if (mission.objective==Objective::Survey && mission.district==bits.district && mission.site==n &&
                    locks::eligible(b,j))
                    b.found|=user[id].accepted&(1<<j);
            }
            b.searchUntil=b.searchPaused=b.searchPocket=0;
            view={};
            return;
        }
        bool extra=step==1 && step<beats;
        if (step==beats || (extra && !other && (!previous || outer<0))) {
            view.focus=raw;
            b.searchPocket=shown;
            if (!b.searchPaused && (!b.searchUntil || due))
                b.searchUntil=time+searchTicks(b.xp[3]);
            return;
        }
        if(extra) raw=previous && outer>=0 ? 0 : otherRaw;
        previous=raw;
        if (raw) {
            auto &grid=box.packs.nodes.at(raw);
            for (int i=0;i<grid.capacity();++i) {
                if (grid.cells[i]==None || (grid.seen[id]&(1u<<i))) continue;
                grid.seen[id]|=1u<<i;
                const int root=raw>=Pockets::childBase ? -1 :
                    box.bag.anchor(Pockets::stockType(raw),raw&65535u);
                credit(!(grid.deposited&(1u<<i)) && (root<0 || !box.deposited[root]));
                break;
            }
        } else {
            const int special=uncover(id,n,outer);
            known.set(special>=0 ? special : outer);
            credit(special<0 && !box.deposited[outer]);
        }
    }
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
    if (!p[id].searching()) return true;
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
            if (!visible.hasCopy(k,slot.bag)) return false;
            const int pos=visible.anchor(k,int(slot.bag));
            if (pos<0 || stock.owner(pos)!=k) return false;
            slot.bag=uint32_t(stock.copyAt(pos));
        } else if (slot.place==P::StoredBag) {
            auto *pocket=visiblePacks(id).get(slot.bag);
            if (&slot==&cmd.from || cmd.target!=None) {
                if (!pocket || slot.index<0 || slot.index>=pocket->capacity() || pocket->cells[slot.index]!=k)
                    return false;
            } else if ((pocket && pocket->partial) || (!pocket && slot.bag>=Pockets::childBase)) return false;
            slot.bag=actualPocket(visible,stock,slot.bag);
            if (!slot.bag) return false;
        }
        return true;
    };
    // A still-hidden tile must not be probed by sorting, merging into
    // apparently empty space, or guessing a particular fitted copy.
    if (cmd.to.place==P::Store && cmd.target==None) return false;
    return resolve(cmd.from,Item(cmd.k)) && resolve(cmd.to,cmd.target);
}
} // namespace dc
