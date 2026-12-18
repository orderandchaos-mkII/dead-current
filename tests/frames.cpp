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
    return a.frame==b.frame && a.parts==b.parts && a.charge==b.charge && a.ammo()==b.ammo() && a.mode==b.mode;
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
        CHECK(sockets==(isSidearm(frame)?6:isShotgun(frame)?8:10));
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
    if(hasCoil(frame))kit.mode=2;
    kit.choose(ammoTypes(frame)[3]);
    kit.charge=uint8_t(kit.capacity());
    return kit;
}
void physicalCopies(Item frame) {
    Game g(1912);
    auto &u=g.user[0];
    u.stash={};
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
void selectors() {
    for(Item f:frames) {
        Game g(1979);
        auto &l=g.user[0].gear;
        l={};
        l.active=fits(f);
        Kit base{f};
        base.charge=1;
        l.arms[l.active]=base;
        CHECK(!g.command(0,{A::CoilMode,-1}));
        for(int i=0;i<3;++i)
            CHECK(g.command(0,{A::CoilMode,l.active})==hasCoil(f));
        CHECK(same(base,l.arms[l.active]));
        CHECK(g.command(0,{A::Deploy}));
        auto &b=g.p[0];
        auto &k=b.gear.arms[b.gear.active];
        CHECK(k.frame==f);
        auto change=[&](){return g.command(0,{A::CoilMode});};
        if(!hasCoil(f)) {
            CHECK(!change());
            k.mode=1;
            CHECK(!k.valid());
            continue;
        }
        CHECK(change() && k.mode==1 && !change());
        CHECK(k.valid() && k.power()<base.power() && k.reportGain()<base.reportGain() &&
              k.cooldown()<base.cooldown() && k.kickDegrees()<base.kickDegrees());
        b.cd=0;
        CHECK(change() && k.mode==2);
        CHECK(k.valid() && k.power()>base.power() && k.reportGain()>base.reportGain() &&
              k.cooldown()>base.cooldown() && k.kickDegrees()>base.kickDegrees());
        b.cd=0;
        b.reload=1;
        CHECK(!change() && k.mode==2);
        b.reload=0;
        g.emit(Sound::Pulse,0,g.a[0].pos,k.reportGain());
        CHECK(g.events.back().timbre==2);
        CHECK(change() && same(k,base));
        k.mode=3;
        CHECK(!k.valid());
    }
    Kit fast{Keel,{None,Flux,None,Cascade,None,None,Rake,None,Stub,QuickMag}};
    CHECK(fast.valid() && fast.cooldown()==fast.cycleEnd());
    Kit drum{Keel,{None,Drum,None,None,None,None,None,None,None,WellMag}};
    CHECK(drum.valid() && drum.capacity()==26 && drum.reloadSeconds()>fast.reloadSeconds());
}
void availability() {
    for(int district=0;district<districtCount;district++) {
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
    selectors();
    combinations();
    for (Item frame:frames) {
        physicalCopies(frame);
        trigger(frame);
    }
    availability();
} catch(const std::exception &error) {std::cerr<<error.what()<<'\n';return 1;}
