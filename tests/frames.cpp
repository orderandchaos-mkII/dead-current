#include "net.hpp"
#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace dc;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#expr); } while(false)

namespace {
using P=Place;
using A=Action;
bool same(const Kit &a,const Kit &b) {
    return a.frame==b.frame && a.parts==b.parts && a.charge==b.charge && a.ammo()==b.ammo() && a.spent==b.spent;
}
void profiles() {
    CHECK(frameIndex(None)==-1 && frameIndex(Oracle)==-1 && !frameAccepts(None,Torch));
    CHECK(Kit{Keel}.power()>Kit{Lumen}.power() && Kit{Keel}.pulse().drop(80)<Kit{Lumen}.pulse().drop(80));
    CHECK(Kit{Shrike}.cooldown()<Kit{Vesper}.cooldown() && Kit{Morrow}.power()>Kit{Kite}.power());
    CHECK(Kit{Breaker}.reloadSeconds(1)<Kit{Breaker}.reloadSeconds(5));
    CHECK(Kit{Toll}.reloadSeconds()<Kit{Breaker}.reloadSeconds());
    CHECK(Kit{Toll}.semiAuto() && Kit{Morrow}.semiAuto() && !Kit{Shrike}.semiAuto());
    for(int i=0;i<frameCount;++i) {
        const Item k=frames[i];
        Kit kit{k};
        CHECK(frameIndex(k)==i && kit.valid());
        CHECK(isGear(k) && !fitsRig(k) && fits(k)==(isSidearm(k) ? Holster : Sling));
        CHECK(kit.capacity()>0 && kit.cooldown()>0 && kit.reloadSeconds()>0);
        CHECK(kit.ammo()!=kit.alternate() && isAmmo(kit.ammo()) && isAmmo(kit.alternate()));
        CHECK(kit.power()>0 && kit.pulse().range>0);
        int kinds=0;
        for(int i=0;i<Count;++i) if (compatibleCharge(k,i)) ++kinds;
        CHECK(kinds==4);
        for(auto fuel:ammoTypes(k)) {
            kit.choose(fuel);
            CHECK(kit.valid() && kit.ammo()==fuel);
            CHECK(kit.power()>0 && kit.pulse().range>0);
            CHECK(kit.extraWeight()==0 && isStackable(fuel));
            kit.charge=1;
            CHECK(kit.extraWeight()==items[fuel].kg);
            for(auto other:ammoTypes(k)) CHECK(kit.accepts(other)==(fuel==other));
            kit.charge=0;
        }
    }
}
// Enumerate the actual cross-product, including empty sockets. A part
// advertised for a frame has to occur in at least one complete legal build.
void combinations() {
    std::array<int,Count> hosts{};
    for(Item frame:frames) {
        std::array<vector<Item>,partCount> options;
        std::array<bool,Count> seen{};
        for(int slot=0;slot<partCount;slot++) options[slot].push_back(None);
        for(int k=0;k<Count;k++) {
            if(!frameAccepts(frame,k))continue;
            CHECK(isModule(k) && items[k].slot>=0 && items[k].slot<partCount);
            options[items[k].slot].push_back(Item(k));
        }
        int sockets=0;
        for(int i=0;i<partCount;++i) {
            CHECK(frameSlot(frame,i)==(options[i].size()>1));
            sockets+=frameSlot(frame,i);
        }
        CHECK(sockets==(isSidearm(frame)?6:isShotgun(frame)?8:11));
        int legal=0,filled=0;
        Kit kit{frame};
        auto walk=[&](auto &self,int slot)->void {
            if(slot<partCount) {
                for(Item k:options[slot]) {
                    kit.parts[slot]=k;
                    self(self,slot+1);
                }
                return;
            }
            if(!kit.valid())return;
            ++legal;
            if(kit.fitted()==sockets)++filled;
            for(Item k:kit.parts)if(k!=None)seen[k]=true;
            CHECK(kit.capacity()>0 && kit.cooldown()>0 && kit.reportGain()>0 && kit.recoilScale()>0);
            CHECK(kit.reloadSeconds()>0 && kit.reloadSeconds()*2.38f<8.f);
            CHECK(!kit.zoom() || kit.minZoom()<=kit.zoom());
            for(auto fuel:ammoTypes(frame)) {
                kit.choose(fuel);
                const auto profile=kit.pulse();
                CHECK(profile.power>0 && profile.range>0 && std::isfinite(profile.drop(100)));
            }
            kit.choose(ammoFor(frame));
        };
        walk(walk,0);
        CHECK(legal>1 && filled>0);
        for(int i=0;i<Count;i++) {
            CHECK(seen[i]==frameAccepts(frame,i));
            if(seen[i])++hosts[i];
        }
        std::cout<<items[frame].name<<"  "<<sockets<<" slots, "<<legal<<" builds, "<<filled<<" fully fitted\n";
    }
    for(int i=0;i<Count;++i) if (isModule(i) && items[i].slot>=0) CHECK(hosts[i]>=2);
}
Kit equipped(Item frame) {
    Kit kit{frame};
    kit.parts[0]=isSidearm(frame)?Pinpoint:frameAccepts(frame,Horizon)?Horizon:Prism;
    if(frameAccepts(frame,Drum))kit.parts[1]=Drum;
    kit.parts[2]=isShotgun(frame)?Choke:Veil;
    kit.parts[3]=Gyro;
    kit.parts[4]=Laser;
    kit.parts[5]=Spur;
    if(!isSidearm(frame)) {
        kit.parts[6]=Post;
        kit.parts[7]=Cradle;
        kit.parts[8]=Lance;
    }
    for(Item mag : {WellMag, SpineMag, HeelMag})if(frameAccepts(frame,mag))kit.parts[9]=mag;
    if(hasCoil(frame))kit.parts[coilSlot]=RedlineCoil;
    kit.choose(ammoTypes(frame)[3]);
    kit.charge=uint8_t(kit.capacity());
    if(hasCoil(frame))CHECK(kit.drawShot() && kit.spent==3);
    return kit;
}
void physicalCopies(Item frame) {
    Game g(1912);
    auto &u=g.user[0];
    u.emptyStash();
    u.gear={};
    u.gear.worn[Backpack-Head]=Hauler;
    const int slot=fits(frame);
    const Kit build=equipped(frame);
    CHECK(build.valid() && build.laser());
    u.gear.active=slot;
    u.gear.arms[slot]=build;
    const auto before=u.gear.weight();
    CHECK(u.valid() && before<maxLoad);
    const Slot worn{P::Wear,slot},stock{P::Store},equip{P::Equip},bag{P::Cell,readyCount};
    auto move=[&](Slot src,Slot dst){
        Command c{A::Move,frame,g.a[0].hp>0?g.p[0].opened:-1,src,dst};
        if (!g.transfer(0,c,true) || !g.command(0,c))
            throw std::runtime_error(string(items[frame].name)+" move "+std::to_string(int(src.place))+" to "+
                                     std::to_string(int(dst.place))+" failed with "+explain(g.problem));
    };
    move(worn,stock);
    CHECK(u.stash[frame]==1 && same(u.stored.kitAt(Pockets::storeKey(frame)),build));
    CHECK(u.stash.arrange(true) && u.stash.validLayout());
    std::stringstream save;
    CHECK(writeProfile(save,u) && save.str().substr(0,4)=="DC17");
    Profile copy;
    CHECK(readProfile(save,copy) && copy.valid());
    u=std::move(copy);
    move(stock,bag);
    CHECK(same(u.packed.kitAt(Pockets::cellKey(readyCount)),build));
    CHECK(std::abs(before-u.gear.weight())<.001f);
    move(bag,equip);
    CHECK(same(u.gear.arms[slot],build) && g.command(0,{A::Deploy}));
    Snapshot snap;
    CHECK(decodeSnapshot(encodeSnapshot(g,0),snap));
    CHECK(same(snap.player.kit(),build));
    move(worn,{P::Ground});
    CHECK(g.loot.back().bag[frame]==1);
    CHECK(same(g.loot.back().packs.kitAt(Pockets::storeKey(frame)),build));
    CHECK(g.command(0,{A::Inspect,int(g.loot.size())-1}));
    move(stock,equip);
    CHECK(same(g.p[0].kit(),build));
    g.settle(0,true);
    CHECK(u.valid() && same(u.gear.arms[slot],build));
}
void trigger(Item frame) {
    Game g(1042);
    auto &u=g.user[0];
    u.gear={};
    auto &l=u.gear;
    l.active=fits(frame);
    auto &arm=l.arms[l.active];
    arm.frame=frame;
    const int full=arm.capacity();
    arm.charge=uint8_t(full);
    l.set(0,ammoFor(frame),false,0,2);
    CHECK(g.command(0,{A::Deploy}));
    for(int i=clients;i<actors;i++)g.a[i].hp=0;
    auto &b=g.p[0];
    auto &button=g.input[0].fire;
    button=1;
    g.step();
    CHECK(b.energy()==full-1);
    const int ticks=int(std::ceil(b.kit().cooldown()/tick))+1;
    for(int i=0;i<ticks;i++)g.step();
    if(b.kit().semiAuto()) {
        CHECK(b.energy()==full-1);
        button=0;
        g.step();
        button=1;
        g.step();
    }
    CHECK(b.energy()==full-2);
    button=0;
    CHECK(b.gear.reloadAmount()==2 && g.command(0,{A::Reload}));
    CHECK(std::abs(b.reloadSpan-b.kit().reloadSeconds(2))<.0001f);
    const float lead=frame==Breaker?.485f:frame==Keel?.43f:0.f;
    CHECK(std::abs(b.reload-b.reloadSpan-std::max(0.f,lead-b.shotAge))<.0001f);
    for(int i=0;i<180 && b.reload;i++)g.step();
    CHECK(b.energy()==full && !b.reload && !b.reserve());
}
void coils() {
    for(Item f:frames) {
        Kit base{f};
        base.charge=base.capacity();
        CHECK(base.shots()==base.capacity());
        for(Item part:{DuskCoil,RedlineCoil}) {
            Kit k=base;
            k.parts[coilSlot]=part;
            CHECK(k.valid()==hasCoil(f));
            if(!hasCoil(f))continue;
            const bool quiet=part==DuskCoil;
            CHECK((k.power()<base.power())==quiet && (k.pulse().range<base.pulse().range)==quiet);
            CHECK((k.reportGain()<base.reportGain())==quiet && (k.cooldown()<base.cooldown())==quiet);
            CHECK((k.kickDegrees()<base.kickDegrees())==quiet);
            CHECK(k.capacity()==base.capacity() && k.shots()==(quiet?k.capacity()*3/2:k.capacity()*2/3));
            for(auto pack:ammoTypes(f))for(Item mag:{None,QuickMag,WellMag,SpineMag}) {
                if(mag!=None && !frameAccepts(f,mag))continue;
                Kit test=k;
                test.choose(pack);
                test.parts[9]=mag;
                test.charge=test.capacity();
                CHECK(test.valid());
                const int total=test.fullShots();
                for(int n=0;n<total;n++) {
                    CHECK(test.shots()==total-n && test.drawShot() && test.valid());
                    CHECK(test.availableTicks()==test.capacity()*6-(n+1)*(quiet?4:9));
                }
                const auto last=test;
                CHECK(!test.shots() && !test.drawShot() && same(test,last));
            }
        }
    }
    Game g(1979);
    auto &u=g.user[0];
    u.emptyStash();u.gear={};
    u.gear.active=Sling;
    auto &bench=u.gear.arms[Sling];
    bench=Kit{Lumen,{},12};
    const Slot socket{P::Mount,mount(Sling,coilSlot)};
    auto fit=[&](Item part) {
        return g.command(0,{A::Move,part,-1,{P::Store,part},socket});
    };
    CHECK(!fit(DuskCoil) && !bench.fitted());
    CHECK(u.stash.add(DuskCoil) && u.stash.add(RedlineCoil));
    CHECK(fit(DuskCoil) && bench.shots()==18 && !u.stash[DuskCoil]);
    CHECK(bench.drawShot() && bench.shots()==17 && bench.availableTicks()==68);
    CHECK(fit(RedlineCoil) && bench.shots()==7 && bench.availableTicks()==68 && u.stash[DuskCoil]);
    CHECK(fit(DuskCoil) && bench.shots()==17 && bench.availableTicks()==68 && u.stash[RedlineCoil]);
    CHECK(g.command(0,{A::Deploy}));
    auto &b=g.p[0];
    auto &gun=b.gear.arms[Sling];
    g.input[0].fire=1;
    g.step();
    CHECK(b.energy()==16 && gun.availableTicks()==64);
    g.emit(Sound::Pulse,0,g.a[0].pos,gun.reportGain());
    CHECK(g.events.back().timbre==1);
    CHECK(b.gear.addStack(LumenShard,2)==2 && b.gear.reloadAmount()==1);
    CHECK(b.gear.fill(Sling)==1 && gun.shots()==17 && gun.availableTicks()==70);
    CHECK(b.gear.addStack(LumenCinder,3)==3 && b.gear.changeCharge(Sling));
    CHECK(gun.ammo()==LumenCinder && gun.shots()==4 && gun.spent==0 && b.gear.count(LumenShard)==12);
    CHECK(gun.unload()==3 && !gun.drawShot());
    gun.charge=1;
    gun.parts[coilSlot]=RedlineCoil;
    CHECK(!gun.drawShot() && gun.charge==1 && !gun.shots());
    Loadout reserve{};
    reserve.arms[Sling]=gun;
    CHECK(!reserve.hasAmmo(Sling));
    CHECK(reserve.addStack(LumenShard,1)==1 && !reserve.hasAmmo(Sling));
    CHECK(reserve.addStack(LumenShard,1)==1 && reserve.hasAmmo(Sling));
    CHECK(reserve.changeCharge(Sling) && reserve.arms[Sling].shots()==1);
    CHECK(reserve.arms[Sling].drawShot() && !reserve.hasAmmo(Sling));
    CHECK(reserve.addStack(LumenShard,1)==1 && reserve.hasAmmo(Sling));
    CHECK(reserve.fill(Sling)==1 && reserve.arms[Sling].shots()==1);
    gun.parts[coilSlot]=None;
    CHECK(gun.drawShot() && gun.availableTicks()==0);
    gun.parts[coilSlot]=Coil;
    CHECK(!gun.valid()); // Contract salvage cannot act as a weapon mod.
    // At 2 E a Keel can hold a Dusk remainder too small for Redline
    // even with every slot occupied. A fresh unit must make it usable.
    Kit slim{Keel,{None,Flywheel,None,None,None,None,None,None,None,QuickMag,DuskCoil},2};
    CHECK(slim.valid() && slim.capacity()==2 && slim.drawShot() && slim.spent==4);
    slim.parts[coilSlot]=RedlineCoil;
    CHECK(slim.shots()==0 && slim.fullShots()==1);
    Loadout tiny{};
    tiny.active=Sling;
    tiny.arms[Sling]=slim;
    CHECK(!tiny.fill(Sling) && same(tiny.arms[Sling],slim));
    CHECK(tiny.addStack(LumenShard,2)==2 && tiny.hasAmmo(Sling));
    CHECK(tiny.reloadAmount()==1 && tiny.fill(Sling)==1);
    CHECK(tiny.count(LumenShard)==1 && tiny.arms[Sling].shots()==1 && !tiny.arms[Sling].spent);
    CHECK(!tiny.fill(Sling) && tiny.count(LumenShard)==1);
    CHECK(tiny.arms[Sling].drawShot() && tiny.fill(Sling)==1);
    CHECK(!tiny.count(LumenShard) && tiny.arms[Sling].availableTicks()==9 && tiny.arms[Sling].drawShot());
    auto &home=g.user[1];
    home.gear.arms[Sling]=slim;
    home.emptyStash();
    CHECK(home.stash.add(LumenShard,2));
    Command refill{A::BenchLoad,LumenShard};
    refill.from={P::Wear,Sling};
    refill.original=slim;
    CHECK(g.command(1,refill) && home.gear.arms[Sling].shots()==1 && home.stash[LumenShard]==1);
    home.gear.arms[Sling]=slim;
    CHECK(g.command(1,{A::Move,LumenShard,-1,{P::Store,LumenShard},{P::Wear,Sling}}));
    CHECK(!home.stash[LumenShard] && home.gear.arms[Sling].shots()==1);
    Kit fast{Keel,{None,Flux,None,Cascade,None,None,Rake,None,Stub,QuickMag}};
    CHECK(fast.valid() && fast.cooldown()==fast.cycleEnd());
    Kit drum{Keel,{None,Drum,None,None,None,None,None,None,None,WellMag}};
    CHECK(drum.valid() && drum.capacity()==26 && drum.reloadSeconds()>fast.reloadSeconds());
}
// A refit can leave any fraction in any magazine. A top-up from a
// split stack must be identical to one from a single large stack.
void energyConservation() {
    for(Item frame:frames)if(hasCoil(frame))
    for(Item mag:{None,QuickMag,WellMag,SpineMag}) {
        if(mag!=None && !frameAccepts(frame,mag))continue;
        for(Item core:{None,Flywheel,Reservoir,Drum,Flux})for(auto coil:windings) {
            Kit k{frame};
            k.parts[1]=core;
            k.parts[9]=mag;
            k.parts[coilSlot]=coil.part;
            for(int charge=0;charge<=k.capacity();++charge)for(int spent=0;spent<(charge?ticksPerUnit:1);++spent) {
                k.charge=charge;
                k.spent=spent;
                CHECK(k.valid());
                const int room=k.reloadRoom();
                Kit full=k;
                CHECK(full.topUp(room)==room && !full.reloadRoom() && full.shots()>0 && full.valid());
                while(full.shots()) {
                    const int prior=full.availableTicks();
                    CHECK(full.drawShot() && full.valid() && prior-full.availableTicks()==coil.draw);
                }
                CHECK(!full.drawShot());
                Kit split=k;
                for(int n=0;n<=room+1;++n) {
                    Kit single=k;
                    const int moved=single.topUp(n);
                    if(n)split.topUp(1);
                    CHECK(moved==std::min(n,room) && single.valid() && same(single,split));
                    const int loss=k.availableTicks()+ticksPerUnit*moved-single.availableTicks();
                    CHECK(loss>=0 && loss<ticksPerUnit);
                    if(loss)CHECK(spent && k.capacity()*ticksPerUnit-spent<coil.draw && single.shots()==1);
                    const int energy=single.availableTicks();
                    CHECK(single.unload()==energy/ticksPerUnit && single.availableTicks()==0);
                }
            }
        }
    }
}
void availability() {
    for(int district:dc::mapSize::rotation) {
        std::array<int,Count> found{};
        Game g(412);
        CHECK(g.selectDistrict(district));
        const auto &sites=world(g.bits).sites;
        for (int seed=0;seed<240;seed++) for(int i=0;i<int(sites.size());i++) {
            const auto &s=sites[i];
            if(s.loose() || s.hidden())continue;
            Loot box{s};
            stockContainer(box,seed,g.bits,i,1);
            CHECK(box.bag.arrange() && box.bag.validLayout() && box.packs.valid(box.bag));
            for(int k=0;k<Count;k++) if(box.bag[k])found[k]++;
            for(Item f:frames) if(box.bag[f]) {
                CHECK(box.bag[ammoFor(f)]>=stockLot(ammoFor(f))/2);
                if(s.pool==Pool::WeaponCase)CHECK(isSidearm(f));
                if(s.pool==Pool::WeaponCrate || s.pool==Pool::Pod)CHECK(!isSidearm(f));
            }
        }
        for(Item f:frames)CHECK(found[f]>0);
        for(int k=0;k<Count;k++)if(isAmmo(k) || (isModule(k) && items[k].slot>=0))
            CHECK(found[k]>0);
    }
}
}
int main() try {
    profiles();
    coils();
    energyConservation();
    combinations();
    for (Item frame:frames) {
        physicalCopies(frame);
        trigger(frame);
    }
    availability();
} catch(const std::exception &error) {std::cerr<<error.what()<<'\n';return 1;}
