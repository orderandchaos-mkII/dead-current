#include "game.hpp"

namespace dc {
bool WeaponBuild::valid() const {
    if(frame==None)return *this==WeaponBuild{};
    if(!isFrame(frame) || !Kit{frame,parts}.valid() || !name[0] || name[0]==' ' || name.back())return false;
    bool end=false;
    char previous=0;
    for(char ch:name) {
        if(!ch) {
            if(previous==' ')return false;
            end=true;
        } else if(end || !((ch>='a'&&ch<='z') || (ch>='A'&&ch<='Z') ||
                             (ch>='0'&&ch<='9') || ch==' ' || ch=='-' || ch=='.'))return false;
        previous=ch;
    }
    return true;
}

// Resolve the frame at its physical address, even if the gun is fresh and
// has no KitIndex record. Never fall back to the active gun on a stale key.
Kit Profile::weapon(Slot s) const {
    if(s.index<0)return {};
    Item frame=None;
    const auto &tree=tableSlot(s.place)?staged:externalSlot(s.place)?stored:packed;
    if(stockSlot(s.place)) {
        const Bag &stock=s.place==Place::Table?table:stash;
        if(!isFrame(s.index) || !stock.hasCopy(s.index,s.bag))return {};
        frame=Item(s.index);
    } else if(insideBag(s.place)) {
        const auto *pocket=tree.get(s.bag);
        if(!pocket || s.index>=pocket->capacity())return {};
        frame=pocket->cells[s.index];
    } else if(!s.bag && (s.place==Place::Cell || s.place==Place::Wear)) {
        frame=gear.at(s);
    }
    if(!isFrame(frame))return {};
    Kit kit=tree.assembly(s,frame,gear);
    return kit.frame==None ? Kit{frame} : kit;
}

std::array<int,Count> Profile::spares() const {
    std::array<int,Count> stock{};
    for(int i=0;i<Count;++i)if(isModule(i))stock[i]=stash[i]+table[i];
    for(Item k:gear.cells)if(isModule(k))++stock[k];
    for(auto *tree:{&stored,&staged,&packed})
        for(const auto &[key,pocket]:tree->nodes)
            for(Item k:pocket.cells)if(isModule(k))++stock[k];
    return stock;
}

namespace {
bool takeSpare(Profile &u,Item k) {
    if(u.stash[k])return u.stash.take(k);
    if(u.table[k])return u.table.take(k);
    for(auto *tree:{&u.stored,&u.staged,&u.packed})
        for(auto &[key,pocket]:tree->nodes)
            for(int i=0;i<pocket.capacity();++i)if(pocket.cells[i]==k) {
                pocket.set(i,None);
                return true;
            }
    for(int i=0;i<cellCount;++i)if(u.gear.cells[i]==k) {
        u.gear.set(i,None);
        return true;
    }
    return false;
}

void putWeapon(Profile &u,Slot s,const Kit &kit) {
    auto &tree=tableSlot(s.place)?u.staged:externalSlot(s.place)?u.stored:u.packed;
    if(s.place==Place::Wear)u.gear.arms[s.index]=kit;
    else if(stockSlot(s.place))tree.setKit(Pockets::storeKey(kit.frame,s.bag),kit);
    else if(s.place==Place::Cell)tree.setKit(Pockets::cellKey(s.index),kit);
    else tree.nodes.at(s.bag).setKit(s.index,kit);
    u.gear.packedKg=u.packed.weight();
}
} // namespace

// Single host-authoritative transaction for a one-part change, a complete
// saved build, or loading a stored gun. Never equip it as an intermediate step.
bool Game::workshopCommand(int id,const Command &c,bool preview) {
    if(id<0 || id>=clients || a[id].hp>0)return fail(Problem::Workbench);
    auto &u=user[id];
    if(c.op==Action::ForgetBuild) {
        if(c.k<0 || c.k>=buildLimit || c.build.frame==None || !(u.builds[c.k]==c.build))return fail(Problem::Missing);
        if(!preview)u.builds[c.k]={};
        return true;
    }
    const auto old=u.weapon(c.from);
    if(old.frame==None || old.frame!=c.original.frame || old.parts!=c.original.parts ||
       old.charge!=c.original.charge || old.spent!=c.original.spent || old.payload!=c.original.payload)
        return fail(Problem::Missing);
    if(c.op==Action::SaveBuild) {
        if(c.k<0 || c.k>=buildLimit || !c.build.valid() || c.build.frame!=old.frame || c.build.parts!=old.parts)
            return fail(Problem::Incompatible);
        // An update is allowed only for the named preset the player selected.
        auto &entry=u.builds[c.k];
        if(entry.frame!=None && (entry.frame!=old.frame || entry.name!=c.build.name))return fail(Problem::Locked);
        for(int i=0;i<buildLimit;++i)if(i!=c.k && u.builds[i].frame==old.frame && u.builds[i].name==c.build.name)
            return fail(Problem::Locked);
        if(!preview)entry=c.build;
        return true;
    }
    Kit gun=old;
    Profile next=u;
    if(c.op==Action::Refit) {
        if(c.build.frame!=old.frame)return fail(Problem::Incompatible);
        gun.parts=c.build.parts;
        const int excess=std::max(0,int(gun.charge)-gun.capacity());
        gun.charge-=excess;
        if(!gun.valid())return fail(Problem::Incompatible);
        // Free the incoming parts' squares before returning *any* old parts.
        for(int i=0;i<partCount;++i)
            if(gun.parts[i]!=old.parts[i] && gun.parts[i]!=None && !takeSpare(next,gun.parts[i]))
                return fail(Problem::Missing);
        for(int i=0;i<partCount;++i)
            if(gun.parts[i]!=old.parts[i] && old.parts[i]!=None && !next.stash.add(old.parts[i]))
                return fail(Problem::NoRoom);
        if(excess && !next.stash.add(gun.ammo(),excess))return fail(Problem::NoRoom);
    } else if(c.op==Action::BenchLoad) {
        if(!compatibleCharge(gun.frame,c.k))return fail(Problem::Incompatible);
        const Item incoming=Item(c.k),outgoing=gun.ammo();
        const int returned=incoming!=outgoing ? gun.unload() : 0;
        const int amount=gun.topUp(next.stash[incoming]);
        if(amount<=0)return fail(gun.reloadRoom()?Problem::NoAmmo:Problem::AlreadyFull);
        if(!next.stash.pullStack(incoming,amount))return fail(Problem::Missing);
        if(returned && !next.stash.add(outgoing,returned))return fail(Problem::NoRoom);
        gun.choose(incoming);
    } else return fail(Problem::Incompatible);
    putWeapon(next,c.from,gun);
    if(next.gear.weight()>maxLoad+.0001f)return fail(Problem::Overweight);
    if(!next.valid())return fail(Problem::Incompatible);
    if(!preview)u=std::move(next);
    return true;
}
} // namespace dc
