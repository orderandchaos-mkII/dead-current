#include "game.hpp"
#include "dialogue.hpp"
#include "navigation.hpp"
#include "orders.hpp"
#include "militia.hpp"
#include "locks.hpp"
#include "facilities.hpp"
#include "rooms.hpp"
#include "puddles.hpp"
#include "storm.hpp"
namespace dc {
using Op = Action;
bool Game::selectDistrict(int area) {
    if (live() || !mapSize::playable(area)) return false;
    if (area != bits.district) {
        bits.district = uint8_t(area);
        reset();
    }
    return true;
}
void Game::reset() {
    const auto &sites = world(bits).sites;
    for (auto &frame : history)
        frame.frame = -1;
    haunt = {};
    tideHunt = {};
    thrown = {};
    choir = {};
    pursuit = {};
    invocation={};
    rite={};
    switchboard={};
    for(auto &runner:p){runner.portal={};runner.calling=0;}
    bags={};bait={};trails={};
    particle={};
    nextParticle=limit+1;
    callDeck={};
    beacons = {};
    bolts = {};
    bileDue = {};
    if (round) raidSeed = rng();
    conditions = {};
    conditions.watch = uint8_t(rng()%6);
    conditions.surge = rng()&1 ? 1 : 3;
    conditions.first = uint8_t(rng()&1);
    int livePickup=int(rng()%4);
    if (livePickup!=serviceExit(bits) && roll()<.62f) conditions.onCall=1<<livePickup;
    lastFoot.fill(-1000);
    wetRun={};
    seepUntil={};
    knock={};
    chatter={};
    lastApproach.fill(-1000);
    variations = {};
    leafContact = {};
    round++;
    time = 0;
    events.clear();
    effects.clear();
    glazing={};
    loot.clear();
    loot.reserve(sites.size()+actors+carriedBags);
    views={};unseen={};
    // The exchange can release the north works shutter, the bonded store
    // and the pump house. Each building retains its other entrance.
    constexpr int shut=(1<<1)|(1<<2)|(1<<6);
    const int closed=shut | (mapSize::full ? (1<<4)|(1<<(12+int(bits.district==1))) : bits.district==1 ? 0 : (1<<4)|(1<<12));
    // A separate draw keeps rolls for patrols, loot and combat untouched.
    std::mt19937 forecast(raidSeed ^ 0x5a182aadu ^ uint32_t(round)*0xe17819d7u);
    bits = {uint16_t(0x3fff & ~closed),bits.district,uint32_t(forecast())};
    // Isolate loot draws from AI placement and combat. Adding a searchable
    // surface must not move a patrol or alter the next raid's seed.
    std::mt19937 simulation(raidSeed ^ (bits.district==2 ? 0x9b52a741u : bits.district ? 0xe6343dc9u : 0x4187cc21u));
    // The raid gets one draw. Discovery order, rather than a fixed location,
    // selects the item. This stream cannot reroll supplies or patrols.
    invocation.remaining=Invocation::roll(raidSeed,bits.district);
    invocation.bellIn=Invocation::bellRoll(raidSeed,bits.district);
    for (const Site &s : sites) {
        const int index=int(loot.size());
        Loot c{s};
        if (s.loose()) {
            const auto find=rollFind(raidSeed,bits,index,conditions.surge);
            if (find.units) c.bag[find.item]=find.units;
        } else if (s.hidden()) {
            // Buried drops always have something. They keep their own
            // independent long-tail distribution across the catalogue.
            int count = 1 + (roll()<.68f) + (roll()<.29f);
            for (int i=0;i<count;i++) c.bag[cacheRoll()]++;
        } else stockContainer(c,raidSeed,bits,index,conditions.surge);
        loot.push_back(std::move(c));
    }
    for (auto j : jobs)
        if (j.objective==Objective::Recover && j.district == bits.district && size_t(j.site)<loot.size())
            loot[j.site].bag[j.item]++;
    // Supply quantities use an independent stream. Changing the size of
    // a find cannot shift mission items, patrol placement or encounter rolls.
    std::mt19937 supplies(raidSeed ^ (bits.district ? 0x852894bdu : 0x46a2facfu));
    auto bundle=[&](Item k) {
        int load=stockLot(k);
        return load/2+int(supplies()%(load+1));
    };
    for (size_t i=0;i<loot.size();i++) {
        auto &bag=loot[i].bag;
        const auto &s=sites[i];
        if (s.hidden()) {
            for (int id=0;id<Count;id++) if (isAmmo(id)) {
                const Item k=Item(id);
                int draws=bag[k];
                bag[k]=0;
                while(draws-->0) bag[k]+=bundle(k);
            }
        }
        bag.arrange();
    }
    // Four private drawings, one of each local subject. An independent
    // shuffle keeps every existing cache, supply roll and patrol unchanged.
    std::mt19937 press(raidSeed^(bits.district?0x36d5af23u:0x3fd87185u));
    vector<int> papers;
    for(int n=0;n<int(sites.size());++n) {
        const auto &s=sites[n];
        if(s.loose() || s.hidden() || s.weapon())continue;
        if(std::any_of(std::begin(jobs),std::end(jobs),[&](const Mission &job){
            return job.district==bits.district && job.site==n;
        }))continue;
        switch(s.pool) {
        case Pool::Files: case Pool::Service: case Pool::Locker: case Pool::Duffel:
        case Pool::Tackle: case Pool::Suitcase: case Pool::Cash: case Pool::Utility:
            papers.push_back(n);
            break;
        default: break;
        }
    }
    for(int i=0;i<4 && !papers.empty();++i) {
        const size_t pick=press()%papers.size();
        loot[papers[pick]].bag.add((bits.district==1?ChapelSlip:RelaySlip)+i);
        papers[pick]=papers.back();
        papers.pop_back();
    }
    rng=simulation;
    for(int i=0;i<clients;++i) bots[i].firedAt=-10000;
    int variant = 0;
    for (int i = clients; i < actors; i++) {
        a[i]={};
        bots[i]={};
    }
    for (int i = clients; i < patrolStart; i++) {
        const int slot=i-clients;
        // The original mixed roster identifies the first six Hollow nests.
        // Full districts add the rest right after slot 15.
        const bool beast=(slot<16 && (0x0c9a & (1u<<slot))) ||
                         (mapSize::full && slot>=16 && slot<16+(hollowCount-6));
#ifdef DC_FULL_DISTRICTS
        auto pos=slot<16 ? trial::layout(bits.district).homes[slot] : Vec{};
#else
        auto pos=slot<16 ? (bits.district?silt::homes[slot]:homes[slot]) : Vec{};
#endif
        a[i] = {};
        a[i].pos = pos;
        int type = beast ? (variant++ % 4) : 0;
        a[i].hp = beast ? hollowHP[type] : 65;
        a[i].faction = beast ? 2 : 1;
        a[i].look = uint8_t((beast ? type : (i-clients)%3)<<4);
        a[i].yaw = (roll()*2.f-1.f)*pi;
        bots[i].home=bots[i].goal=pos;
        bots[i].cd=.19f+roll()*.18f;
    }
    nav::prepare(bits);
    (void)rainfall::basins(bits.district); // Bake during loading, before the first audible footfall.
    if (!mapSize::full) spawnScavs();
    // The nests face the approaches, outside the occupied guard stations.
    const auto &district=world(bits);
#ifdef DC_FULL_DISTRICTS
    array<int,hollowCount> nestOrder{};
    for (int k=0;k<hollowCount;++k) nestOrder[k]=k;
    for (int k=hollowCount-1;k>0;--k) std::swap(nestOrder[k],nestOrder[rng()%(k+1)]);
#else
    constexpr Vec nests[2][6]={
        {{19,12},{14,-44},{51,0},{66,-23},{-66,18},{-52,-43}},
        {{-17,4},{5,-38},{57,-11},{63,38},{-40,-7},{-49,-38}}
    };
#endif
    int nest=0;
    for (int id=clients;id<particleSlot;id++) {
        if (a[id].faction!=2) continue;
#ifdef DC_FULL_DISTRICTS
        const int orderIdx=nest++;
        Vec home=trial::layout(bits.district).nests[nestOrder[orderIdx]];
        const bool dormant=orderIdx>=hollowStart;
#else
        Vec home=nests[bits.district][nest++];
        const bool dormant=false;
        if (hollow(a[id])==Canker && raidSeed%3==0)
            home=bits.district ? Vec{55,-15} : Vec{69,-17};
#endif
        float phase=roll()*2*pi;
        const auto hull=nav::body(a[id]);
        bool placed=false;
        for (int n=0;n<480;n++) {
            float radius=1+float(n%16)*.32f+float(n/80)*4.f;
            Vec alt=home+front(phase+n*2.39996f)*radius;
            if (acoustic::roomAt(alt,bits)>=0 || !nav::roamingStart(alt,bits,hull)) continue;
#ifdef DC_FULL_DISTRICTS
            if(!inDistrict(alt,-1,bits.district))continue;
#endif
            bool clearStart=true;
            for (auto start:district.spawns) {
                const float range=dist(alt,start);
                // A free landing must not trade a collision for an opening
                // shot down a player's insertion lane.
                if(range<(mapSize::full?42.f:26.f) ||
                   (range<std::max(31.f,attackReach[hollow(a[id])])+6 && clear(alt,start,bits))) {
                    clearStart=false;
                    break;
                }
            }
            for (int j=clients;j<actors;j++)
                if ((j<id || j>=firstScav) && a[j].faction!=1 && a[j].hp>0 &&
                    dist(alt,a[j].pos)<(j>=firstScav ? 24.1f : 4.2f)) clearStart=false;
            if (!clearStart) continue;
            a[id].pos=bots[id].goal=bots[id].home=alt;
            placed=true;
            break;
        }
        // A reserved slot has no body. Never fall back to a staging
        // position inside a wall when a district has no free nest.
        if (dormant || !placed) a[id].hp=0;
    }
    relief={};
    placePatrols();
    placeVisitors();
#ifdef DC_FULL_DISTRICTS
    placeDistrictTraffic();
#endif
    // Keep the seed, patrol routes and territorial spacing independent of
    // timing. A reservation has no body, vision, voice or collision.
    if constexpr (mapSize::full) {
        // Shuffle the two rosters separately. The first member of a
        // squad checks in at its assigned time and partners follow at
        // three-tick intervals. A late retry must still pass screening.
        std::array<int,watchPosts> rank{},members{};
        auto spread=[&](int first,int n){
            for(int i=0;i<n;++i) {
                const int pick=int(orders::decision(raidSeed,first+i,206)%unsigned(i+1));
                rank[first+i]=rank[first+pick];
                rank[first+pick]=i;
            }
        };
        spread(0,originalPosts);
        spread(originalPosts,routePosts);
        relief.musterAt=limit+1;
        for (int id=clients;id<firstVisitor;++id) {
            auto &b=bots[id];
            if (a[id].faction!=1 || b.dutyAt) continue;
            relief.opening.set(id);
            a[id].hp=0;
            ++relief.staffing[b.post];
            const int lanes=b.post<originalPosts ? originalPosts : routePosts;
            b.dutyAt=militiaStart+rank[b.post]*(militiaReady-militiaStart)/lanes+3*members[b.post]++;
            relief.musterAt=std::min(relief.musterAt,b.dutyAt);
        }
    }
    relief.checkAt=(132+int(raidSeed%31))*60;
    if constexpr (mapSize::full) {
        relief.checkAt=(86+int(raidSeed%31))*60;
        relief.waveAt=(118+int((raidSeed>>3)%43))*60;
        relief.horrorAt=(135+int((raidSeed>>6)%36))*60;
        a[particleSlot].faction=2;
        nextParticle=(65+int(orders::decision(bits.weatherSeed,bits.district,109)%41))*60;
        // Roll independents after the sleeping watch has relinquished
        // its bodies, against the same occupied streets the first client sees.
        spawnScavs();
    }
#ifdef DC_FULL_DISTRICTS
    locks::stock(*this,raidSeed);
#endif
}
namespace {
// Empty small piles first so split cash can pay for an item even when
// there is no free square until the payment has left the buyer's stash.
bool pay(Bag &stash,int cost) {
    if (cost<0 || stash[Credits]<cost) return false;
    while (cost) {
        int smallest=-1;
        for (int i=0;i<storeSize;++i)
            if (stash.stackAt(i)==Credits && (smallest<0 || stash.unitsAt(i)<stash.unitsAt(smallest))) smallest=i;
        if (smallest<0) return false;
        const int n=std::min(cost,stash.unitsAt(smallest));
        if (!stash.pullStack(Credits,n,smallest)) return false;
        cost-=n;
    }
    return true;
}
// Move one outer bag as one item. Its grid and every deeper layer follow it.
bool unloadCell(Loadout &l, Pockets &packed, int i, Bag &bag, Pockets &stored) {
    Item k = l.cells[i];
    if (k==None || !bag.add(k,l.units(i))) return false;
    if (isArmour(k)) stored.setLoss(Pockets::storeKey(k,bag[k]-1),l.loss[i]);
    if (isFrame(k)) {
        stored.setKit(Pockets::storeKey(k,bag[k]-1),packed.kitAt(Pockets::cellKey(i)));
        packed.kits.erase(Pockets::cellKey(i));
    }
    if (holdsItems(k)) {
        Pockets branch;
        packed.detach(Pockets::cellKey(i),branch);
        stored.attach(Pockets::storeKey(k,bag[k]-1),branch,k);
    }
    l.set(i,None);
    return true;
}
void exposeEquipment(Loot &body) {
    for (int k=0;k<Count;++k) if (isGear(k))
        for (int i=0;i<body.bag[k];++i) {
            int pos=body.bag.anchor(k,i);
            if (pos>=0) for (auto &known:body.known) known.set(pos);
        }
}
// Preserve the horizontal death position used by the ragdoll and its
// replicas. A runner or a creature killed over a fence leaves its kit on
// the cap beneath it. The launch floor may be inside the obstacle here.
float dropDeck(const Actor &a,WorldState bits) {
    if(!a.jump || a.fall.active())return a.deck;
    const float base=elevation(a.pos,bits);
    float support=a.deck;
    for(const auto *b:spatial(bits).get(a.pos).solid) {
        if(!inside(a.pos,*b) || b->bank() || b->bridgeEdge() || b->stair())continue;
        const float y=elevation(*b,bits)+b->y+b->h-base;
        if(y>support && y<=a.deck+a.jump+.02f)support=y;
    }
    return support;
}
// On a body, the pack and rig are objects with their original grids. The
// holster and slings remain immediately identifiable. Pockets still take time.
void dropInventory(vector<Loot> &loot, const Actor &actor, Loadout &gear, Pockets &packed, WorldState bits) {
    Loot corpse{actor.pos,1};
    corpse.deck=dropDeck(actor,bits);
    for (int slot:{Rig,Backpack}) {
        Item k=gear.wear(slot);
        if (!holdsItems(k)) continue;
        Pockets branch;
        packed.fold(gear,branch,slot);
        corpse.packs.attach(Pockets::storeKey(k),branch,k);
    }
    corpse.packs.addLoss(gear,corpse.bag);
    for (auto &arm:gear.arms) if (isFrame(arm.frame)) {
        corpse.packs.setKit(Pockets::storeKey(arm.frame,corpse.bag[arm.frame]++),arm);
        arm={};
    }
    const Bag rest=gear.contents();
    for (int i=0;i<Count;i++) corpse.bag[i]+=rest[i];
    if (corpse.bag.slots()) {
        corpse.bag.arrange();
        exposeEquipment(corpse);
        loot.push_back(std::move(corpse));
    }
}
}
void Game::settle(int id, bool success,bool consumed) {
    auto &u = user[id];
    auto &b = p[id];
    auto &actor = a[id];
    if (b.result)
        return;
    if (haunt.holds(id)) haunt.captive=-1;
    if (choir.holds(id)) releaseChoir();
    auto &log=reports[id];
    log.outcome=success ? End::Extracted : consumed ? End::Consumed : actor.hp<=0 ? End::Killed :
                  time>=limit ? End::TimedOut : End::Abandoned;
    log.duration=std::max(0,time-log.started);
    // Sitting out the risk for a full minute clears a trace. Repeated
    // redeployments or immediate abandonments cannot wash off a scent.
    if(!trails[id].doseCount && u.tolerance.trace && log.duration>=60*60 &&
       log.outcome!=End::Abandoned)--u.tolerance.trace;
    trails[id]={};
    b.diet={};
    actor.heave=0;
    unseen[id].unpack(b.gear,carried[id],id);
    unseen[id]={};b.searchTag=b.carryUntil=0;
    u.xp = b.xp;
    u.gear.quick = b.gear.quick;
    log.credits=carried[id].credits(b.gear);
    if (success) {
        facility::account(u,b.gear,carried[id],outbound[id]);
        if (log.credits) carried[id].stashCredits(b.gear,u.stash);
        quietRelics(id);
        // A distinct stream keeps cosmetic drops out of the combat RNG.
        u.wardrobe.discover(raidSeed ^ (unsigned(u.runs)*2654435761u) ^ (unsigned(id)*2246822519u));
        // Reserve one recovered item until the trader receives it. A delivery
        // cannot be accidentally sold, redeployed or lost in another raid.
        for (int j = 0; j < jobCount; j++) {
            int mask = 1 << j;
            if (jobs[j].district != bits.district || !(b.found & u.accepted & mask) || !locks::eligible(b,j)) continue;
            if (jobs[j].objective==Objective::Recover) {
                auto it = std::find(b.gear.cells.begin(), b.gear.cells.end(), jobs[j].item);
                if (it != b.gear.cells.end()) {
                    const int cell=int(it-b.gear.cells.begin());
                    if (b.gear.extra[cell]) --b.gear.extra[cell];
                    else b.gear.set(cell,None);
                } else if (!carried[id].consume(jobs[j].item)) continue;
            }
            u.accepted &= ~mask;
            u.secured |= mask;
            b.completed |= mask;
        }
        // Keep worn gear, pockets and rig ready for the next raid. Overflow stays packed.
        for (int n = readyCount; n < cellCount; n++)
            if (unloadCell(b.gear,carried[id],n,u.stash,u.stored)) ++b.recovered;
        u.stored.prune();
        carried[id].prune();
        u.packed = std::move(carried[id]);
        b.gear.packedKg = u.packed.weight();
        u.stash.arrange();
        u.gear = b.gear;
    } else if(!consumed) {
        dropInventory(loot,actor,b.gear,carried[id],bits);
    }
    carried[id] = {};
    b.gear.clearGear();
    actor.swing={Grip::Fists};
    b.holstered=0;
    b.reload=b.reloadSpan=0;
    b.shotAge=2;
    b.kick={};
    b.shoulder=b.bloom=b.unsettled=0;
    knock[id]={};
    b.triggerHeld=b.reloadCount=b.changeLoad=0;
    b.vision = b.torch = 0;
    actor.look = 0;
    actor.outfit={};
    actor.fit={};
    actor.laser=false;
    actor.hp = 0;
    clearMotion(id);
    b.result = success ? 1 : -1;
    b.portal.cancel();
    b.calling=0;
    for(int k=0;k<telephoneCount(bits);++k)
        if(switchboard.lines[k].listener==id)hangup(k,false);
    if(rite.owner==id)rite.owner=rite.station=-1;
    closeSearch(id);
    input[id] = {};
}
bool Game::command(int id, Command c) {
    const auto &doors = world(bits).doors;
    const auto &spawns = world(bits).spawns;
    const auto &exits = world(bits).exits;
    if (id < 0 || id >= clients)
        return false;
    problem = Problem::Generic;
    const int k = c.k;
    const auto op = c.op;
    auto &u = user[id];
    auto &b = p[id];
    auto &actor = a[id];
    bool item = isItem(k);
    bool raid = actor.hp > 0;
    if (raid && switchboard.carried(id,time) && op!=Op::Answer && op!=Op::Close &&
        op!=Op::Speak && op!=Op::Abandon)return fail(Problem::Busy);
    if (raid && held(id) && op!=Op::Abandon && op!=Op::Close) return false;
    if (raid && actor.heave && op!=Op::Close && op!=Op::Abandon)return fail(Problem::Busy);
    if (raid && actor.vault.active() && op!=Op::Close && op!=Op::Abandon && op!=Op::Speak)
        return fail(Problem::Busy);
    if (raid && actor.swing.frame && op!=Op::Close && op!=Op::Abandon && op!=Op::Speak &&
        op!=Op::Pose && op!=Op::Light) return fail(Problem::Busy);
    Loadout &gear = raid ? b.gear : u.gear;
    if(op==Op::Refit || op==Op::BenchLoad || op==Op::SaveBuild || op==Op::ForgetBuild)
        return workshopCommand(id,c);
    if(op==Op::Dress) {
        if(raid || k<0 || k>=raiderCount || !u.wardrobe.permits(c.outfit))return false;
        u.wardrobe.voice=uint8_t(k);
        u.wardrobe.look=c.outfit;
        return true;
    }
    if (op==Op::Speak) {
        if(!raid || k<0 || k>=3 || c.value<0)return false;
        return say(id,k,uint32_t(c.value)) || fail(Problem::Busy);
    }
    if (op == Op::Move)
        return transfer(id, c);
    if (op == Op::Tidy) return !raid && (u.clearTable() || fail(Problem::NoRoom));
    if (op == Op::Search) return raid && directSearch(id,c);
    if (op==Op::Supply) {
        if (!raid || k<0 || k>=jobCount || !(u.accepted&(1<<k)) || (b.found&(1<<k))) return false;
        const auto &job=jobs[k];
        if (job.objective!=Objective::Supply || job.district!=bits.district ||
            b.opened!=job.site || !reachable(id,job.site)) return fail(Problem::OutOfReach);
        if (!locks::eligible(b,k))return fail(Problem::BringKey);
        if (b.searching()) return fail(Problem::Searching);
        // A deliberate hand-off uses one loose supply. Never unpack a
        // nested kit or spend anything on opening the search panel.
        for (int slot=0; slot<cellCount; ++slot) {
            if (gear.cells[slot]!=job.item || gear.pending(slot)) continue;
            if (gear.extra[slot]) --gear.extra[slot];
            else gear.set(slot,None);
            b.found|=1<<k;
            return true;
        }
        return fail(Problem::Missing);
    }
    if (op == Op::Sort) {
        if (raid ? (!reachable(id, b.opened) || c.value != b.opened) : c.value != -1)
            return fail(Problem::OutOfReach);
        if (!raid) return u.stash.arrange(true);
        if (b.searching()) return fail(Problem::Searching);
        auto &stock=loot[b.opened].bag;
        const auto original=stock;
        if (!stock.arrange(true)) return false;
        stockChanged(b.opened,original,id);
        return true;
    }
    if (op == Op::Select) {
        if (k < Holster || k > Back || gear.wear(k) == None)
            return fail(Problem::NoArm);
        if (raid && b.reload)
            return fail(Problem::Busy);
        if (gear.active != k || (raid && b.holstered)) {
            b.holstered=0;
            b.shotAge=2;
            b.shoulder=b.bloom=b.unsettled=0;
            gear.active = uint8_t(k);
            if (raid) {
                b.cd = std::max(.2f, b.cd);
                appearance(id);
                emit(Sound::Clink, id, actor.pos, .42f);
                hear(actor.pos,3.6f,id);
            }
        }
        return true;
    }
    if (op == Op::Bind) {
        if (c.value < 0 || c.value >= keyCount)
            return false;
        if (k == None) {
            gear.quick[c.value] = None;
            return true;
        }
        if (!usable(k) || c.from.place != Place::Cell || c.from.index >= readyCount ||
            gear.at(c.from) != k)
            return fail(Problem::NeedReady);
        auto old = gear.quick[c.value];
        for (auto &v : gear.quick)
            if (v == k) v = None;
        if (old != k) gear.quick[c.value] = Item(k);
        return true;
    }
    if (actor.hp <= 0) {
#ifdef DC_FULL_DISTRICTS
        if(op>=Op::StartBatch && op<=Op::WithdrawParts)
            return facility::transact(u,c,facility::now(),problem);
        if(op==Op::ExpandStash) {
            // Confirm the exact shelf and price. A repeated command
            // must never purchase the next tier.
            if(u.shelves>=paidShelves)return fail(Problem::Limit);
            if(k!=u.shelves || c.value!=shelfPrices[k])return fail(Problem::QuoteChanged);
            Bag paid=u.stash;
            if(!pay(paid,c.value))return fail(Problem::NoCredit);
            u.stash=paid;
            ++u.shelves;
            u.syncStash();
            return true;
        }
        if (op==Op::Fabricate) {
            if (k<0 || k>=int(std::size(recipes))) return false;
            const auto &recipe=recipes[k];
            if (!(u.done&(1<<recipe.job))) return fail(Problem::Locked);
            Bag made=u.stash;
            if (!made.pullStack(recipe.first,recipe.input) || !made.take(recipe.second))
                return fail(Problem::Missing);
            if (!made.add(recipe.output,recipe.count)) return fail(Problem::NoRoom);
            u.stash=made;
            return true;
        }
#endif
        if (op == Op::Accept || op == Op::Deliver) {
            if (k < 0 || k >= jobCount || jobs[k].vendor != c.value) return false;
            if (!jobOpen(k,u.done)) return fail(Problem::Locked);
            int mask = 1 << k;
            if (op == Op::Accept) {
                if ((u.done | u.accepted | u.secured) & mask) return false;
                u.accepted |= mask;
                // If every square is full the trader keeps the enclosure.
                // A later Issue request can collect it or replace a lost copy.
                if(u.canIssue(enclosure[k]))u.stash.add(enclosure[k]);
            } else {
                if (!(u.secured & mask)) return false;
                // The new rows can hold the cash even in a completely full stash.
                Bag paid=u.stash;
                paid.rowLimit=uint8_t(stashRows(u.done|mask,u.shelves));
                if (!paid.add(Credits,jobs[k].reward)) return fail(Problem::NoRoom);
                u.stash=paid;
                u.secured &= ~mask;
                u.done |= mask;
            }
            return true;
        }
        if (op == Op::Issue) {
            if (!item || !u.canIssue(Item(k))) return false;
            if(scrap(k))return u.stash.add(k) || fail(Problem::NoRoom);
            if (k == Kite) {
                gear.arms[Holster].frame=Kite;
                gear.arms[Holster].charge=8;
            }
            else gear.worn[Backpack - Head] = Satchel;
            gear.selectAvailable();
            return true;
        }
        if (op == Op::Unload) {
            bool any = false;
            for (int i = readyCount; i < cellCount; i++)
                if (unloadCell(gear,u.packed,i,u.stash,u.stored)) any = true;
            gear.packedKg = u.packed.weight();
            u.stash.arrange();
            return any;
        }
        if (op == Op::Deploy) {
            if(gear.weight()>maxLoad+.0001f)return fail(Problem::Overweight);
            if (u.table.slots() && !u.clearTable()) return fail(Problem::NoRoom);
            if (!gear.valid() || !u.packed.valid(gear))
                return fail(Problem::Incompatible);
            if (!live() && (time || loot.size() > world(bits).sites.size()))
                reset();
            if (time > 420 * 60)
                return false;
            // Reserve a body for each active actor and the new player. Repeated
            // redeployments cannot push a loot index past the snapshot limit.
            auto alive = std::count_if(a.begin(), a.end(), [](const Actor &v) { return v.hp > 0; });
            if (loot.size() + alive >= lootCeiling())
                return fail(Problem::Limit);
            // Draw without replacement. The first safe lane in a random
            // permutation is uniform over the safe subset, even when several
            // adjoining lanes are occupied. Keep this independent of loot RNG.
            const int spawn=raidEntry(id);
            if (spawn < 0)
                return fail(Problem::Busy);
            // A reused client slot must never inherit an earlier captive.
            if(haunt.holds(id))haunt.captive=-1;
            actor = {};
            actor.pos = spawns[spawn];
            actor.hp = maxHealth;
            seepUntil[id]=0;
            chatter[id]={};
            const Vec approach=world(bits).approaches[spawn]-actor.pos;
            actor.yaw = std::atan2(approach.x,-approach.z);
            input[id] = {};
            input[id].yaw = actor.yaw;
            b = {};
            bots[id]={};
            views[id]={};unseen[id]={};
            for (auto &c:loot) c.known[id].reset();
            reports[id]={};
            reports[id].started=time;
            reports[id].district=bits.district;
            reports[id].role=u.wardrobe.voice;
            b.spawn = spawn;
            b.gear = u.gear;
            beginDiet(id);
            carried[id] = std::move(u.packed);
#ifdef DC_FULL_DISTRICTS
            for(const auto &r:locks::plans)
                if(r.district==bits.district && locks::carrying(*this,id,r.key))
                    b.entryKeys|=1u<<locks::circuit(r);
#endif
            for(int k=0;k<int(std::size(facility::salvage));++k)
                outbound[id][k]=facility::carried(facility::salvage[k],b.gear,carried[id]);
            u.packed = {};
            u.gear.clearGear();
            // Draw from the player's exposed stacks, active first. Deploying
            // and extracting can never create a fresh charge.
            b.gear.fill(b.gear.active);
            for (int i=0;i<Head;i++) if(i!=b.gear.active) b.gear.fill(i);
            appearance(id);
            b.xp = u.xp;
            b.stam = b.maxStam();
            // Both guaranteed exits lie across the cordon. The bonus service
            // is never part of this pair, even when it is already running.
            for (int i=0;i<4;i++)
                if ((actor.pos.z>0)!=(exits[i].z>0)) b.exits|=1<<i;
            u.runs++;
            return true;
        }
        // Stage the debit first so a purchase can occupy the last cash
        // square. Nothing changes if either side cannot take the full lot.
        auto buy=[&](Item goods,int quantity,int cost,Bag *seller=nullptr) {
            Bag next=u.stash;
            if (!pay(next,cost)) return fail(Problem::NoCredit);
            if (!next.add(goods,quantity)) return fail(Problem::Limit);
            if (seller && !seller->add(Credits,cost)) return fail(Problem::SellerFull);
            u.stash=next;
            return true;
        };
        if (op == Op::Cancel || op == Op::Purchase) {
            for (auto it = orders.begin(); it != orders.end(); ++it) {
                if (it->id != k) continue;
                const Order o=*it;
                const bool buying=op==Op::Purchase;
                if (buying == (o.seller==id)) return false;
                if (!buy(o.item,o.quantity,buying ? o.price : 0,buying ? &user[o.seller].stash : nullptr))
                    return false;
                if (buying) {
                    // Normalise by the whole listing so fitted extras do
                    // not inflate the market for an unmodified frame.
                    int base=items[o.item].value*o.quantity;
                    for (Item part:o.kit.parts) if (part!=None) base+=items[part].value;
                    if (o.kit.charge) base+=o.kit.recoverable()*items[o.kit.ammo()].value;
                    prices[o.item]=clamp(prices[o.item]*.75f+.25f*o.price/base,.55f,2.f);
                }
                if (o.loss) u.stored.setLoss(Pockets::storeKey(o.item,u.stash[o.item]-1),o.loss);
                if (isFrame(o.item)) u.stored.setKit(Pockets::storeKey(o.item,u.stash[o.item]-1),o.kit);
                orders.erase(it);
                return true;
            }
            return false;
        }
        if (!item) return false;
        if (op == Op::Buy && sold(k) && stockist(k)==c.value) {
            if (!unlocked(k,u.done)) return fail(Problem::Locked);
            if (!buy(Item(k),stockLot(k),lotPrice(k))) return false;
            prices[k] = std::min(2.f, prices[k] * 1.06f);
            return true;
        }
        if ((op!=Op::Sell && op!=Op::List) || !items[k].value) return false;
        if (holdsItems(k) && u.stash[k] && u.stored.emptyCopy(u.stash,Item(k))<0)
            return fail(Problem::Loaded);
        const uint32_t copy=c.from.place==Place::Store ? c.from.bag :
            holdsItems(k) ? uint32_t(u.stored.emptyCopy(u.stash,Item(k))) : 0;
        if (!isStackable(k) && !u.stash.hasCopy(k,copy)) return fail(Problem::Missing);
        if (holdsItems(k) && u.stored.get(Pockets::storeKey(Item(k),copy))) return fail(Problem::Loaded);
        const uint8_t loss=isArmour(k) ? u.stored.lossAt(Pockets::storeKey(Item(k),copy)) : 0;
        const Kit kit=isFrame(k) ? u.stored.kitAt(Pockets::storeKey(Item(k),copy)) : Kit{};
        const int pos=u.stash.stackPos(Item(k),copy);
        const int available=isStackable(k) ? u.stash.unitsAt(pos) : 1;
        const int units=c.quantity ? c.quantity : available;
        if (!units || units>available) return fail(Problem::Missing);
        auto remove=[&](Bag &stock,Pockets &stored){
            return isStackable(k) ? stock.pullStack(Item(k),units,pos)
                                  : stored.removeEmpty(stock,Item(k),copy);
        };
        if (op == Op::Sell) {
            const int credit=traderOffer(c.buyer,k,loss,units,kit);
            // A price update can overtake the confirmation on the wire.
            // The host recalculates the whole offer before moving any item.
            if (credit<=0 || credit!=c.value || (c.quantity && units!=available)) return fail(Problem::QuoteChanged);
            Bag stock=u.stash;
            Pockets stored=u.stored;
            if (!remove(stock,stored)) return fail(Problem::Missing);
            if (!stock.add(Credits,credit)) return fail(Problem::NoRoom);
            u.stash=stock;
            u.stored=std::move(stored);
            prices[k] = std::max(.55f, prices[k] * .95f);
            return true;
        }
        if (c.value<=0 || c.value>99999 || orders.size()>=28 || nextOrder==INT32_MAX)
            return fail(Problem::Limit);
        if (!remove(u.stash,u.stored)) return fail(Problem::Missing);
        orders.push_back({nextOrder++, id, c.value, Item(k),loss,uint8_t(units),kit});
        return true;
    }
    const Vec pos = actor.pos;
    switch (op) {
    case Op::Melee: return beginMelee(id);
    case Op::Holster:
        if (!isFrame(b.kit().frame)) return fail(Problem::NoArm);
        if (b.reload || b.cd>0) return fail(Problem::Busy);
        b.holstered^=1;
        b.cd=.2f;
        appearance(id);
        emit(Sound::Clink,id,pos,.35f);
        hear(pos,3.6f,id,false,Noise::Gear);
        return true;
    case Op::Answer: return answer(id,k);
    case Op::Rite: return touch(id,k);
    case Op::Switchboard: case Op::Call:
        return operate(id,op,k);
    case Op::Abandon:
        settle(id, false);
        return true;
    case Op::Pose:
        if (k < 0 || k > 2 || actor.jump)
            return false;
        actor.pose = actor.pose == k ? 0 : k;
        return true;
    case Op::Jump: {
        if (!b.canJump(actor))return false;
        // The completed field bears weight at the lip. An injured runner
        // can still take the last step. Keep normal stance and stamina rules.
        const bool supported=b.portal.open() && dist(actor.pos,aperture(b.portal.station))<1.43f;
        const float scale=supported?1.f:b.health.jumpScale();
        const int left=supported?0:b.health.strain(Zone::LeftLeg);
        const int right=supported?0:b.health.strain(Zone::RightLeg);
        if (left) damage(id,left,id,Zone::LeftLeg,Impact::Standard,Harm::Strain);
        if (right && actor.hp>0) damage(id,right,id,Zone::RightLeg,Impact::Standard,Harm::Strain);
        if (actor.hp<=0) return true;
        b.launchJump(scale);
        if(supported){
            // A limp can cap speed below one metre per second. Preserve
            // the chosen heading and help only a jump already in motion
            // toward the opening. Never pull in someone jumping in place.
            const Vec toward=aperture(b.portal.station)-actor.pos;
            const Vec run{b.velX*.001f,b.velZ*.001f};
            const float speed=run.len(), distance=toward.len();
            if(speed>.12f && speed<2.31f*distance &&
               run.x*toward.x+run.z*toward.z>.782f*distance*speed){
                const float boost=2.31f*distance/speed;
                b.velX=int16_t(std::round(b.velX*boost));
                b.velZ=int16_t(std::round(b.velZ*boost));
            }
        }
        return true;
    }
    case Op::Light:
        if(outage(actor.pos))return fail(Problem::Busy);
        if (k == 0) {
            if (!gear.lamp() || (b.holstered && gear.helmetMod!=Torch)) return fail(Problem::NoLight);
            b.torch ^= 1;
        } else if (k == 1) {
            if (gear.helmetMod != NightGlass) return fail(Problem::NoVision);
            b.vision ^= 1;
        } else return false;
        appearance(id);
        emit(Sound::Clink, id, pos, .28f);
        hear(pos,1.9f,id);
        return true;
    case Op::Reload:
        if(b.holstered || !isFrame(b.kit().frame)) return fail(Problem::NoArm);
        if(b.reload) return fail(Problem::Busy);
        if(k==1) {
            const Item other=b.gear.nextCharge(b.gear.active);
            if (other==None)return fail(Problem::NoAmmo);
            Loadout trial=b.gear;
            if(!trial.changeCharge(trial.active)) return fail(Problem::NoRoom);
        } else {
            if(!b.kit().reloadRoom()) return fail(Problem::AlreadyFull);
            if(!b.reserve()) return fail(Problem::NoAmmo);
        }
        b.changeLoad=uint8_t(k==1);
        b.reloadCount=uint8_t(b.gear.reloadAmount(k==1));
        b.reloadSpan=b.kit().reloadSeconds(b.reloadCount) * (1 + 1.38f * b.health.armLoad());
        // Queue a reload on the trigger frame, but let the hand finish
        // the pump or straight pull before it reaches for ammunition.
        b.reload=b.reloadSpan+std::max(0.f,b.kit().cycleEnd()-b.shotAge);
        a[id].laser=b.laserOn();
        if(b.reload==b.reloadSpan)magazine(id,b.kit().frame,b.reloadSpan,b.reloadCount);
        return true;
#ifdef DC_FULL_DISTRICTS
    case Op::Landing: {
        // The host selects the other end. Do not accept a position or a
        // stale transition from the client, including after a round reset.
        const auto &links=trial::layout(bits.district).links;
        if(!raid || c.value!=round || unsigned(k)>=links.size() || actor.fall.active() ||
           actor.jump>0 || actor.deck>0 || trial::link(pos,bits.district)!=&links[k])
            return fail(Problem::OutOfReach);
        const auto to=links[k].to;
        if(blocked(to,bits))return fail(Problem::Busy);
        for(const auto &other:a)
            if(&other!=&actor && other.hp>0 && dist(other.pos,to)<.68f)
                return fail(Problem::Busy);
        closeSearch(id);
        actor.pos=to;
        actor.jump=actor.speed=actor.lean=b.vy=0;
        b.portal={};
        actor.pose=0;
        return true;
    }
#endif
#ifdef DC_FULL_DISTRICTS
    case Op::UnlockRoom: {
        const auto *r=locks::forDoor(bits,k);
        if(!raid || c.value!=round || !r || !locks::inReach(*this,id,k))return fail(Problem::OutOfReach);
        if(!walking && !locks::carrying(*this,id,r->key))return fail(Problem::NeedKey);
        bits.unlatched|=1u<<locks::circuit(*r);
        bits.position(k,WorldState::travel);
        for(int j=k&~1;j<(k&~1)+2;++j){
            const auto at=world(bits).barriers()[j];
            emit(Sound::Door,id,at,1.f);
            hear(at,13,id);
        }
        return true;
    }
#endif
    case Op::Door:
        if (actor.deck>1.2f || k < 0 || k >= int(doors.size()) || dist(pos, doors[k]) > 3.5f)
            return false;
        if (bits.remaining(k)>WorldState::travel-4) return false;
        if (open(bits,k) && choir.alive() && inside(choir.pos,doors[k].shape(),.53f))return false;
        if (open(bits, k))
            for (auto &q : a)
                if (q.hp > 0 && inside(q.pos, doors[k].shape(), .4f))
                    return false;
        shiftDoor(k);
        hear(doors[k],13,id);
        return true;
    case Op::Pickup: {
        const auto &sites=world(bits).sites;
        if (k<0 || k>=int(sites.size()) || !sites[k].loose() || c.value!=round || !reachable(id,k))
            return fail(Problem::OutOfReach);
        const auto found=loot[k].find();
        if (!found.units || found.item!=c.target || found.units!=c.quantity)
            return fail(Problem::Missing);
        // Reuse quick-loot's atomic placement, partial stack and weight rules.
        // This site is never exposed as a writable grid, even for one tick.
        const int previous=b.opened;
        b.opened=k;
        bool ok=transfer(id,{Op::Move,found.item,k,{Place::Store},{Place::Auto}});
        b.opened=previous;
        if (ok) hear(pos,3.4f,id);
        return ok;
    }
    case Op::Inspect:
        if (!reachable(id, k) || (k<int(world(bits).sites.size()) && world(bits).sites[k].loose()))
            return false;
        if (b.opened!=k) closeSearch(id);
        if(b.xp[3]<searchMastery)b.searchTag=b.carryUntil=0;
        if (!walking && snareBag(id,k)) return true;
        b.opened = k;
        openContainer(id,k);
        updateSearch(id);
        rummage(id,1.f);
        return true;
    case Op::Close:
        b.searchTag=b.carryUntil=0;
        closeSearch(id);
        return true;
    case Op::Take:
        if (!reachable(id, b.opened))
            return fail(Problem::OutOfReach);
        return transfer(id, {Op::Move, k, b.opened, {Place::Store}, {Place::Auto}});
    case Op::Drop:
    case Op::Use: {
        if (!item) return false;
        int cell = c.from.index;
        if (c.from.place == Place::Invalid) {
            auto it = std::find(gear.cells.begin(), gear.cells.end(), Item(k));
            if (it == gear.cells.end()) return fail(Problem::Missing);
            cell = int(it - gear.cells.begin());
        } else if (c.from.place != Place::Cell || gear.at(c.from) != k)
            return fail(Problem::Missing);
        if (op == Op::Drop)
            return transfer(id, {Op::Move, k, b.opened, {Place::Cell, cell}, {Place::Ground}});
        return use(id, cell, c.value);
    }
    case Op::Quick:
        if (k < 0 || k >= keyCount || !usable(gear.quick[k])) return fail(Problem::NeedReady);
        for (int i = 0; i < readyCount; i++)
            if (gear.cells[i] == gear.quick[k]) return use(id, i, c.value);
        return fail(Problem::NeedReady);
    default:
        return false;
    }
}
// Roll once on death, never on opening, searching or reconnecting. One
// uniform draw gives three independent base-100 tickets. All may miss.
void Game::rollRemains(Bag &bag,HorrorKind kind) {
    if(kind==HorrorKind::Count)return;
    const auto &parts=salvageTable[int(kind)];
    const int ticket=std::uniform_int_distribution<int>(0,999999)(rng);
    if(ticket%100<parts.commonChance)++bag[parts.common];
    if(ticket/100%100<parts.uncommonChance)++bag[parts.uncommon];
    if(ticket/10000<parts.whorlChance)++bag[NerveWhorl];
}
void Game::creditHorror(int id,HorrorKind kind) {
    if(id<0 || id>=clients || a[id].hp<=0 || p[id].result || kind==HorrorKind::Count)return;
    auto &raid=reports[id].horrorKills[int(kind)];
    auto &total=user[id].horrorKills[int(kind)];
    if(raid<UINT16_MAX)++raid;
    if(total<UINT32_MAX)++total;
}

void Game::damage(int target, float amount, int source, Zone zone, Impact impact,Harm kind,HeadPart part,FallImpulse impulse,float visitorScale,bool distantNpcPulse) {
    if (target < 0 || target >= actors || source < 0 || source > choirSource ||
        !std::isfinite(amount) || amount <= 0 || zone > Zone::RightLeg) return;
    if (zone == Zone::Auto) zone = Zone::Chest;
    const bool apparition=source>=actors;
    const Vec origin=source==choirSource ? choir.pos : source==tideSource ? haunt.shell(time-haunt.breachAt) : a[source].pos;
    auto &victim = a[target];
    if (victim.hp <= 0) return;
    const Actor before=impactPose(target);
    int firstDrop = int(loot.size());
    bool scav = target >= firstScav && victim.faction == scavFaction;
    if (victim.named()) {
        amount*=visitorScale>0?visitorScale:throughbornScale(victim,zone);
        if(!apparition && target>=firstVisitor && target<firstScav) {
            provoke(target,source,origin);
            auto &t=encounter[target-firstVisitor].hurt;
            if(time-t>26 && amount<victim.hp) {visitorSound(target,Call::Pain,.76f);t=time;}
        }
    }
    if(target<clients && p[target].diet.has(Benefit::Guard) && source!=target &&
       kind!=Harm::Strain && kind!=Harm::Portal && kind!=Harm::Song && kind!=Harm::Fall)
        amount*=.8f;
    float raw=amount;
    if (kind!=Harm::Song && kind!=Harm::Portal && (target < clients || scav || victim.faction==1)) {
        auto *kit=target<clients ? &p[target].gear : scav ? &scavs[target-firstScav].gear : nullptr;
        auto &loss=kit ? kit->wornLoss : bots[target].wornLoss;
        const Item headgear=kit ? kit->wear(Head) : Shell;
        const Item helmet=part==HeadPart::Face && headgear==Shell ? None : headgear;
        const Item body=kit ? kit->wear(Body) : policeVest(victim);
        const int slot=armourSlot(body,zone);
        const auto prior=loss;
        amount=absorb(helmet,body,kit && kit->armourMod==Liner,loss,zone,impact,amount);
        if (slot>=0 && prior!=loss) {
            bool broken=loss[slot-Head]>=100;
            emit(broken ? Sound::PlateBreak : Sound::PlateHit,target,victim.pos,broken ? 1.f : .68f);
        }
    }
    // A single marginal torso hit after armour can leave one chance to
    // move. No immunity, healing, head-shot protection or PvP adjustment.
    if (distantNpcPulse && target<clients && source>=clients && source<actors && a[source].faction!=2 &&
        zone==Zone::Chest && !p[target].grazed) {
        auto &player=p[target];
        const int chest=player.health.hp[zoneIndex(Zone::Chest)];
        const float excess=std::round(amount)-chest;
        if(chest>=6 && amount<=32 && excess>=0 && excess<=3) {
            amount=float(chest-3);
            player.grazed=true;
        }
    }
    if (victim.faction!=2) injure(target,zone,amount,kind,target>=clients && (apparition || a[source].faction==2));
    else victim.hp-=amount;
    if (victim.hp > 0) {
        // A stopped pulse leaves a contact flash and a plate sound. Reserve
        // the spray for a hit that actually cut through.
        if (amount>raw*.5f && kind!=Harm::Strain && kind!=Harm::Fall && kind!=Harm::Portal) {
            spill(target,source,before,zone,firstDrop,false,impulse);
            if(target<clients) {
                // A shallow cut leaves a few drops even if it causes no
                // continuing loss. Treatment stops that cosmetic trace too.
                seepUntil[target]=time+324;
                victim.wound=std::max(Bleed::Light,p[target].health.worst());
            } else {
                victim.wound=std::max(victim.wound,amount>=28.f?Bleed::Heavy:Bleed::Light);
            }
        }
        if (target >= clients) {
            if (!held(target) && victim.faction!=2 && amount>0) {
                if (apparition || a[source].faction==2)bark(target,dialogue::Bark::Bitten);
                else if (amount>=12 && source!=target)bark(target,dialogue::Bark::Wound);
            }
            auto &b=bots[target];
            if (victim.faction==2 && (b.target<0 || b.target==source))
                respond(target,origin,284);
            b.rattled=time+47;
            if (victim.faction!=2 && !held(target))
                react(target,origin,true);
            // A hit is a short-lived reason to reassess. Keep a direction
            // from the impact, never a live destination for a hidden shooter.
            if (apparition || source==target || victim.allied(a[source])) return;
            b.attacker=source;
            b.hitAt=time;
            if (!victim.named() && b.target>=0 && source!=b.target && !b.release && time>=b.rushing &&
                !held(target) && b.dazed<=time && b.trapped<=time && b.distracted<=time &&
                dist(origin,victim.pos)<std::max(3.f,1.45f*dist(b.goal,victim.pos)) && !sight(target,source)) {
                b.target=-1;
                b.shots=0;
                respond(target,origin,209);
            }
            if ((victim.faction==1 && a[source].faction==2) || (victim.faction==2 && a[source].faction==1)) {
                b.clashUntil=time+280;
                b.evadeUntil=0;
                bots[source].clashUntil=time+280;
            }
            if (b.target<0) {
                b.suspect=source;
                b.recognition=.43f;
            }
        }
        return;
    }
    if (!apparition && victim.faction==1 && source>=firstScav && a[source].faction==scavFaction) {
        auto &runner=scavs[source-firstScav];
        if (runner.taken>0) runner.cashOut=true;
    }
    if (target>=clients && victim.faction!=2 && !held(target)) {
        speakCue(target,dialogue::Cue::Last);
        if (victim.faction==1) for (int j=clients;j<firstScav;++j) {
            if (j==target || a[j].hp<=0 || a[j].faction!=1 || bots[j].post!=bots[target].post ||
                dist(a[j].pos,victim.pos)>11 || !clear(a[j].pos,victim.pos,bits)) continue;
            if (bark(j,dialogue::Bark::Ally)) break;
        }
    }
    replaceCasualty(target,source);
    const bool consumed=devour(target);
    if (haunt.holds(target)) haunt.captive=-1;
    if (choir.holds(target)) releaseChoir();
    if (source>=0 && source<clients && source!=target && target>=clients && !apparition &&
        a[source].hp>0 && (victim.faction==1 || victim.faction==2)) {
        if(victim.faction==2)creditHorror(source,horrorKind(victim));
        const auto goal=victim.faction==1?Objective::Militia:Objective::Horror;
        for(int j=0;j<jobCount;++j) {
            const auto &mission=jobs[j];
            if(mission.objective==goal && mission.district==bits.district &&
               (user[source].accepted&(1<<j)) &&
               dist(victim.pos,world(bits).sites[mission.site].display())<=contractRadius)
                p[source].found|=1<<j;
        }
    }
    if (source < clients && source!=target)
        p[source].kills++;
    if (target < clients)
        settle(target, false,consumed);
    else if (scav) {
        auto &s = scavs[target - firstScav];
        if(!consumed)dropInventory(loot,victim,s.gear,s.packed,bits);
        s = {};
        s.lostAt=time;
        victim.look = 0;
    } else if (consumed) {
        const int post=bots[target].post;
        if (post>=0 && post<int(relief.lastLoss.size()))relief.lastLoss[post]=std::max(1,time);
    } else {
        Loot c{victim.pos, 1};
        c.deck=dropDeck(victim,bits);
        if (victim.faction==2) {
            rollRemains(c.bag,horrorKind(victim));
            if(victim.named())visitorSound(target,Call::Death,1.21f);
        } else if (victim.faction == 1) {
            const int post=bots[target].post;
            if (post>=0 && post<int(relief.lastLoss.size()))
                relief.lastLoss[post]=std::max(1,time);
            garrison::remains(c,victim,bots[target],pocketCredits(raidSeed,bits,target,time));
            bots[target].passKey=None;
        }
        if(victim.visitor()==Visitor::Porter) {
            dropLuggage(target);
            firstDrop=int(loot.size()); // Fall event belongs to the body, not a pocket.
        }
        c.bag.arrange();
        if (victim.faction==1) exposeEquipment(c);
        loot.push_back(c);
    }
    victim.hp=0;
    clearMotion(target);
    spill(target,source,before,zone,firstDrop,!consumed,impulse);
}
void Game::horrors() {
    const auto &rooms = world(bits).rooms;
    const auto &doors = world(bits).doors;
    // Only public gaze travels over the wire. Unobserved actors cannot steer a face.
    auto attend=[&](Haunting::Gaze &g,Vec at,float eye,float range,bool choir) {
        int found=-1;
        for (int i=0;i<actors;i++) {
            const auto &v=a[i];
            if (v.hp<=0 || (i>=clients && v.faction!=scavFaction)) continue;
            const float d=dist(at,v.view());
            if (d>=range || d<.09f || smoke({at,v.view(),eye,v.eye(bits)}) ||
                Ray{at,v.view(),eye,v.eye(bits)}.loss(bits)>0) continue;
            found=i;
            range=d;
        }
        g.attention=uint8_t(clamp(int(g.attention)+(found>=0 ? 17:-6),0,255));
        if (found<0) return;
        auto &v=a[found];
        Vec point=v.view()-at;
        float yaw=std::atan2(point.x,point.z);
        if (choir) yaw=clamp(yaw,-1.19f,1.19f);
        float speed=choir?.078f:.041f;
        yaw=g.yaw()+clamp(std::remainder(yaw-g.yaw(),2*pi),-speed,speed);
        g.bearing=int16_t(10000*std::remainder(yaw,2*pi));
        float pitch=clamp(std::atan2(v.eye(bits)-eye,range),-1.2f,1.2f);
        g.tilt=int8_t(std::round(100*clamp(pitch,g.rise()-.03f,g.rise()+.03f)));
    };
    // Quiet is also used for the fixed, staged recording in the art archive.
    if (choir.present()) updateChoir();
    else advanceThrow(true);
    int age = choir.stage==Choir::Quiet ? time - haunt.choirAt : -1;
    const int elapsed=time-haunt.breachAt;
    if (age==0) haunt.voices={};
    if (age>=0 && age<600)
        attend(haunt.voices,Haunting::choir(rooms[0]),3.77f,17.f,true);
    if (elapsed>=65 && haunt.present(elapsed) && !haunt.retreatAt && !haunt.swallowAt && haunt.captive<0) {
        const auto shell=haunt.shell(elapsed);
        attend(haunt.diver,shell,2.97f+elevation(shell,bits),23.f,false);
    }
    if (elapsed<=154 && elapsed>=0) haunt.stance=haunt.diver.bearing;
    if (age >= 0 && age < 420 && (age == 0 || age % 38 == 0)) {
        emit(Sound::Choir, -1, Haunting::mouth(rooms[0],Haunting::voice(age)), 1.24f, float(age / 38));
        events.back().take=uint8_t((Haunting::voice(age)+3)%4);
        if (age == 0)
            for (int j = clients; j < actors; j++)
                if (a[j].faction == 2 && dist(a[j].pos, rooms[0]) < 35) {
                    respond(j,doors[0],390);
                }
    }
    if (haunt.present(elapsed)) undertide(elapsed);
    else advanceThrow(false);
}
void Game::shiftDoor(int i, int source, float volume) {
    bits.reverse(i);
    emit(Sound::Door,source,world(bits).doors[i],volume);
    // A reversing carriage already travelled part of the way back. Use
    // the same elapsed tick for the motor and the catch on every client.
    events.back().tone=uint8_t(WorldState::travel-bits.remaining(i));
}
void Game::slideDoors() {
    for(int i=WorldState::gates;i<int(world(bits).barriers().size());i+=2)
        if(const int left=bits.remaining(i))bits.position(i,left-1);
    const auto &doors=world(bits).doors;
    for (int i=0;i<int(doors.size());++i) {
        const int left=bits.remaining(i);
        if (!left) continue;
        const auto &door=doors[i];
        bits.position(i,left-1);
        if (open(bits,i)) continue;
        // Reverse before a moving edge can overlap a runner or a creature.
        // Check the next pose, including someone entering since the last tick.
        auto touches=[&](Vec pos,nav::Hull body) {
            if(!inside(pos,door.shape(),body.radius))return false;
            return gateContact(bits,i,door,[&](const Block &leaf) {
                const float dx=std::max(0.f,std::abs(pos.x-leaf.x)-leaf.w*.5f);
                const float dz=std::max(0.f,std::abs(pos.z-leaf.z)-leaf.d*.5f);
                return dx*dx+dz*dz<body.radius*body.radius;
            });
        };
        const int age=time-haunt.breachAt;
        const bool obstructed=(choir.alive() && touches(choir.pos,nav::choirBody)) ||
            (haunt.present(age) && touches(haunt.shell(age),nav::tideBody)) ||
            std::any_of(a.begin(),a.end(),[&](const Actor &v) {
            if(v.hp>0 && v.fall.active()) {
                // Stop the motor on an outstretched limb as well as on
                // the footprint underneath the recovering actor.
                for(int k=0;k<rig::CountNodes;k++) {
                    V3 p=v.fall.point(k);
                    Vec pt=v.pos+Vec{p.x,p.z};
                    if(gateContact(bits,i,door,[&](const Block &leaf){return inside(pt,leaf,.162f);}))return true;
                }
            }
            if(v.faction==2)return v.hp>0 && touches(v.pos,nav::body(v));
            return v.hp>0 && inside(v.pos,door.shape(),.41f) &&
                gateContact(bits,i,door,[&](const Block &leaf){return inside(v.pos,leaf,.36f);});
        });
        if (obstructed) {
            bits.position(i,left);
            shiftDoor(i,-1,.92f);
            continue;
        }
        if (left!=1) continue;
        // Only lose a pursuit once the opening is actually sealed. An
        // unrelated door across the room must never erase a sighting.
        for (int n=clients;n<actors;++n) {
            auto &b=bots[n];
            if (a[n].hp<=0 || b.target<0 || dist(a[n].pos,door)>=12) continue;
            Ray path{a[n].view(),a[b.target].view(),a[n].eye(bits),a[b.target].eye(bits)};
            float lo,hi;
            if (path.intersectWorld(door.shape(),bits,lo,hi) && !sight(n,b.target)) {
                b.target=-1;
                b.standDown();
                b.recognition=0;
                b.shots=0;
                respond(n,door,331);
            }
        }
    }
}

Vec Game::aperture(int station) const {
    if(station==Portal::lift)return Exchange::cage(bits);
    return world(bits).exits[station];
}

// The local runner sees their own charge. A bystander sees the most
// advanced active charge and can still be struck by an unstable field.
Portal Game::field(int station,int viewer) const {
    if(viewer>=0 && viewer<clients && p[viewer].portal.station==station && p[viewer].portal.ticks)
        return p[viewer].portal;
    Portal best;
    for(const auto &runner:p) {
        const auto &v=runner.portal;
        if(v.station==station && (v.ticks>best.ticks || (!best.ticks && v.collapse>best.collapse))) best=v;
    }
    return best;
}

void Game::passage(const array<Actor,actors> &before) {
    const auto &exits=world(bits).exits;
    array<bool,clients> crossed{};
    // Advance every timer before resolving exposure. Slot order must
    // not grant a free crossing to another player at the same station.
    for(int id=0; id<clients; ++id){
        auto &b=p[id];
        auto &v=b.portal;
        const auto &q=a[id];
        v.advance();
        if(q.hp<=0 || walking || held(id)){
            v.cancel();
            b.calling=0;
            continue;
        }
        int gate=switchboard.platform(q.pos,time,bits)?Portal::lift:-1;
        b.calling&=bonuses();
        for(int k=0;k<4;++k){
            if(!exits[k].contains(q.pos)) b.calling&=~(1<<k);
            else if((b.exits|b.calling)&(1<<k))gate=k;
        }
        if(gate!=v.station && v.ticks){
            emit(Sound::PortalFade,id,aperture(v.station),.71f);
            v.cancel();
        }
        if(gate<0)continue;
        v.station=int8_t(gate);
        v.collapse=0;
        if(!v.open()){
            ++v.ticks;
            if(v.open())emit(Sound::PortalOpen,id,aperture(gate),.92f);
            else if(v.ticks%60==1)emit(Sound::PortalCharge,id,aperture(gate),.46f+.23f*v.fraction());
        } else {
            crossed[id]=!q.fall.active() && Portal::crossed(gate,aperture(gate),before[id].pos,q.pos,q.jump,
                gate!=Portal::lift && exits[gate].sideways());
        }
    }
    for(int id=0;id<clients;id++){
        auto &v=p[id].portal;
        const auto &q=a[id];
        if(q.hp<=0 || v.shock || held(id) || walking)continue;
        for(int k=0;k<Portal::count;k++){
            const auto visible=field(k,id);
            if(!visible.ticks || visible.open() || dist(q.pos,aperture(k))>=Portal::danger(k))continue;
            v.shock=27;
            emit(Sound::PortalArc,id,q.pos,.79f);
            damage(id,9,id,Zone::Chest,Impact::Standard,Harm::Portal);
            break;
        }
    }
    for(int id=0;id<clients;id++)if(crossed[id] && a[id].hp>0) {
        emit(Sound::PortalJump,id,aperture(p[id].portal.station),.94f);
        settle(id,true);
    }
}

void Game::step() {
    if (!live())
        return;
    auto &frame = history[time % history.size()];
    frame.frame = time;
    frame.pose = a;
    frame.choir = choir;
    frame.bits = bits;
    for (int i = 0; i < clients; i++)
        frame.life[i] = user[i].runs;
    time++;
    if(bits.moving()) slideDoors();
    displace();
    if(!walking){
        reloadNPCs();
        phones();
        relic();
        horrors();
        hazards();
        routes();
        if (time>=nextRival) lateScavs();
        if (time>=relief.musterAt) musterWatch();
        if (time>=relief.nextReplacement) relieveCasualties();
        if (time>=relief.checkAt || (mapSize::full && time>=relief.waveAt)) relieveWatch();
        if constexpr (mapSize::full) {
            if (time>=relief.horrorAt) relieveHorrors();
            if (time>=nextParticle || particle.began) particleFall();
        }
    }
    const auto strike=storm::latest(bits,time);
    if(time==strike.frame)storm::discharge(*this,strike);
    for (int id = 0; id < clients; id++) {
        auto &q = a[id];
        if (q.hp <= 0)
            continue;
        auto &b = p[id];
        auto &i = input[id];
        b.cd = b.cd<=tick+.000001f ? 0.f : b.cd-tick;
        b.shotAge=std::min(2.f,b.shotAge+tick);
        b.kick.settle();
        if (b.reload > 0) {
            float before=b.reload;
            b.reload = std::max(0.f, b.reload - tick);
            if(b.reloadSpan>0 && b.reload<=b.reloadSpan) {
                if(before>b.reloadSpan)magazine(id,b.kit().frame,b.reloadSpan,b.reloadCount);
                handling(id,b.kit().frame,std::max(0.f,1-before/b.reloadSpan),1-b.reload/b.reloadSpan,b.reloadCount);
            }
            if (!b.reload) {
                const bool changed=b.changeLoad ? b.gear.changeCharge(b.gear.active) :
                                                 b.gear.fill(b.gear.active)>0;
                b.changeLoad=b.reloadCount=0;
                b.reloadSpan=0;
                if (changed) hear(q.pos,5.4f,id,false,Noise::Gear);
            }
        }
        q.pitch = i.pitch;
        bool airborne = q.jump > 0;
        const bool vaulting=q.vault.active();
        const bool fastVault=q.vault.running();
        const bool caught=held(id);
        const bool sprinted=!caught && movement(q, b, i, bits);
        if(!caught)brushPlants(id,frame.pose[id]);
        q.weapon.raised=i.ads && !q.heave && !caught && !q.swing.frame && !q.vault.active() &&
                        !b.reload && isFrame(q.weapon.frame) && !switchboard.carried(id,time);
        b.steady(q,q.weapon.raised);
        if (!caught && airborne && !q.jump) {
            landing(id,-b.vy);
            b.vy=0;
            if(q.hp<=0) continue;
        }
        if (!caught && b.footfall(q,airborne)) {
            float v = vaulting ? (fastVault?1.45f:1.02f) : airborne ? 1.5f : loud(b, q);
            emit(Sound::Step, id, q.pos, v, b.load(), false, airborne);
            const auto underfoot=events.back().floor;
            auto &crossing=wetRun[id];
            if (underfoot!=Waterway) crossing.spent=false;
            else if (!walking && !airborne && sprinted && !crossing.spent) {
                // Use the actual gait. Jump landings, heavy packs and empty
                // stamina can all make a loud splash without a running step.
                crossing.spent=true;
                const auto chance=orders::decision(raidSeed^0x54494445u,id,++crossing.count);
                if (chance%Haunting::crossingOdds==0) openBreach(id);
            }
            const int interval = time - lastFoot[id];
            lastFoot[id] = time;
            float reach = v*(underfoot==Timber ? 14.2f : underfoot==Waterway ? 16.f : 12.f);
            hear(q.pos,reach,id,false,Noise::Step);
            for (int j = clients; j < actors; j++)
                if (a[j].hp > 0 && dist(a[j].pos, q.pos) < reach) {
                    if (dist(a[j].pos, q.pos) < v * 5 || clear(a[j].pos, q.pos, bits)) {
                        auto &b = bots[j];
                        if (a[j].faction == 2 && !a[j].named() && b.target<0 && !b.release && b.rushing<=time &&
                            b.distracted<=time && b.dazed<=time && b.heard==time && interval >= 10 && interval <= 48 && !b.answerAt &&
                            (!b.answered || time - b.answered > 840) && dist(a[j].pos, q.pos) > 3) {
                            b.answerAt = time + interval;
                            b.interval = interval;
                            b.answered = time;
                        }
                    }
                }
        }
    }
    // Let every runner finish this step before testing the swing. Otherwise
    // stepping just outside reach works a tick earlier for lower slot IDs.
    for (int id=0; id<clients; ++id) {
        auto &q=a[id];
        if(q.hp<=0)continue;
        auto &b=p[id];
        const bool caught=held(id);
        if (q.swing.frame) advanceMelee(id);
        else if (!caught && input[id].fire && (!b.kit().semiAuto() || !b.triggerHeld)) pulse(id);
        b.triggerHeld=input[id].fire;
        const float drain = !b.health.hp[2] ? 2.f : b.health.impaired(Zone::Abdomen) ? 1.5f : 1.f;
        b.water = std::max(0.f, b.water - tick * drain * (.18f + q.speed * .032f));
        b.food = std::max(0.f, b.food - tick * drain * (.155f + q.speed * .019f));
        advanceWounds(id);
        q.wound=b.diet.has(Benefit::Clot)?Bleed::None:std::max(b.health.worst(),time<seepUntil[id]?Bleed::Light:Bleed::None);
        if(q.hp>0)digest(id);
        if (b.slick) --b.slick;
        if (b.venom) {
            b.stam=std::max(0.f,b.stam-2.6f*tick);
            if (--b.venom && b.venom%360==0) emit(Sound::Poisoned,id,q.pos,.66f);
        }
        if(walking){ b.food=b.water=100; b.stam=b.maxStam(); }
        if (q.hp <= 0 || (!walking && time >= limit)) {
            const bool expired = q.hp <= 0;
            const Actor before=impactPose(id);
            int firstDrop=int(loot.size());
            const bool consumed=expired && devour(id);
            settle(id, false,consumed);
            if (expired) spill(id, id, before, Zone::Chest, firstDrop, !consumed);
            continue;
        }
        q.laser=!caught && !q.fall.active() && b.laserOn();
        if (caught) continue;
        if (b.carryUntil)searchCarried(id);
        if (b.opened >= 0) {
            if (!reachable(id,b.opened)) closeSearch(id);
            else if (b.searchUntil && time>=b.searchUntil) updateSearch(id);
            else if (b.searchUntil && b.searchUntil-time==searchTicks(b.xp[3])/2) {
                rummage(id,.52f);
            }
        }
    }
    passage(frame.pose);
    if(walking)return;
    wildCalls();
    for (int j = clients; j < actors; j++)
        if (a[j].hp > 0 && !held(j)) {
            Actor prior=a[j];
            if(prior.named()) visitorTurn(j);
            else {
                think(j);
                if (prior.faction==2) perform(j,prior);
            }
            a[j].rememberMotion(prior.pos,(a[j].jump-prior.jump)/tick);
            brushPlants(j,prior);
        }
    // Let players and AI finish their last step out of the mouth.
    // Returning to the same place a frame later cannot trigger another bite.
    if (haunt.leapAt && haunt.heldTicks(time)==0) undertideBite();
    conversation();
}
} // namespace dc
