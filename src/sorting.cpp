#include "game.hpp"

namespace dc {
namespace {
using P=Place;
// Two independent stock grids. Nothing passes through the equipped bag,
// and neither an item's weight nor the size of that bag limits sorting.
struct Stock {
    Bag &bag;
    Pockets &packs;

    Pocket *grid(Slot s,bool create=false) {
        if (!insideBag(s.place)) return nullptr;
        auto type=packs.type(s.bag,&bag,nullptr);
        if (!holdsItems(type)) return nullptr;
        if (create) return &packs.nodes.try_emplace(s.bag,type).first->second;
        auto it=packs.nodes.find(s.bag);
        return it==packs.nodes.end() ? nullptr : &it->second;
    }
    int stack(Item k,int units,Slot to) {
        if (stockSlot(to.place)) {
            if (to.index>=0 && bag.stackAt(to.index)==k)
                units=std::min(units,maxStack(k)-bag.unitsAt(to.index));
            return bag.putStack(k,units,to.index) ? units : 0;
        }
        auto *p=grid(to,true);
        return p ? p->addStack(k,units,to.index) : 0;
    }
    bool fit(Item mod,Slot to,Item receiver) {
        const int socket=items[mod].slot;
        if (!isFrame(receiver) || !isModule(mod) || socket<0 || socket>=partCount) return false;
        KitIndex *record=&packs;
        uint32_t key;
        if (stockSlot(to.place)) {
            if (to.index!=receiver || !bag.hasCopy(receiver,to.bag)) return false;
            key=Pockets::storeKey(receiver,to.bag);
        } else {
            auto *p=grid(to);
            if (!p || to.index<0 || to.index>=p->capacity() || p->cells[to.index]!=receiver) return false;
            record=p;
            key=uint32_t(to.index);
        }
        auto kit=record->kitAt(key);
        if (kit.frame==None) kit.frame=receiver;
        if (kit.parts[socket]!=None || kit.frame!=receiver || !frameAccepts(receiver,mod)) return false;
        kit.parts[socket]=mod;
        if(kit.charge>kit.capacity()) {
            if(!bag.add(kit.ammo(),kit.charge-kit.capacity()))return false;
            kit.charge=uint8_t(kit.capacity());
        }
        if (!kit.valid()) return false;
        record->setKit(key,kit);
        return true;
    }
};

bool transferStock(Stock out,Stock in,const Command &c) {
    auto from=c.from,to=c.to;
    const auto k=Item(c.k);
    if (isStackable(k)) {
        if(c.target!=None) return false;
        auto *p=out.grid(from);
        const int index=p ? from.index : out.bag.stackPos(k,from.bag);
        if (!stockSlot(from.place) && (!p || index<0 || index>=p->capacity() || p->cells[index]!=k)) return false;
        const int count=p ? p->units(index) : out.bag.unitsAt(index);
        if (!count || c.quantity>count) return false;
        int n=in.stack(k,c.quantity ? c.quantity : count,to);
        if (!n || (c.quantity && n!=c.quantity)) return false;
        if (!p) return out.bag.pullStack(k,n,index);
        p->set(index,n==count ? None : k,false,0,0,count-n);
        return true;
    }
    if (c.quantity>1) return false;
    uint8_t loss=0;
    Kit kit;
    Pockets branch;
    if (stockSlot(from.place)) {
        if (!out.bag.hasCopy(k,from.bag)) return false;
        const auto key=Pockets::storeKey(k,from.bag);
        if (holdsItems(k)) out.packs.detach(key,branch);
        else if (isFrame(k)) kit=out.packs.kitAt(key);
        else if (isArmour(k)) loss=out.packs.lossAt(key);
        if (!out.packs.removeEmpty(out.bag,k,from.bag)) return false;
    } else {
        auto *p=out.grid(from);
        int i=from.index;
        if (!p || i<0 || i>=p->capacity() || p->cells[i]!=k) return false;
        if (holdsItems(k)) out.packs.detach(p->children[i],branch);
        loss=p->loss[i];
        kit=p->kitAt(i);
        p->set(i,None);
    }
    if (c.target!=None) return in.fit(k,to,c.target);
    bool turn=c.rotated;
    if (stockSlot(to.place)) {
        int copy=in.bag[k];
        if (to.index< -1 || !in.bag.add(k) || (to.index>=0 && !in.bag.place(k,to.index,turn,copy))) return false;
        auto key=Pockets::storeKey(k,copy);
        if (holdsItems(k)) in.packs.attach(key,branch,k);
        if (isArmour(k)) in.packs.setLoss(key,loss);
        if (isFrame(k)) in.packs.setKit(key,kit);
    } else {
        auto *p=in.grid(to,true);
        if (!p) return false;
        int i=to.index==-1 ? p->space(k,turn) : to.index;
        if (!p->fitsAt(i,k,turn)) return false;
        uint32_t child=holdsItems(k) ? in.packs.allocate() : 0;
        if (child) in.packs.attach(child,branch,k);
        p->set(i,k,turn,child,loss,1,kit);
    }
    return true;
}
void swapTable(Profile &p) {
    std::swap(p.stash,p.table);
    std::swap(p.stored,p.staged);
}
} // namespace
bool Game::tableTransfer(int id,Command c,bool preview) {
    auto &p=user[id];
    if (externalSlot(c.from.place) && externalSlot(c.to.place) &&
        tableSlot(c.from.place)!=tableSlot(c.to.place)) {
        auto next=p;
        Stock stash{next.stash,next.stored},table{next.table,next.staged};
        bool taking=tableSlot(c.from.place);
        if (!transferStock(taking ? table : stash,taking ? stash : table,c)) return fail(Problem::NoRoom);
        next.stored.prune();
        next.staged.prune();
        if (!next.valid()) return fail(Problem::Incompatible);
        if (!preview) p=std::move(next);
        return true;
    }
    // Reuse the normal transaction for gear, reordering, fitting and cycles.
    // Commands never cross a raid boundary or land in the ground pile.
    auto translate=[](Slot &s) {
        if (s.place==P::Table) s.place=P::Store;
        else if (s.place==P::TableBag) s.place=P::StoredBag;
    };
    translate(c.from);
    translate(c.to);
    swapTable(p);
    bool ok=transfer(id,c,preview);
    swapTable(p);
    return ok;
}

bool Profile::clearTable() {
    if(!table.slots()) return true;
    auto next=*this;
    Stock src{next.table,next.staged},dest{next.stash,next.stored};
    // Pack large objects first. Commit the entire return or leave the
    // original layout and every child exactly where the player put them.
    for (int k=0;k<Count;k++) if (!isStackable(k)) {
        while (next.table[k])
            if (!transferStock(src,dest,{Action::Move,k,-1,{P::Table,k,uint32_t(next.table[k]-1)},{P::Store}}))
                return false;
    }
    for(int i=0;i<storeSize;i++) {
        Item k=next.table.stackAt(i);
        if(k!=None && !transferStock(src,dest,{Action::Move,k,-1,{P::Table,k,uint32_t(i+1)},{P::Store}}))
            return false;
    }
    if (next.table.slots() || !next.staged.empty() || !next.valid()) return false;
    *this=std::move(next);
    return true;
}
} // namespace dc
