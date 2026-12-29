#include "game.hpp"

namespace dc {
int Loadout::count(int k) const {
    if (!isItem(k)) return 0;
    int n=0;
    for(int i=0;i<cellCount;i++) if(cells[i]==k) n+=units(i);
    return n;
}
namespace {
// An automatic move tops off compatible stacks before reserving another
// square. A deliberate drop affects just the selected square. Return exactly
// what fitted so a partial merge never removes the rest from its source.
template<class Grid> int insert(Grid &g,Item k,int n,int at,int limit,int skip=-1,int first=0) {
    if(!isStackable(k) || n<1 || at < -1 || at>=limit) return 0;
    int initial=n;
    auto place=[&](int pos) {
        if(pos==skip) return;
        if constexpr(std::is_same_v<Grid,Loadout>)if(g.pending(pos))return;
        if(g.cells[pos]==k) {
            int add=std::min(n,maxStack(k)-g.units(pos));
            if(add<=0) return;
            g.extra[pos]+=add;
            n-=add;
        } else if(g.fitsAt(pos,k,false)) {
            int add=std::min(n,maxStack(k));
            g.set(pos,k);
            g.extra[pos]=uint16_t(add-1);
            n-=add;
        }
    };
    if(at>=0) place(at);
    else for (Item target : {k,None}) {
        if (!n) break;
        auto fill = [&](int i) {
            if (g.cells[i]==target) place(i);
            return !n;
        };
        if constexpr (std::is_same_v<Grid,Loadout>) {
            // A drop on the worn rig or backpack stays within that grid.
            if (!first) {
                g.findPickupCell(k,fill);
                continue;
            }
        }
        for (int i=first; i<limit && n; ++i) fill(i);
    }
    return initial-n;
}
template<class Grid> void reduce(Grid &g,int from,int n) {
    if(n==g.units(from)) g.set(from,None);
    else g.extra[from]-=n;
}
}
int Pocket::addStack(Item k,int count,int index) {
    return insert(*this,k,count,index,capacity());
}
int Loadout::addStack(Item k,int n,int index) {
    return insert(*this,k,n,index,readyCount+capacity());
}
bool Loadout::hasAmmo(int slot) const {
    if(slot<0 || slot>=Head || !isFrame(arms[slot].frame)) return false;
    const auto &arm=arms[slot];
    // A partial unit can only be topped up with its own pack. A different
    // load must be able to fire on its own after a pack change.
    for(Item k:ammoTypes(arm.frame)) {
        const int loaded=k==arm.ammo()?arm.availableTicks():0;
        if(loaded+count(k)*ticksPerUnit>=arm.winding().draw)return true;
    }
    return false;
}
Item Loadout::nextCharge(int slot) const {
    if(slot<0 || slot>=Head || !isFrame(arms[slot].frame))return None;
    const auto &arm=arms[slot];
    auto choices=ammoTypes(arm.frame);
    for(int i=0;i<4;i++) if(choices[i]==arm.ammo()) {
        for(int j=1;j<4;j++) {
            const auto k=choices[(i+j)%4];
            if(count(k))return k;
        }
    }
    return None;
}
Item Loadout::reserveType(int slot) const {
    if(slot<0 || slot>=Head || !isFrame(arms[slot].frame))return None;
    const auto &arm=arms[slot];
    if(arm.charge || count(arm.ammo()))return arm.ammo();
    const Item other=nextCharge(slot);
    return other!=None ? other : arm.ammo();
}
// Swap complete charge types, never mix their statistics or lose a
// partial stack. Use any cells the incoming load just vacated.
bool Loadout::changeCharge(int slot) {
    if(slot<0 || slot>=Head || !isFrame(arms[slot].frame))return false;
    Loadout trial=*this;
    auto &arm=trial.arms[slot];
    const Item prior=arm.ammo();
    const int remainder=arm.unload();
    const Item next=nextCharge(slot);
    if(next==None)return false;
    arm.choose(next);
    if(!trial.fill(slot) || (remainder && trial.addStack(prior,remainder)!=remainder) ||
       !trial.valid()) return false;
    *this=trial;
    return true;
}
int Loadout::fill(int slot) {
    if(slot<0 || slot>=Head) return 0;
    auto &kit=arms[slot];
    Item k=reserveType(slot);
    if(k==None) return 0;
    int moved=0;
    for(int i=0;i<cellCount && kit.reloadRoom()>0;i++) {
        if(cells[i]!=k) continue;
        const int n=kit.topUp(units(i));
        reduce(*this,i,n);
        moved+=n;
    }
    if(moved)kit.choose(k);
    return moved;
}
// The caller already verified raid identity, opening, reach and drop limits.
// Everything below is staged, including branch weights and the destination
// pile. A failed command or drag preview cannot change the source.
bool Game::transferStack(int id,Command c,bool preview,int pile) {
    using P=Place;
    const bool raid=a[id].hp>0;
    const Slot from=c.from;
    Slot to=c.to;
    Item k=Item(c.k);
    if (!isStackable(k) || c.quantity>maxStack(k)) return fail(Problem::WrongSlot);
    auto &player=p[id];
    auto &profile=user[id];
    auto &gear=raid ? player.gear : profile.gear;
    const float allowed=raid ? player.loadLimit() : maxLoad;
    auto &packed=raid ? carried[id] : profile.packed;
    bool external=externalSlot(from.place) || externalSlot(to.place);
    bool drop=to.place==P::Ground;
    if(from==to && from.place!=P::Store) return false;
    Loadout next=gear;
    Pockets packs=packed;
    Bag store{};
    Pockets stock;
    if(external) {
        store=raid ? loot[player.opened].bag : profile.stash;
        stock=raid ? loot[player.opened].packs : profile.stored;
    } else if(pile>=0) {
        store=loot[pile].bag;
        stock=loot[pile].packs;
    }
    auto gridAt=[&](Slot s,bool create)->Pocket * {
        auto &branch=s.place==P::StoredBag ? stock : packs;
        Item pack=s.place==P::StoredBag ? branch.type(s.bag,&store,nullptr)
                                        : branch.type(s.bag,nullptr,&next);
        if(!holdsItems(pack)) return nullptr;
        if(create) return &branch.nodes.try_emplace(s.bag,pack).first->second;
        auto it=branch.nodes.find(s.bag);
        return it==branch.nodes.end()?nullptr:&it->second;
    };
    int available=0;
    const int origin=from.place==P::Store ? store.stackPos(k,from.bag) : from.index;
    if(from.place==P::Store) available=store.unitsAt(origin);
    else if(from.place==P::Cell && next.at(from)==k) available=next.units(origin);
    else if(insideBag(from.place)) {
        auto grid=gridAt(from,false);
        if(grid && origin>=0 && origin<grid->capacity() && grid->cells[origin]==k)
            available=grid->units(origin);
    }
    if(!available || c.quantity>available) return fail(Problem::Missing);
    int request=c.quantity?c.quantity:available;
    // A quick transfer collects as many whole units as the runner
    // can carry. A chosen split is exact, even if weight changed in transit.
    if (externalSlot(from.place) && to.place==P::Auto && !c.quantity) {
        const float room=std::max(0.f,allowed+.0001f-next.weight());
        request=std::min(request,int(room/items[k].kg));
        if (!request) return fail(Problem::Overweight);
    }
    if(raid && player.reload && compatibleCharge(player.kit().frame,k) &&
       from.place==P::Cell && to.place!=P::Cell) return fail(Problem::Busy);
    if(to.place==P::Equip && isAmmo(k)) {
        int slot=next.active;
        // Prefer topping up before changing the payload on another frame.
        auto topUp=[&](const Kit &arm) { return arm.accepts(k) && arm.reloadRoom()>0; };
        if (!topUp(next.arms[slot])) {
            for (int j=0;j<Head;j++) if(topUp(next.arms[j])) {slot=j;break;}
            if (!topUp(next.arms[slot]) && !compatibleCharge(next.arms[slot].frame,k))
                for (int j=0;j<Head;j++) if(compatibleCharge(next.arms[j].frame,k)) {slot=j;break;}
        }
        to={P::Wear,slot};
    }
    Item refund=None;
    int moved=0, returned=0;
    if(to.place==P::Store || drop) {
        int at=drop ? -1 : to.index;
        if(at < -1 || at>=storeSize) return fail(Problem::NoRoom);
        int n=request;
        if(at>=0 && store.stackAt(at)==k) n=std::min(n,maxStack(k)-store.unitsAt(at));
        if(!n) return fail(Problem::FullStack);
        if(from.place==P::Store) {
            if(!store.moveStack(k,n,origin,at)) return fail(Problem::NoRoom);
        } else if(!store.putStack(k,n,at)) {
            if(at!=-1 || c.quantity) return fail(Problem::NoRoom);
            // A full stash may still have a few units of room in partial stacks.
            int room=store.stackCount(k)*maxStack(k)-store[k];
            if(room<=0 || room>=n || !store.putStack(k,room)) return fail(Problem::NoRoom);
            n=room;
        }
        moved=n;
    } else if(to.place==P::Auto || to.place==P::Cell) {
        if(to.place==P::Cell && to.index<0) return fail(Problem::WrongSlot);
        moved=insert(next,k,request,to.place==P::Auto?-1:to.index,
                     readyCount+next.capacity(),from.place==P::Cell?origin:-1);
    } else if(to.place==P::Wear && (to.index==Backpack || to.index==Rig)) {
        if (!holdsItems(next.wear(to.index))) return fail(Problem::NoMount);
        const int first=to.index==Rig ? pocketCount : readyCount;
        moved=insert(next,k,request,-1,first+cargoSize(next.wear(to.index)),
                     from.place==P::Cell?origin:-1,first);
    } else if(insideBag(to.place)) {
        auto *grid=gridAt(to,true);
        if(!grid) return fail(Problem::Missing);
        int skip=from.place==to.place && from.bag==to.bag ? origin : -1;
        const auto before=grid->cells;
        moved=insert(*grid,k,request,to.index,grid->capacity(),skip);
        if(raid && to.place==P::StoredBag)
            for(int i=0;i<grid->capacity();++i)
                if(before[i]!=grid->cells[i] && grid->cells[i]==k) {
                    grid->seen[id]|=1u<<i;
                    grid->deposited|=1u<<i;
                }
    } else if(isAmmo(k) && to.place==P::Wear && to.index>=0 && to.index<Head) {
        if(raid) return fail(Problem::UseReload);
        auto &arm=next.arms[to.index];
        if(!compatibleCharge(arm.frame,k)) return fail(Problem::Incompatible);
        if(!arm.accepts(k)) {
            refund=arm.ammo();
            returned=arm.unload();
        }
        arm.choose(k);
        moved=arm.topUp(request);
        if(moved<=0) return fail(Problem::AlreadyFull);
    } else return fail(Problem::WrongSlot);
    if(!moved || (c.quantity && moved!=request)) {
        if((to.place==P::Auto || to.place==P::Cell) && !next.capacity() && !usable(k) && !isAmmo(k))
            return fail(Problem::NeedPack);
        return fail(Problem::NoRoom);
    }
    if(from.place==P::Store) {
        if(to.place!=P::Store && !store.pullStack(k,moved,origin)) return fail(Problem::Missing);
    } else if(from.place==P::Cell) reduce(next,origin,moved);
    else reduce(*gridAt(from,false),origin,moved);
    if(returned) {
        if(external) {
            if(!store.add(refund,returned))return fail(Problem::NoRoom);
        } else if(next.addStack(refund,returned)!=returned)return fail(Problem::NoRoom);
    }
    packs.prune();stock.prune();
    next.packedKg=packs.weight();
    if(next.weight()>std::max(allowed,gear.weight())+.0001f) return fail(Problem::Overweight);
    if(!next.valid(boostedLoad) || !packs.valid(next) || !store.validLayout() || !stock.valid(store))
        return fail(Problem::Incompatible);
    if(preview) return true;
    gear=next;
    packed=std::move(packs);
    if(external) {
        std::swap(raid ? loot[player.opened].bag : profile.stash,store);
        (raid ? loot[player.opened].packs : profile.stored)=std::move(stock);
        const auto &sites=world(bits).sites;
        if (raid && (player.opened>=int(sites.size()) || !sites[player.opened].loose()))
            stockChanged(player.opened,store,id);
    } else if(drop) {
        if(pile<0) {
            pile=int(loot.size());
            loot.push_back({a[id].pos,2});
        }
        std::swap(loot[pile].bag,store);
        if (player.opened==pile) loot[pile].searched=true;
        stockChanged(pile,store,id);
    }
    if(raid) emit(Sound::Clink,id,a[id].pos,.33f);
    return true;
}
} // namespace dc
