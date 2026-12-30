#include "game.hpp"
#include "locks.hpp"

namespace dc {
const char *explain(Problem error) {
    static const char *const messages[] = {
        "Action unavailable", "Equip a backpack for cargo", "No free slot / move an item first",
        "Over the carry limit / unload some weight", "Unload items before removing or downsizing this gear",
        "That item does not fit here", "Incompatible modules / check dependencies",
        "Item no longer available", "Put a supply in a pocket or rig slot first",
        "Already full / item kept", "Equip compatible gear first", "Fit a torch to your helmet or active frame",
        "Fit night vision to a helmet first", "No frame in that slot", "Hands busy",
        "Storage limit reached", "Container out of reach", "Not enough CR in the stash",
        "Disabled region / use a trauma kit first", "A bag cannot contain itself", "Empty this container before trading it",
        "No matching ammo / unpack a stack", "Stack already full", "Use R to reload in a raid",
        "Socket occupied / remove the fitted mod first", "Still searching / only uncovered items can be taken", "Too winded",
        "Offer changed / ask the trader again", "Seller has no room for the payment", "Complete the required contract first",
        "Requires the safehouse workbench", "Effect already active / part kept",
        "Bring the matching room key", "Deploy with this key for contract credit"
    };
    static_assert(sizeof(messages) / sizeof(messages[0]) == size_t(Problem::Count));
    return messages[error < Problem::Count ? size_t(error) : 0];
}
int Kit::cycleTicks() const {
    return std::max(1,int(std::ceil(cooldown()*60.f-.0001f)));
}
AimHandling Kit::handling() const {
    // Weight already affects movement. Here placement matters. A heavy
    // rear brace settles the sight, a long lever at the muzzle tires it.
    struct Cost {int ms, hundredths;};
    constexpr Cost bases[]={{180,61},{160,74},{115,88},{255,36},{145,80},{135,75},{212,71},{160,96}};
    static_assert(std::size(bases)==frameCount);
    if(!isFrame(frame))return {180,0};
    auto [ms,sway]=bases[frameIndex(frame)];
    for(Item k:parts)switch(k) {
    case Pinpoint: ms-=8; sway+=9; break;
    case Prism: ms+=19;break;
    case Oracle: ms+=36;break;
    case Horizon: ms+=58;sway+=7;break;
    case Glass: ms+=23;sway+=6;break;
    case Reservoir: ms+=22;break;
    case Drum: ms+=42;sway+=12;break;
    case Flywheel: ms-=9;break;
    case Flux: sway+=8;break;
    case Hush: ms+=12;break;
    case Veil: ms+=20;sway+=7;break;
    case Choke: ms+=11;break;
    case Gyro: ms+=20;sway-=6;break;
    case Torch: ms+=10;break;
    case Laser: sway+=6;break;
    case Walnut: ms+=14;break;
    case Rake: ms-=18;sway+=18;break;
    case Post: ms+=19;break;
    case Cradle: ms+=32;sway-=16;break;
    case Strut: ms-=14;sway+=9;break;
    case Lance: ms+=36;sway+=19;break;
    case Stub: ms-=22;break;
    case QuickMag: ms-=6;break;
    case WellMag: ms+=24;break;
    case SpineMag: ms+=32;break;
    case HeelMag: ms+=14;break;
    case RedlineCoil: sway+=9;break;
    default:break;
    }
    return {std::max(80,ms),.01f*std::max(10,sway)};
}
Dispersion Kit::dispersion() const {
    // Quick close-range frames start tight, then open up if fired flat out.
    // Include different ammunition impulses without applying recoil twice.
    constexpr Dispersion bases[]={{26,6,23},{22,4.8f,24},{20,5,26},{32,9,17},
                                  {18,3.9f,25},{25,8,23},{24,10,20},{20,10,19}};
    static_assert(std::size(bases)==frameCount);
    if(!isFrame(frame))return {0,0,1};
    auto d=bases[frameIndex(frame)];
    d.hip*=(laser()?.66f:1.f)*(has(Stub)?.84f:has(Lance)?1.17f:1.f)*
           (has(Rake)?.91f:has(Post)?1.05f:1.f)*(has(Drum)?1.1f:1.f);
    d.impulse*=std::sqrt(kickDegrees()/Kit{frame}.kickDegrees())*
               (has(Flux)?1.14f:1.f)*(has(Cascade)?1.12f:1.f);
    d.decay*=(has(Post)?1.18f:1.f)*(has(Cradle)?1.14f:has(Strut)?.92f:1.f);
    return d;
}
float Kit::raise(float previous,bool sighted,float seconds) const {
    const float target=sighted?1.f:0.f;
    if(previous==target)return target;
    const float rate=sighted ? 2995.7323f/handling().ms : 19.f;
    const float next=target+(previous-target)*std::exp(-rate*seconds);
    return std::abs(target-next)<.0001f?target:next;
}
float Kit::kickDegrees() const {
    constexpr float rise[]{2.3f,1.38f,1.84f,4.12f,1.35f,3.72f,6.9f,8.7f};
    static_assert(std::size(rise)==frameCount);
    if(!isFrame(frame))return 0;
    const auto round=ammo();
    const float push=round>=Dross && round<=SaltShot ? .72f :
        round>=Aurora && round<=Furnace ? 1.22f :
        round==LumenCinder || round==Slug ? 1.1f : 1;
    return rise[frameIndex(frame)]*recoilScale()*push;
}
float Kit::scatterRadius(float range) const {
    if(!scatterLoad(ammo()))return 0;
    const float slope=frame==Toll?.061f:.038f;
    return range*slope*(ammo()==SaltShot?1.39f:1)*(has(Choke)?.56f:1)*
           (has(Stub)?1.15f:has(Lance)?.92f:1);
}
PulseProfile Kit::pulse() const {
    // Profiles belong to the charge. The frame contributes its own field
    // strength. The two optic sockets have no effect on the flight itself.
    PulseProfile p;
    switch (ammo()) {
    case LumenShard:   p={30,96,.28f};break;
    case LumenCinder:  p={38,71,.39f};break;
    case VesperRibbon: p={20,84,.32f};break;
    case VesperLace:   p={17,111,.25f};break;
    case KiteSpark:    p={17,65,.42f};break;
    case KiteWisp:     p={14,93,.29f};break;
    // Power is the whole shell. Buck distributes it over eight traces.
    case Buck:         p={96,26,.15f};break;
    case Slug:         p={71,68,.38f};break;
    case Dross:        p={18,63,.47f};break;
    case Fray:         p={13,48,.48f};break;
    case Damp:         p={11,36,.52f};break;
    case SaltShot:     p={54,19,.18f};break;
    case Aurora:       p={54,128,.22f};break;
    case Razor:        p={32,105,.23f};break;
    case Needle:       p={29,100,.21f};break;
    case Furnace:      p={107,91,.30f};break;
    default: return p;
    }
    if(frame==Lumen) {p.power+=4;p.range*=1.125f;}
    if(frame==Vesper) p.power+=2;
    if(frame==Keel) {p.power+=31;p.range*=1.68f;p.arc*=.74f;}
    if(frame==Shrike) {p.power-=3;p.range*=.79f;}
    if(frame==Morrow) {p.power+=16;p.range*=1.29f;}
    if(frame==Toll) {p.power-=11;p.range*=.76f;}
    if(has(Surge)){p.power+=10;p.range*=1.14f;}
    if(has(Hush)){p.power-=5;p.range*=.89f;}
    if(has(Veil)){p.power-=8;p.range*=.84f;}
    if(has(Flux))p.range*=.93f;
    if(has(Echo)){p.power+=5;p.range*=1.08f;}
    if(has(Gyro))p.arc*=.60f;
    if(has(Cascade))p.power*=.82f;
    if(has(Lance))p.range*=1.26f;
    if(has(Stub))p.range*=.82f;
    const auto &coil=winding();
    p.power*=coil.power;
    p.range*=coil.range;
    p.arc*=coil.arc;
    // Even the weakest combination must carry a measurable pulse.
    p.power=std::max(3.f,p.power);
    return p;
}
bool Kit::valid() const {
    if ((frame != None && !isFrame(frame)) || charge>capacity() ||
        spent>=ticksPerUnit || (spent && (!charge || !hasCoil(frame))) ||
        (payload!=None && (payload==ammoFor(frame) || !compatibleCharge(frame,payload))))
        return false;
    for (int i = 0; i < partCount; i++) {
        auto k = parts[i];
        if (k != None && (!frameAccepts(frame,k) || items[k].slot != i))
            return false;
    }
    return (!has(Echo) || has(Flux)) && !(has(Flux) && (has(Hush) || has(Veil))) &&
           (!has(Glass) || has(Prism) || has(Oracle));
}
float Kit::extraWeight() const {
    float kg=isFrame(frame) ? charge*items[ammo()].kg : 0;
    for (Item part:parts) if (isItem(part)) kg+=items[part].kg;
    return kg;
}
Item Loadout::at(Slot s) const {
    int i = s.index;
    if (i < 0)
        return None;
    switch (s.place) {
    case Place::Cell: return i < cellCount ? cells[i] : None;
    case Place::Wear: return wear(i);
    case Place::Mount:
        if (i < headMount) return arms[i / partCount].parts[i % partCount];
        return i == headMount ? helmetMod : i == chestMount ? armourMod : None;
    case Place::Quick: return i < keyCount ? quick[i] : None;
    default: return None;
    }
}
bool Loadout::accepts(int index, Item k) const {
    if (index < 0 || index >= cellCount || !isItem(k))
        return false;
    if (index < pocketCount) return footprint(k).area() == 1;
    if (index < readyCount) return wear(Rig) == Webbing && fitsRig(k);
    return index < readyCount + capacity();
}
bool Loadout::valid(float limit) const {
    if (active >= arms.size() || (helmetMod != None &&
         (wear(Head) == None || (helmetMod != Torch && helmetMod != NightGlass))) ||
        (armourMod != None && (wear(Body) == None || armourMod != Liner)))
        return false;
    for (int i = 0; i < WearCount; i++) {
        Item k = wear(i);
        if (k != None && fits(k) != (i == Back ? Sling : i))
            return false;
        if ((i == Head || i == Body) && wornLoss[i-Head] > (isArmour(k) ? 100 : 0))
            return false;
        if (i < Head && !arms[i].valid())
            return false;
        if (i < Head && k != None && wear(active) == None)
            return false;
    }
    if ((turns >> cellCount) || !(packedKg >= 0) || !(hiddenKg>=0 && hiddenKg<=limit)) return false;
    for(int slot:{Rig,Backpack}) if(unsearched[slot-Rig] && !holdsItems(wear(slot)))return false;
    uint64_t seen = 0;
    for (int i = 0; i < cellCount; i++) {
        if (extra[i]>=maxStack(cells[i])) return false;
        if (loss[i] > (isArmour(cells[i]) ? 100 : 0)) return false;
        if (cells[i] == None) {
            if (turned(i)) return false;
            continue;
        }
        uint64_t region = mask(i, cells[i], turned(i));
        if (!region || (region & seen)) return false;
        seen |= region;
    }
    for (Item k : quick)
        if (k != None && (!usable(k) || std::count(quick.begin(), quick.end(), k) > 1))
            return false;
    return weight() <= limit + .0001f;
}
template <class F> static void visitItems(const Loadout &l, F visit) {
    for(int i=0;i<cellCount;++i) if(l.cells[i]!=None) visit(l.cells[i],l.units(i));
    for(const auto &arm:l.arms) if(arm.charge && isFrame(arm.frame)) visit(arm.ammo(),arm.charge);
    for (int i = 0; i < WearCount; i++)
        if (l.wear(i) != None) visit(l.wear(i),1);
    for (int i = 0; i <= chestMount; i++) {
        Item k = l.at({Place::Mount, i});
        if (k != None) visit(k,1);
    }
}
float Loadout::weight() const {
    float kg = packedKg+hiddenKg;
    visitItems(*this, [&](Item k,int n) { kg += n*items[k].kg; });
    return kg;
}
Bag Loadout::contents() const {
    Bag bag{};
    visitItems(*this, [&](Item k,int n) { bag[k]+=n; });
    return bag;
}
void Loadout::selectAvailable() {
    if (active < arms.size() && wear(active) != None)
        return;
    active = wear(Sling) != None ? Sling : wear(Back) != None ? Back : wear(Holster) != None ? Holster : Sling;
}
void Loadout::clearGear() {
    auto bindings = quick;
    *this = {};
    quick = bindings;
}
Profile::Profile() {
    // Loaded magazines and loose stacks have different capacities.
    for (Item k : {Kite,Lumen}) {
        Kit &kit=gear.arms[fits(k)];
        kit.frame=k;
        kit.charge=kit.capacity();
    }
    gear.worn={Shell,Weave,Webbing,Courier};
    gear.quick={Bandage,Patch,Water,Ration,None,None,None};
    for(int i=0;i<pocketCount;i++)gear.set(i,gear.quick[i],false,0,maxStack(gear.quick[i]));
    gear.set(pocketCount,LumenShard,false,0,maxStack(LumenShard));
    gear.set(pocketCount+1,KiteSpark,false,0,maxStack(KiteSpark));

    // Leave one open square beside the starting cash for the first find.
    static const Bag spares=[] {
        Bag b{};
        b[Lumen]=1;
        b[Kite]=5;
        b[Shell]=b[Weave]=3;
        b.place(Lumen,storeWidth,false);
        for(int i=0;i<5;i++)b.place(Kite,i==4?3*storeWidth+6:4+(1+i/2)*storeWidth+2*(i%2),false,i);
        for(int i=0;i<3;i++){
            b.place(Shell,3*storeWidth+2*i,false,i);
            b.place(Weave,5*storeWidth+2*i,false,i);
        }
        b.putStack(Credits,200,0);
        b.putStack(LumenShard,maxStack(LumenShard),2);
        for(int i=0;i<5;i++){
            b.putStack(KiteSpark,maxStack(KiteSpark),3+i);
            b.putStack(Bandage,maxStack(Bandage),(4+i)*storeWidth+6);
            b.putStack(Patch,maxStack(Patch),(4+i)*storeWidth+7);
            b.putStack(Water,maxStack(Water),8*storeWidth+i);
            b.putStack(Ration,maxStack(Ration),9*storeWidth+i);
        }
        // Six pack-and-rig sets including the worn Courier and Web rig.
        // The spare Courier and rigs fill three columns beside the Satchels.
        b[Courier]=1;
        b[Satchel]=4;
        b[Webbing]=5;
        b.place(Courier,10*storeWidth,false);
        for(int i=1;i<=b[Webbing];i++)
            b.place(Webbing,(10+2*(i/3))*storeWidth+2*(i%3),false,i-1);
        for(int i=0;i<b[Satchel];i++)
            b.place(Satchel,(10+i)*storeWidth+6,false,i);
        return b;
    }();
    stash=spares;
    syncStash();
#ifdef DC_FULL_DISTRICTS
    stash.add(MatCloth); // The first manual dressing needs no raid or power.
#endif
}
// Count real units in every safehouse grid, including nested bags. A part
// can be traded or found on an unrelated corpse without changing any kills.
int Profile::specimenStock(Item part) const {
    if(!specimen(part))return 0;
    int stock=stash[part]+table[part]+gear.count(part);
    for(auto *tree:{&stored,&staged,&packed})
        for(const auto &[key,pocket]:tree->nodes)
            for(int i=0;i<pocket.capacity();++i)
                if(pocket.cells[i]==part)stock+=pocket.units(i);
    return stock;
}

bool Profile::valid() const {
    if(!wardrobe.valid() || !tolerance.valid() || !facilities.valid(done) || shelves>paidShelves || stash.rowLimit!=stashRows(done,shelves) ||
       table.rowLimit!=storeRows)return false;
    for(const auto &build:builds)if(!build.valid())return false;
    if(gear.hiddenKg || gear.unsearched[0] || gear.unsearched[1])return false;
    for(auto *tree:{&stored,&packed,&staged})
        for(auto &[key,pocket]:tree->nodes)if(pocket.partial || pocket.searchTag)return false;
    for(Item k:{RedReel,DiverBell})
        if(stash[k] || table[k] || gear.count(Item(k)) || stored.contains(Item(k)) ||
           staged.contains(Item(k)) || packed.contains(Item(k)))return false;
    if (legacyCredits < 0 || runs < 0 || !validProgress(accepted | secured,done) ||
        ((accepted | secured) & done) || (accepted & secured) || !gear.valid(boostedLoad) || !stash.validLayout() ||
        !stored.valid(stash) || !packed.valid(gear) || !table.validLayout() || !staged.valid(table))
        return false;
    constexpr float bounds[] = {600,1680,100,searchMastery};
    for (size_t i=0;i<xp.size();++i)
        if (!std::isfinite(xp[i]) || xp[i] < 0 || xp[i] > bounds[i])
            return false;
    return true;
}
bool Profile::canIssue(Item k) const {
    if(!isItem(k) || table[k] || staged.contains(k))return false;
    if(scrap(k)) {
        if(stash[k] || gear.count(k) || stored.contains(k) || packed.contains(k))return false;
        for(int j=0;j<jobCount;++j)
            if(enclosure[j]==k && (accepted&(1<<j)))return true;
        return false;
    }
    if (k == Kite)
        return gear.wear(Holster)==None && !stash[Kite] && !gear.count(Kite) &&
               !packed.contains(Kite) && !stored.contains(Kite) &&
               gear.weight()+items[Kite].kg+8*items[KiteSpark].kg<=maxLoad;
    if (k != Satchel || gear.wear(Backpack) != None || gear.weight() + items[Satchel].kg > maxLoad)
        return false;
    for (int i = Satchel; i <= Hauler; i++)
        if (stash[i] || table[i] || staged.contains(Item(i)))
            return false;
    return true;
}
bool Game::reachable(int id, int index) const {
    if (id<0 || id>=actors || index<0 || index>=int(loot.size()) || bags.claimed(index)) return false;
    const Vec pos=a[id].pos;
    const auto &sites=world(bits).sites;
    if(index<int(sites.size()) && locks::restricted(sites[index],bits))return false;
    if (index<int(sites.size()) && sites[index].level) {
        const auto &s=sites[index];
        // Each upstairs find belongs to its floor. A ground-level search cannot
        // reach through the slab even if both positions coincide on the map.
        return std::abs(a[id].floor(bits)-s.standY())<.22f && dist(pos,s.display())<2.48f &&
            Ray{pos,s.display(),a[id].eye(bits),s.sy+.2f}.loss(bits,true)==0;
    }
    // The Porter's four parcels share the body's support. Its deck is
    // replicated once, leaving the parcel tags free to identify each bag.
    const int body=loot[index].parcel()?luggageBody(index):-1;
    const auto &drop=loot[body>=0?body:index];
    if (drop.deck || a[id].deck) {
        const float y=elevation(drop.pos,bits)+drop.deck;
        const float offset=y-a[id].floor(bits);
        if(offset < -1.15f || offset > (drop.type==1?1.82f:1.15f))return false;
        if (index>=int(sites.size()))
            return dist(pos,drop.pos)<3.3f && Ray{pos,drop.pos,a[id].eye(bits),y+.39f}.loss(bits,true)==0;
    }
    if (index<int(sites.size()) && sites[index].hidden() && dist(pos,loot[index].pos)>1.46f)
        return false;
    if (index<int(sites.size()) && (sites[index].loose() || (mapSize::full && sites[index].shelf()))) {
        const Site &s=sites[index];
        const Vec toUser=pos-s.display(), outward=Vec{s.x,s.z}-s.display();
        const float d=toUser.len();
        if (d>2.55f || s.sy>a[id].eye(bits)+.81f) return false;
        if (mapSize::full && s.pool==Pool::Freight) {
            // The shell is solid cover. Reach its rim instead of tracing
            // through the lid to a point inside the box. Test the near face
            // from prone too, without accepting a point beyond a wall.
            const float eye=a[id].eye(bits);
            if (Ray{pos,s.display(),eye,s.sy+.68f}.loss(bits,true)==0) return true;
            const Vec f=s.facing();
            float scale=std::max(std::abs(f.x*toUser.x+f.z*toUser.z)/.337f,
                                 std::abs(f.x*toUser.z-f.z*toUser.x)/.492f);
            return scale>1 && Ray{pos,s.display()+toUser*(1/scale),eye,s.sy+.46f}.loss(bits,true)==0;
        }
        const bool oneSided=s.boot() || s.displayFrame();
        if (oneSided) {
            if (d>2.48f || dist(pos,s)>2.3f) return false;
            if (s.shelf() && toUser.x*outward.x+toUser.z*outward.z<=.08f) return false;
            const auto end=s.display()+outward*.49f;
            return clear(pos,s,bits) && Ray{pos,end,a[id].eye(bits),s.sy+.12f}.loss(bits,true)==0;
        }
        // Standard baked front approach stays valid for counters and recessed shelves.
        if (d<=2.48f && dist(pos,s)<=2.3f && (!s.shelf() || toUser.x*outward.x+toUser.z*outward.z>.08f)) {
            const auto end=s.display()+outward*.49f;
            if (clear(pos,s,bits) && Ray{pos,end,a[id].eye(bits),s.sy+.12f}.loss(bits,true)==0)
                return true;
        }
        // Allow approaching freestanding or tabletop crates/cases from any unobstructed side.
        const Vec dir=d>.01f ? toUser*(1.f/d) : Vec{0,0};
        const Vec nearFace=s.display()+dir*std::min(.38f,d*.45f);
        return Ray{pos,nearFace,a[id].eye(bits),s.sy+.16f}.loss(bits,true)==0 &&
               Ray{pos,s.display(),a[id].eye(bits),s.sy+.16f}.loss(bits,true)==0;
    }
    return dist(pos, loot[index].pos)<3.3f && clear(pos,loot[index].pos,bits);
}
void Game::appearance(int id) {
    auto &player = p[id];
    auto &l = player.gear;
    if (!isFrame(player.kit().frame)) player.holstered=0;
    a[id].swing.grip=player.grip();
    const auto &gun=player.kit();
    auto &held=a[id].weapon;
    if(held.frame!=gun.frame || player.grip()==Grip::Fists)player.shoulder=0;
    const bool raised=held.raised && held.frame==gun.frame;
    held=player.grip()==Grip::Fists?HeldWeapon{}:HeldWeapon{gun.frame,gun.parts,raised};
    a[id].laser=a[id].hp>0 && player.laserOn();
    if (!l.lamp() || (player.holstered && l.helmetMod!=Torch)) player.torch = 0;
    if (l.helmetMod != NightGlass) player.vision = 0;
    const auto &wardrobe=user[id].wardrobe;
    a[id].dress(wardrobe.voice,wardrobe.look,l.worn,player.torch);
}
// A transfer is committed only after validating the complete result. Slot IDs refer to
// carried positions, never a row number in a filtered or concurrently changing container.
bool Game::transfer(int id, Command c, bool preview) {
    using P = Place;
    if (id < 0 || id >= clients) return false;
    bool raid = a[id].hp > 0;
    Player &b = p[id];
    Loadout &liveGear = raid ? b.gear : user[id].gear;
    Loadout next = liveGear;
    Slot from = c.from, to = c.to;
    if (!isItem(c.k) || c.rotated > 1)
        return fail(Problem::Missing);
    if (tableSlot(from.place) || tableSlot(to.place)) {
        if (raid || c.value!=-1) return fail(Problem::OutOfReach);
        return tableTransfer(id,c,preview);
    }
    Item k = Item(c.k);
    bool rotated = c.rotated;
    bool ground = to.place == P::Ground;
    bool external = externalSlot(from.place) || externalSlot(to.place);
    if (ground && (!raid || external))
        return false;
    // A delayed loot request must not act on personal storage after settlement.
    if ((!raid && c.value != -1) || (raid && external && (!reachable(id, b.opened) || c.value != b.opened)))
        return fail(Problem::OutOfReach);
    const bool inspecting=raid && external &&
        (b.opened>=int(world(bits).sites.size()) || !world(bits).sites[b.opened].loose());
    if (inspecting && b.searching()) {
        if (!resolveSource(id,c)) return fail(Problem::Searching);
        from=c.from;
        to=c.to;
    }
    int pile = -1;
    Bag store{};
    if (external)
        store = raid ? loot[b.opened].bag : user[id].stash;
    if (ground) {
        for (int i = int(world(bits).sites.size()); i < int(loot.size()); i++)
            if (loot[i].type == 2 && dist(loot[i].pos, a[id].pos) < .85f && reachable(id, i)) {
                pile = i;
                store = loot[i].bag;
                break;
            }
        // Reserve every living actor's inventory. The incoming watch and
        // any luggage still held by the Porter are in lootCeiling already.
        const auto living=std::count_if(a.begin(),a.end(),[](const Actor &v){return v.hp>0;});
        if (pile < 0 && loot.size() + living >= lootCeiling())
            return fail(Problem::Limit);
    }
    const bool fitting=c.target!=None;
    if (fitting && (!isFrame(c.target) || !isModule(k) || items[k].slot<0 ||
                    items[k].slot>=partCount || (to.place!=P::Wear && to.place!=P::Store &&
                    to.place!=P::Cell && !insideBag(to.place)))) return fail(Problem::WrongSlot);
    // Resolve search handles first. Validate before changing either end,
    // including quick equip, swaps, ground drops and stowed assemblies.
    if(raid && liveGear.needsBench(k,from,to,fitting))return fail(Problem::Workbench);
    if (raid && !fitting) {
        if (to.place==P::Cell && liveGear.pending(to.index))return fail(Problem::Searching);
        if (to.place==P::CarriedBag) {
            auto *grid=carried[id].get(to.bag);
            if(grid && grid->searchTag)return fail(Problem::Searching);
        }
        if (to.place==P::Wear && (to.index==Backpack || to.index==Rig) &&
            fits(k)!=to.index && next.unsearched[to.index-Rig])return fail(Problem::Searching);
    }
    // Contract credit belongs to a completed transfer out of the named
    // site. Both stack merges and individual items must pass this point.
    auto registerFind=[&] {
        if (!raid || preview || !externalSlot(from.place) || externalSlot(to.place)) return;
        for(int j=0;j<jobCount;j++){
            const auto &job=jobs[j];
            if(job.objective==Objective::Recover && job.district==bits.district && job.site==b.opened &&
               job.item==k && locks::eligible(b,j))
                b.found|=user[id].accepted & (1<<j);
        }
    };
    if (isStackable(k)) {
        if(!transferStack(id,c,preview,pile))return false;
        registerFind();
        return true;
    }
    if (c.quantity>1) return fail(Problem::WrongSlot);
    // An unrelated object cannot displace a whole stack by swapping
    // only its type. Explicit stack transfers are handled above.
    if (to.place==P::Cell && isStackable(next.at(to))) return fail(Problem::NoRoom);
    if (!fitting && from.place == P::Store && to.place == P::Store) {
        if (!store.hasCopy(k,from.bag)) return fail(Problem::Missing);
        if (!store.place(k,to.index,rotated,int(from.bag)))
            return fail(Problem::NoRoom);
        if (!preview) {
            auto &stock=raid ? loot[b.opened].bag : user[id].stash;
            std::swap(stock,store);
            if (inspecting) stockChanged(b.opened,store,id);
        }
        return true;
    }
    auto &livePacks = raid ? carried[id] : user[id].packed;
    Pockets packs = livePacks, stock, moving, displaced;
    if (external) stock = raid ? loot[b.opened].packs : user[id].stored;
    else if (pile>=0) stock = loot[pile].packs;
    auto &source = externalSlot(from.place) ? stock : packs;
    auto typeAt = [&](Slot s) {
        return s.place == P::StoredBag ? stock.type(s.bag,&store,nullptr)
                                      : packs.type(s.bag,nullptr,&next);
    };
    if (insideBag(to.place) && !holdsItems(typeAt(to))) return fail(Problem::Missing);
    // Each transfer owns two conditions, including swaps between different
    // copies of the same armour. Read them before either slot is cleared.
    auto localLoss = [&](Slot s) -> uint8_t {
        if (!isArmour(next.at(s))) return 0;
        return s.place == P::Cell ? next.loss[s.index] : next.wornLoss[s.index-Head];
    };
    // Exchanging two copies of the same item keeps the store tile in
    // place. Auto-equipping a second long frame can use the other slot.
    const bool replace=from.place==P::Store && (holdsItems(k)||isArmour(k)||isFrame(k)) &&
        ((to.place==P::Equip && !isFrame(k) && next.wear(fits(k))==k) ||
         (to.place==P::Wear && next.at(to)==k));
    const Kit movingKit=source.assembly(from,k,liveGear);
    uint8_t movingLoss = 0;
    if (from.place == P::Store) {
        if (!store.hasCopy(k,from.bag)) return fail(Problem::Missing);
        if (isArmour(k) || isFrame(k)) {
            movingLoss = stock.lossAt(Pockets::storeKey(k,from.bag));
            if (!replace && !stock.removeEmpty(store,k,from.bag)) return fail(Problem::Missing);
        } else if (!replace && !store.take(k,int(from.bag))) return fail(Problem::Missing);
        if (holdsItems(k)) {
            uint32_t root = Pockets::storeKey(k,from.bag), last = Pockets::storeKey(k,store[k]);
            if (to.place == P::StoredBag && to.bag==root) return fail(Problem::Cycle);
            stock.detach(root,moving);
            if (!replace) {
                stock.rename(last,root);
                if (to.place==P::StoredBag && to.bag==last) to.bag = root;
            }
        }
    } else if (insideBag(from.place)) {
        auto pos = source.nodes.find(from.bag);
        if (pos == source.nodes.end() || from.index<0 || from.index>=pos->second.capacity() ||
            pos->second.cells[from.index] != k) return fail(Problem::Missing);
        auto &grid = pos->second;
        if (from==to && grid.turned(from.index)==rotated) return false;
        movingLoss = grid.loss[from.index];
        if (holdsItems(k)) source.detach(grid.children[from.index],moving);
        grid.set(from.index,None);
    } else if ((from.place != P::Cell && from.place != P::Wear && from.place != P::Mount) ||
               next.at(from) != k) {
        return fail(Problem::Missing);
    } else movingLoss = localLoss(from);
    if (holdsItems(k)) {
        if (from.place==P::Cell) {
            auto root = Pockets::cellKey(from.index);
            if (to.place==P::CarriedBag && to.bag==root) return fail(Problem::Cycle);
            packs.detach(root,moving);
        } else if (from.place==P::Wear) {
            if (isPack(k) && !external && !ground) return fail(Problem::Cycle);
            if (raid && k==Webbing && b.reload) return fail(Problem::Busy);
            packs.fold(next,moving,from.index);
        }
        if (insideBag(to.place) && !holdsItems(typeAt(to))) return fail(Problem::Cycle);
    }
    // Stage private branches with the ordinary gear transaction. A failed
    // equip, a weight rejection or a drag preview cannot consume a bag.
    const bool picking=raid && holdsItems(k) && externalSlot(from.place) && !externalSlot(to.place);
    const bool settingDown=raid && holdsItems(k) && !externalSlot(from.place) && (ground || externalSlot(to.place));
    Unsearched pending;
    if (picking || settingDown) {
        pending=unseen[id];
        if(picking) {
            auto &box=loot[b.opened];
            const int pos=from.place==P::Store ? box.bag.anchor(k,from.bag) : -1;
            pending.conceal(moving,id,box.type!=2 && pos>=0 && !box.deposited[pos]);
        } else pending.restore(moving,id);
    }
    auto noSpace = [&] {
        return fail(!next.capacity() ? Problem::NeedPack : Problem::NoRoom);
    };
    if (to.place == P::Auto) {
        if (isFrame(k) && from.place==P::Store &&
            (next.wear(fits(k))==None || (fits(k)==Sling && next.wear(Back)==None)))
            to = {P::Equip};
        else {
            int cell = next.space(k, rotated);
            if (cell < 0)
                return noSpace();
            to = {P::Cell, cell};
        }
    }
    if (to.place == P::Equip) {
        if (isModule(k)) {
            if (k == Liner)
                to = {P::Mount, chestMount};
            else if (k == NightGlass || (k == Torch && next.wear(Head) != None && next.helmetMod == None))
                to = {P::Mount, headMount};
            else
                to = {P::Mount, mount(next.active, items[k].slot)};
        } else {
            int index = fits(k);
            if (index == Sling && next.wear(Sling) != None)
                index = Back;
            if (isFrame(k) && next.wear(index) != None)
                return fail(Problem::NoRoom);
            to = {P::Wear, index};
        }
    }
    if (to == from && !insideBag(from.place)) {
        if (from.place != P::Cell || next.turned(from.index) == rotated) return false;
        next.set(from.index, k, rotated, movingLoss);
        if (!next.valid(boostedLoad)) return fail(Problem::NoRoom);
        if (!preview) liveGear = next;
        return true;
    }
    // Dropping on a worn container targets that grid alone. A replacement
    // of the same equipment class still means "wear this one".
    if (!fitting && to.place==P::Wear && (to.index==Rig || to.index==Backpack) && fits(k)!=to.index) {
        const Item worn=next.wear(to.index);
        if (!holdsItems(worn)) return fail(Problem::NoMount);
        const int start=to.index==Rig ? pocketCount : readyCount;
        int found=-1;
        for (int i=start; i<start+cargoSize(worn) && found<0; ++i)
            for (bool turn:{rotated,!rotated})
                if (next.fitsAt(i,k,turn)) { found=i; rotated=turn; break; }
        if (found<0) return fail(Problem::NoRoom);
        to={P::Cell,found};
    }
    if (fitting && to.place==P::Wear) {
        if (next.wear(to.index)!=c.target) return fail(Problem::Missing);
        if (next.arms[to.index].parts[items[k].slot]!=None) return fail(Problem::SocketFull);
    }
    if (to.place == P::Wear && isModule(k)) {
        if (to.index == Head && (k == NightGlass || k == Torch))
            to = {P::Mount, headMount};
        else if (to.index == Body && k == Liner)
            to = {P::Mount, chestMount};
        else if (to.index >= Holster && to.index <= Back && items[k].slot >= 0)
            to = {P::Mount, mount(to.index, items[k].slot)};
        else
            return fail(Problem::WrongSlot);
    }
    if (from == to && !insideBag(from.place))
        return false;
    if (!fitting && to.place == P::Cell && !next.mask(to.index, k, rotated))
        return fail(Problem::WrongSlot);
    if (!fitting && to.place == P::Cell) {
        int owner = next.owner(to.index);
        if (owner >= 0 && !(from.place == P::Cell && owner == from.index) &&
            (from.place != P::Cell || to.index != owner))
            return fail(Problem::NoRoom);
    }
    if (to.place == P::Wear &&
        (to.index < 0 || to.index >= WearCount || fits(k) != (to.index == Back ? Sling : to.index)))
        return fail(Problem::WrongSlot);
    if (to.place == P::Mount) {
        int i = to.index;
        if (i < 0 || i > chestMount || !isModule(k) ||
            (i == headMount && k != Torch && k != NightGlass) ||
            (i == chestMount && k != Liner) || (i < headMount && items[k].slot != i % partCount))
            return fail(Problem::WrongSlot);
        if (next.wear(i == headMount ? Head : i == chestMount ? Body : i / partCount) == None)
            return fail(Problem::NoMount);
    }
    if (to.place != P::Store && to.place != P::Cell && to.place != P::Wear &&
        to.place != P::Mount && !ground && !insideBag(to.place))
        return false;
    if (raid && b.reload && (from.place == P::Mount || to.place == P::Mount ||
                             (from.place == P::Wear && from.index < Head) ||
                             (to.place == P::Wear && to.index < Head)))
        return fail(Problem::Busy);

    const bool swapArms = from.place == P::Wear && to.place == P::Wear &&
                          from.index < Head && to.index < Head;
    // Stage displaced rounds with the rest of the transaction. A smaller
    // magazine on a stowed frame follows the same rule as an equipped one.
    auto returnExcess=[&](Kit &arm) {
        const int excess=arm.charge-arm.capacity();
        if(excess<=0)return true;
        Item fuel=arm.ammo();
        if((external || ground) ? !store.add(fuel,excess) : next.addStack(fuel,excess)!=excess)
            return false;
        arm.charge=uint8_t(arm.capacity());
        return true;
    };
    if (fitting && to.place!=P::Mount) {
        // Use the selected physical copy, even in an open child grid. Work on
        // the staged trees so a dependency or weight failure rolls back both.
        KitIndex *records=nullptr;
        uint32_t key=0;
        if (to.place==P::Store) {
            if (to.index!=c.target || !store.hasCopy(c.target,to.bag)) return fail(Problem::Missing);
            records=&stock;
            key=Pockets::storeKey(c.target,to.bag);
        } else if (to.place==P::Cell) {
            if (next.at(to)!=c.target) return fail(Problem::Missing);
            records=&packs;
            key=Pockets::cellKey(to.index);
        } else {
            auto &nodes=(to.place==P::StoredBag?stock:packs).nodes;
            auto grid=nodes.find(to.bag);
            if (grid==nodes.end() || to.index<0 || to.index>=grid->second.capacity() ||
                grid->second.cells[to.index]!=c.target) return fail(Problem::Missing);
            records=&grid->second;
            key=uint32_t(to.index);
        }
        Kit kit=records->kitAt(key);
        if (kit.frame==None) kit.frame=c.target;
        const int socket=items[k].slot;
        if (kit.parts[socket]!=None) return fail(Problem::SocketFull);
        if (kit.frame!=c.target || !frameAccepts(kit.frame,k))return fail(Problem::Incompatible);
        kit.parts[socket]=k;
        if (from.place==P::Cell) next.set(from.index,None);
        else if (from.place==P::Mount) next.socket(from.index)=None;
        if (!returnExcess(kit))return fail(Problem::NoRoom);
        if (!kit.valid()) return fail(Problem::Incompatible);
        records->setKit(key,kit);
    } else if (swapArms) {
        std::swap(next.arms[from.index], next.arms[to.index]);
        if (next.active == from.index) next.active = uint8_t(to.index);
        else if (next.active == to.index) next.active = uint8_t(from.index);
    } else {
        Item old = next.at(to);
        uint8_t oldLoss = localLoss(to);
        const Kit oldKit=livePacks.assembly(to,old,liveGear);
        if (old == k && from.place != P::Cell && !holdsItems(k) && !isFrame(k) && movingLoss == oldLoss)
            return false;
        // A quick upgrade to an empty backpack repacks the worn grid as before.
        // An explicit swap or a loaded replacement keeps each grid with its bag.
        bool exchange = to.place==P::Wear && (to.index==Rig || (to.index==Backpack &&
                        (c.to.place!=P::Equip || !moving.empty() || insideBag(from.place) || next.unsearched[1])));
        bool fromWornGrid = to.index==Backpack && (from.place==P::Cell || from.place==P::CarriedBag);
        if (exchange) {
            if (from.place==P::Cell) next.set(from.index,None);
            if (raid && to.index==Rig && b.reload) return fail(Problem::Busy);
            if (old!=None) packs.fold(next,displaced,to.index);
            if(picking && old!=None)pending.restore(displaced,id);
            next.worn[to.index-Head] = k;
            packs.unfold(next,moving);
            if (fromWornGrid && old!=None) {
                bool turn = false;
                int dst = next.space(old,turn);
                if (dst < 0) return fail(Problem::NoRoom);
                next.set(dst,old,turn);
                packs.attach(Pockets::cellKey(dst),displaced,old);
            }
        }
        if (to.place==P::Cell && holdsItems(old) && !(from.place==P::Cell && from.index==to.index))
            packs.detach(Pockets::cellKey(to.index),displaced);
        // Frames travel as a single item. Armour still releases its insert
        // when removed. Reserve a deliberate destination before placing it.
        const bool placed=to.place==P::Store && to.index>=0;
        if (placed && (!store.add(k) || !store.place(k,to.index,rotated,store[k]-1)))
            return fail(Problem::NoRoom);
        auto release = [&](Item &v) {
            if (v == None) return true;
            if (external || ground) {
                if (!store.add(v)) return false;
            } else {
                bool turn = false;
                int i = next.space(v, turn);
                if (i < 0) return false;
                next.set(i, v, turn);
            }
            v = None;
            return true;
        };
        auto set = [&](Slot s, Item v, Pockets &branch, uint8_t amount, const Kit &kit) {
            if (insideBag(s.place)) {
                if (v==None) return true;
                auto &container = s.place==P::StoredBag ? stock : packs;
                Item type = typeAt(s);
                if (!holdsItems(type)) return false;
                auto &grid = container.nodes.try_emplace(s.bag,type).first->second;
                if(grid.searchTag)return false;
                bool turn = rotated;
                int slot = s.index == -1 ? grid.space(v,turn) : s.index;
                if (!grid.fitsAt(slot,v,turn)) {
                    if (s!=from || s==to || !grid.fitsAt(slot,v,!turn)) return false;
                    turn = !turn;
                }
                uint32_t key = 0;
                if (holdsItems(v)) {
                    key = container.allocate();
                    container.attach(key,branch,v);
                }
                grid.set(slot,v,turn,key,amount,1,kit);
                if(raid && s.place==P::StoredBag) {
                    grid.seen[id]|=1u<<slot;
                    grid.deposited|=1u<<slot;
                }
            } else if (s.place == P::Cell) {
                if (v != None && !next.accepts(s.index, v)) return false;
                bool turn = rotated;
                if (s == from && v != None) {
                    if (to.place == P::Cell)
                        turn = liveGear.turned(to.index);
                    else {
                        // A worn item's replacement may fit its old cell only sideways.
                        next.set(s.index, None);
                        turn = liveGear.turned(s.index);
                        if (!next.fitsAt(s.index, v, turn) && next.fitsAt(s.index, v, !turn))
                            turn = !turn;
                    }
                }
                next.set(s.index, v, turn, amount);
                packs.setKit(Pockets::cellKey(s.index),kit);
                if (holdsItems(v)) packs.attach(Pockets::cellKey(s.index),branch,v);
            } else if (s.place == P::Mount) {
                next.socket(s.index) = v;
            } else if (s.place == P::Wear) {
                if (s.index < Head) {
                    next.arms[s.index]=kit.frame==None ? Kit{v} : kit;
                } else {
                    if (s.index == Head && v == None && !release(next.helmetMod)) return false;
                    if (s.index == Body && v == None && !release(next.armourMod)) return false;
                    next.worn[s.index - Head] = v;
                    if (s.index == Head || s.index == Body) next.wornLoss[s.index-Head]=amount;
                }
            } else if (v != None) {
                const bool inPlace=replace && s==from && v==k;
                if (!inPlace && !(placed && s==to) && !store.add(v)) return false;
                const uint32_t ordinal=inPlace ? from.bag : store[v]-1;
                if (holdsItems(v)) stock.attach(Pockets::storeKey(v,ordinal),branch,v);
                if (isArmour(v)) stock.setLoss(Pockets::storeKey(v,ordinal),amount);
                if (isFrame(v)) stock.setKit(Pockets::storeKey(v,ordinal),kit);
            }
            return true;
        };
        // Reserve a stowed helmet or vest's whole footprint before finding a
        // free cell for its attachment, even if the player chose the first cell.
        if (exchange) {
            if (!fromWornGrid && !set(from,old,displaced,oldLoss,oldKit)) return fail(Problem::NoRoom);
        } else if (from.place == P::Wear && to.place == P::Cell) {
            if (!next.fitsAt(to.index, k, rotated) || !set(to,k,moving,movingLoss,movingKit) ||
                !set(from,old,displaced,oldLoss,oldKit))
                return fail(Problem::NoRoom);
        } else if (!set(from,old,displaced,oldLoss,oldKit) || !set(to,k,moving,movingLoss,movingKit))
            return fail(insideBag(to.place) ? Problem::NoRoom : Problem::WrongSlot);
    }
    for(auto &arm:next.arms) if(!returnExcess(arm))return fail(Problem::NoRoom);
    next.selectAvailable();
    if ((external || ground) && !store.arrange())
        return fail(Problem::Limit);
    if (liveGear.capacity() != next.capacity() || liveGear.wear(Rig) != next.wear(Rig)) {
        std::array<int,cellCount> map;
        if (!next.compact(&map)) return fail(Problem::TooSmall);
        // A displaced item's new cell may have been occupied by a different
        // displaced item. Stage all root changes before installing any.
        Pockets relocated;
        for (int i=readyCount; i<cellCount; ++i) if (map[i]!=i) {
            auto kit = packs.kits.extract(Pockets::cellKey(i));
            if (!kit.empty()) {
                kit.key() = Pockets::cellKey(map[i]);
                relocated.kits.insert(std::move(kit));
            }
            auto node = packs.nodes.extract(Pockets::cellKey(i));
            if (node.empty()) continue;
            node.key() = Pockets::cellKey(map[i]);
            relocated.nodes.insert(std::move(node));
        }
        packs.nodes.merge(relocated.nodes);
        packs.kits.merge(relocated.kits);
    }
    packs.prune();
    stock.prune();
    next.packedKg = packs.weight();
    if(picking || settingDown)next.hiddenKg=pending.weight();
    // Only a fresh frame taken directly from the safehouse stock draws
    // its first charge. Re-equipping a saved build preserves even zero.
    if (!raid && from.place==P::Store && to.place==P::Wear && isFrame(k) && movingKit.frame==None) {
        auto &arm=next.arms[to.index];
        const auto family=ammoTypes(k);
        Item fuel=family[1];
        for (auto tier:{1,0,2,3}) if (store[family[tier]]) {
            fuel=family[tier];
            break;
        }
        const float room=std::max(0.f,maxLoad+.0001f-next.weight());
        int n=std::min({int(store[fuel]),arm.capacity(),int(room/items[fuel].kg)});
        if (n && store.pullStack(fuel,n)) {arm.choose(fuel);arm.charge=uint8_t(n);}
    }
    if (!packs.valid(next) || !stock.valid(store)) return fail(Problem::Incompatible);
    const float allowed=raid ? b.loadLimit() : maxLoad;
    if (next.weight() > std::max(allowed,liveGear.weight()) + .0001f)
        return fail(Problem::Overweight);
    if (!next.valid(boostedLoad))
        return fail(to.place == P::Cell ? Problem::NoRoom : Problem::Incompatible);
    if (preview) return true;
    if(picking || settingDown) {
        unseen[id]=std::move(pending);
        if(b.searchTag && !unseen[id].hidden.count(b.searchTag))b.searchTag=b.carryUntil=0;
    }
    livePacks = std::move(packs);
    if (external) {
        std::swap(raid ? loot[b.opened].bag : user[id].stash,store);
        (raid ? loot[b.opened].packs : user[id].stored) = std::move(stock);
        if (inspecting) stockChanged(b.opened,store,id);
    }
    if (ground) {
        if (pile < 0) {
            pile = int(loot.size());
            loot.push_back({a[id].pos, 2});
            loot.back().deck=a[id].deck;
        }
        std::swap(loot[pile].bag,store);
        loot[pile].packs = std::move(stock);
        if (b.opened==pile) loot[pile].searched=true;
        stockChanged(pile,store,id);
    }
    registerFind();
    liveGear = next;
    if (raid) {
        appearance(id);
        if(ground && from.place==P::Wear && isPack(k)) {
            emit(Sound::Clink,id,a[id].pos,.84f);
            hear(a[id].pos,6.f,id,false,Noise::Gear);
        } else emit(Sound::Clink, id, a[id].pos, .35f);
    }
    return true;
}
} // namespace dc
