#include "game.hpp"
#include "dialogue.hpp"
#include "navigation.hpp"
namespace dc {
using Op = Action;
bool Game::selectDistrict(int area) {
    if (live() || area < 0 || area >= districtCount) return false;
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
    choir = {};
    pursuit = {};
    invocation={};
    rite={};
    switchboard={};
    callDeck={};
    beacons = {};
    bolts = {};
    if (round) raidSeed = rng();
    conditions = {};
    conditions.watch = uint8_t(rng()%6);
    conditions.surge = rng()&1 ? 1 : 3;
    conditions.first = uint8_t(rng()&1);
    int livePickup=int(rng()%4);
    if (livePickup!=serviceExit(bits) && roll()<.62f) conditions.onCall=1<<livePickup;
    lastFoot.fill(-1000);
    seepUntil={};
    chatter={};
    lastApproach.fill(-1000);
    variations = {};
    round++;
    time = 0;
    events.clear();
    effects.clear();
    loot.clear();
    views={};
    // The exchange can release the north works shutter, the bonded store
    // and the pump house. Each building retains its other entrance.
    constexpr int shut=(1<<1)|(1<<2)|(1<<6);
    const int closed=shut | (bits.district ? 0 : (1<<4)|(1<<12));
    bits = {uint16_t(0x3fff & ~closed),bits.district};
    // Isolate loot draws from AI placement and combat. Adding a searchable
    // surface must not move a patrol or alter the next raid's seed.
    std::mt19937 simulation(raidSeed ^ (bits.district ? 0xe6343dc9u : 0x4187cc21u));
    // The raid gets one draw. Discovery order, rather than a fixed location,
    // selects the item. This stream cannot reroll supplies or patrols.
    invocation.remaining=Invocation::roll(raidSeed,bits.district);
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
        if (j.district == bits.district)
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
            for (auto k:{LumenShard,VesperRibbon,KiteSpark,LumenCinder,VesperLace,KiteWisp}) {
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
        if(s.loose() || s.hidden() || s.weapon() || n==0 || n==3 || n==28 || n==30 || n==31)continue;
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
        loot[papers[pick]].bag.add((bits.district?ChapelSlip:RelaySlip)+i);
        papers[pick]=papers.back();
        papers.pop_back();
    }
    rng=simulation;
    int variant = 0;
    for (int i = clients; i < actors; i++) {
        a[i]={};
        bots[i]={};
    }
    for (int i = clients; i < firstScav; i++) {
        auto pos = bits.district ? silt::homes[i - clients] : homes[i - clients];
        bool beast = (0x0c9a >> (i - clients)) & 1;
        a[i] = {};
        a[i].pos = pos;
        int type = beast ? (variant++ % 4) : 0;
        constexpr int bulk[] = {240,210,255,250};
        a[i].hp = beast ? bulk[type] : 65;
        a[i].faction = beast ? 2 : 1;
        a[i].look = uint8_t((beast ? type : (i-clients)%3)<<4);
        a[i].yaw = (roll()*2.f-1.f)*pi;
        bots[i].home=bots[i].goal=pos;
        bots[i].cd=.19f+roll()*.18f;
    }
    nav::prepare(bits);
    spawnScavs();
    // The nests face the approaches, outside the occupied guard stations.
    const auto &district=world(bits);
    constexpr Vec nests[2][6]={
        {{19,12},{14,-44},{51,0},{66,-23},{-66,18},{-52,-43}},
        {{-17,4},{5,-38},{57,-11},{63,38},{-40,-7},{-49,-38}}
    };
    int nest=0;
    for (int id=clients;id<firstScav;id++) {
        if (a[id].faction!=2) continue;
        Vec home=nests[bits.district][nest++];
        if (hollow(a[id])==Canker && raidSeed%3==0)
            home=bits.district ? Vec{55,-15} : Vec{69,-17};
        float phase=roll()*2*pi;
        for (int n=0;n<160;n++) {
            float radius=1+float(n%16)*.32f+(n>=80 ? 4.f : 0.f);
            Vec alt=home+front(phase+n*2.39996f)*radius;
            if (blocked(alt,bits,.6f) || room(home,bits)!=room(alt,bits)) continue;
            bool clearStart=true;
            for (auto start:district.spawns) if (dist(alt,start)<26) clearStart=false;
            for (int j=clients;j<actors;j++)
                if ((j<id || j>=firstScav) && a[j].faction!=1 &&
                    dist(alt,a[j].pos)<(j>=firstScav ? 24.1f : 4.2f)) clearStart=false;
            if (!clearStart) continue;
            a[id].pos=bots[id].goal=bots[id].home=alt;
            break;
        }
    }
    placePatrols();
    relief={};
    relief.checkAt=(132+int(raidSeed%31))*60;
}
namespace {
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
// The worn pack is searchable alongside its loose cargo. Nested bags stay
// closed. Each stowed and equipped frame gets its own ordinal on the body.
void dropInventory(vector<Loot> &loot, Vec pos, Loadout &gear, Pockets &packed) {
    Loot corpse{pos,1};
    for (int i=readyCount;i<cellCount;i++) unloadCell(gear,packed,i,corpse.bag,corpse.packs);
    corpse.packs.addLoss(gear,corpse.bag);
    for (auto &arm:gear.arms) if (isFrame(arm.frame)) {
        corpse.packs.setKit(Pockets::storeKey(arm.frame,corpse.bag[arm.frame]++),arm);
        arm={};
    }
    const Bag rest=gear.contents();
    for (int i=0;i<Count;i++) corpse.bag[i]+=rest[i];
    if (corpse.bag.slots()) {
        corpse.bag.arrange();
        loot.push_back(std::move(corpse));
    }
}
}
void Game::settle(int id, bool success) {
    auto &u = user[id];
    auto &b = p[id];
    auto &actor = a[id];
    if (b.result)
        return;
    if (haunt.holds(id)) haunt.captive=-1;
    if (choir.holds(id)) releaseChoir();
    auto &log=reports[id];
    log.outcome=success ? End::Extracted : actor.hp<=0 ? End::Killed :
                  time>=limit ? End::TimedOut : End::Abandoned;
    log.duration=std::max(0,time-log.started);
    u.xp = b.xp;
    u.gear.quick = b.gear.quick;
    if (success) {
        quietRelics(id);
        // Reserve one recovered item until the trader receives it. A delivery
        // cannot be accidentally sold, redeployed or lost in another raid.
        for (int j = 0; j < jobCount; j++) {
            int mask = 1 << j;
            if (jobs[j].district != bits.district || !(b.found & u.accepted & mask)) continue;
            auto it = std::find(b.gear.cells.begin(), b.gear.cells.end(), jobs[j].item);
            if (it != b.gear.cells.end())
                b.gear.set(int(it - b.gear.cells.begin()), None);
            else if (!carried[id].consume(jobs[j].item)) continue;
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
    } else {
        dropInventory(loot,actor.pos,b.gear,carried[id]);
    }
    carried[id] = {};
    b.gear.clearGear();
    actor.swing={Grip::Fists};
    b.holstered=0;
    b.reload=0;
    b.changeLoad=0;
    b.vision = b.torch = 0;
    actor.look = 0;
    actor.hp = 0;
    b.result = success ? 1 : -1;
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
    if (raid && held(id) && op!=Op::Abandon && op!=Op::Close) return false;
    if (raid && actor.swing.frame && op!=Op::Close && op!=Op::Abandon && op!=Op::Speak &&
        op!=Op::Pose && op!=Op::Light) return fail(Problem::Busy);
    Loadout &gear = raid ? b.gear : u.gear;
    if (op==Op::ChooseRaider) {
        if (raid || k<0 || k>=raiderCount)return false;
        u.raider=uint8_t(k);
        return true;
    }
    if (op==Op::Speak) {
        if(!raid || k<0 || k>=3 || c.value<0)return false;
        return say(id,k,uint32_t(c.value)) || fail(Problem::Busy);
    }
    if (op == Op::Move)
        return transfer(id, c);
    if (op == Op::Sort) {
        if (raid ? (!reachable(id, b.opened) || c.value != b.opened) : c.value != -1)
            return fail(Problem::OutOfReach);
        if (!raid) return u.stash.arrange(true);
        if (b.searchUntil) return fail(Problem::Searching);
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
        if (op == Op::Accept || op == Op::Deliver) {
            if (k < 0 || k >= jobCount || jobs[k].vendor != c.value) return false;
            int mask = 1 << k;
            if (op == Op::Accept) {
                if ((u.done | u.accepted | u.secured) & mask) return false;
                u.accepted |= mask;
                // If every square is full the trader keeps the enclosure.
                // A later Issue request can collect it or replace a lost copy.
                if(u.canIssue(enclosure[k]))u.stash.add(enclosure[k]);
            } else {
                if (!(u.secured & mask) || u.cash > INT32_MAX - jobs[k].reward) return false;
                u.secured &= ~mask;
                u.done |= mask;
                u.cash += jobs[k].reward;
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
            if (!gear.valid() || !u.packed.valid(gear))
                return fail(Problem::Incompatible);
            if (!live() && (time || loot.size() > world(bits).sites.size()))
                reset();
            if (time > 420 * 60)
                return false;
            // Reserve a body for each active actor and the new player. Repeated
            // redeployments cannot push a loot index past the snapshot limit.
            auto alive = std::count_if(a.begin(), a.end(), [](const Actor &v) { return v.hp > 0; });
            if (loot.size() + alive >= lootLimit)
                return fail(Problem::Limit);
            float best = -1;
            int spawn = -1;
            for (int slot = 0; slot < clients; slot++) {
                int i = (slot + raidSeed%clients)%clients;
                float score = 1000;
                for (int n = 0; n < clients; n++)
                    if (a[n].hp > 0)
                        score = std::min(score, p[n].spawn == i ? -1.f : dist(spawns[i], a[n].pos));
                // A late player can share an approach with a relief patrol
                // or a rival. Prefer a screened opening and never overlap.
                if (time>0 && score>=0) {
                    if (score<1.5f) continue;
                    for (int n=clients;n<actors;++n) {
                        if (a[n].hp<=0) continue;
                        const float gap=dist(spawns[i],a[n].pos);
                        if (gap<1.5f) {score=-1;break;}
                        if (gap<22 || clear(spawns[i],a[n].pos,bits))
                            score=std::min(score,gap*.16f);
                    }
                }
                if (score > best) {
                    best = score;
                    spawn = i;
                }
            }
            if (spawn < 0)
                return false;
            actor = {};
            actor.pos = spawns[spawn];
            actor.hp = 100;
            seepUntil[id]=0;
            chatter[id]={};
            const Vec approach=world(bits).approaches[spawn]-actor.pos;
            actor.yaw = std::atan2(approach.x,-approach.z);
            input[id] = {};
            input[id].yaw = actor.yaw;
            b = {};
            views[id]={};
            for (auto &c:loot) c.known[id].reset();
            reports[id]={};
            reports[id].started=time;
            reports[id].district=bits.district;
            reports[id].role=u.raider;
            b.spawn = spawn;
            b.gear = u.gear;
            carried[id] = std::move(u.packed);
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
        if (op == Op::Cancel || op == Op::Purchase) {
            for (auto it = orders.begin(); it != orders.end(); ++it) {
                if (it->id != k) continue;
                const Order o=*it;
                const bool buying=op==Op::Purchase;
                if (buying == (o.seller==id)) return false;
                if (buying && u.cash<o.price) return fail(Problem::NoCredit);
                if (buying && user[o.seller].cash>INT32_MAX-o.price) return fail(Problem::Limit);
                // A listing is an indivisible lot. The arrival may need more
                // than one cell if an existing stack is almost full.
                if (!u.stash.add(o.item,o.quantity)) return fail(Problem::Limit);
                if (buying) {
                    u.cash-=o.price;
                    user[o.seller].cash+=o.price;
                    // Normalise by the whole listing so fitted extras do
                    // not inflate the market for an unmodified frame.
                    int base=items[o.item].value*o.quantity;
                    for (Item part:o.kit.parts) if (part!=None) base+=items[part].value;
                    if (o.kit.charge) base+=o.kit.charge*items[o.kit.ammo()].value;
                    prices[o.item]=clamp(prices[o.item]*.75f+.25f*o.price/base,.55f,2.f);
                }
                if (o.loss) u.stored.setLoss(Pockets::storeKey(o.item,u.stash[o.item]-1),o.loss);
                if (isFrame(o.item)) u.stored.setKit(Pockets::storeKey(o.item,u.stash[o.item]-1),o.kit);
                u.stash.arrange();
                orders.erase(it);
                return true;
            }
            return false;
        }
        if (!item) return false;
        if (op == Op::Buy && sold(k)) {
            const int cost=lotPrice(k);
            if (u.cash < cost) return fail(Problem::NoCredit);
            if (!u.stash.add(k,stockLot(k))) return fail(Problem::Limit);
            u.stash.arrange();
            u.cash -= cost;
            prices[k] = std::min(2.f, prices[k] * 1.06f);
            return true;
        }
        if ((op!=Op::Sell && op!=Op::List) || !items[k].value) return false;
        if (holdsItems(k) && u.stash[k] && u.stored.emptyCopy(u.stash,Item(k))<0)
            return fail(Problem::Loaded);
        const uint32_t copy=c.from.place==Place::Store ? c.from.bag :
            holdsItems(k) ? uint32_t(u.stored.emptyCopy(u.stash,Item(k))) : 0;
        if (!isStackable(k) && copy>=u.stash[k]) return fail(Problem::Missing);
        if (holdsItems(k) && u.stored.get(Pockets::storeKey(Item(k),copy))) return fail(Problem::Loaded);
        const uint8_t loss=isArmour(k) ? u.stored.lossAt(Pockets::storeKey(Item(k),copy)) : 0;
        const Kit kit=isFrame(k) ? u.stored.kitAt(Pockets::storeKey(Item(k),copy)) : Kit{};
        const int pos=u.stash.stackPos(Item(k),copy);
        const int available=isStackable(k) ? u.stash.unitsAt(pos) : 1;
        const int units=c.quantity ? c.quantity : available;
        if (!units || units>available) return fail(Problem::Missing);
        auto remove=[&]{
            return isStackable(k) ? u.stash.pullStack(Item(k),units,pos)
                             : u.stored.removeEmpty(u.stash,Item(k),copy);
        };
        if (op == Op::Sell) {
            const int credit=resale(k,loss,units,kit);
            if (u.cash>INT32_MAX-credit) return fail(Problem::Limit);
            if (!remove()) return fail(Problem::Missing);
            u.cash += credit;
            prices[k] = std::max(.55f, prices[k] * .95f);
            return true;
        }
        if (c.value<=0 || c.value>99999 || orders.size()>=28 || nextOrder==INT32_MAX)
            return fail(Problem::Limit);
        if (!remove()) return fail(Problem::Missing);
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
    case Op::Jump:
        if (actor.pose || actor.jump || b.vy > 0 || b.stam < 20 || b.health.legs())
            return false;
        b.vy = 3.9f + .0035f * b.xp[2];
        b.xp[2] = std::min(100.f, b.xp[2] + 1);
        b.stam -= 20;
        return true;
    case Op::Light:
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
            const Item other=b.kit().alternate();
            if (!b.gear.count(other))return fail(Problem::NoAmmo);
            Loadout trial=b.gear;
            if(!trial.changeCharge(trial.active)) return fail(Problem::NoRoom);
        } else {
            if(b.energy()>=b.kit().capacity()) return fail(Problem::AlreadyFull);
            if(!b.reserve()) return fail(Problem::NoAmmo);
        }
        b.changeLoad=uint8_t(k==1);
        b.reload = (b.kit().has(Reservoir) ? 2 : 1.35f) * (1 + 1.38f * b.health.armLoad());
        emit(Sound::Clink, id, pos);
        hear(pos,7.f,id,false,Noise::Gear);
        return true;
    case Op::Door:
        if (k < 0 || k >= int(doors.size()) || dist(pos, doors[k]) > 3.5f)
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
        b.opened = k;
        loot[k].searched = true;
        updateSearch(id);
        rummage(id,1.f);
        return true;
    case Op::Close:
        closeSearch(id);
        return true;
    case Op::All:
    case Op::Take: {
        if (!reachable(id, b.opened))
            return fail(Problem::OutOfReach);
        if (op == Op::Take)
            return transfer(id, {Op::Move, k, b.opened, {Place::Store}, {Place::Auto}});
        bool moved = false;
        // Prioritise the specific contract in this container before ordinary loot.
        for (int j = 0; j < jobCount; j++) {
            const auto &job = jobs[j];
            if ((u.accepted & (1<<j)) && bits.district == job.district && b.opened == job.site &&
                visibleBag(id)[job.item] &&
                transfer(id, {Op::Move, job.item, b.opened, {Place::Store}, {Place::Auto}}))
                moved = true;
        }
        for (int j = 0; j < Count; j++) {
            int n = (j + Recording) % Count;
            while (visibleBag(id)[n]) {
                if (!transfer(id, {Op::Move, n, b.opened, {Place::Store}, {Place::Auto}})) break;
                moved = true;
            }
        }
        return moved;
    }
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
void Game::damage(int target, float amount, int source, Zone zone, Impact impact,Harm kind,HeadPart part,FallImpulse impulse) {
    if (target < 0 || target >= actors || source < 0 || source > choirSource ||
        !std::isfinite(amount) || amount <= 0 || zone > Zone::RightLeg) return;
    if (zone == Zone::Auto) zone = Zone::Chest;
    const bool apparition=source>=actors;
    const Vec origin=source==choirSource ? choir.pos : source==tideSource ? haunt.breach : a[source].pos;
    auto &victim = a[target];
    if (victim.hp <= 0) return;
    const Actor before = victim;
    int firstDrop = int(loot.size());
    bool scav = target >= firstScav && victim.faction == scavFaction;
    float raw=amount;
    if (kind!=Harm::Song && (target < clients || scav || victim.faction==1)) {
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
    if (victim.faction!=2) injure(target,zone,amount,kind,target>=clients && (apparition || a[source].faction==2));
    else victim.hp-=amount;
    if (victim.hp > 0) {
        // A stopped pulse leaves a contact flash and a plate sound. Reserve
        // the spray for a hit that actually cut through.
        if (amount>raw*.5f) {
            spill(target,source,before,zone,firstDrop,false);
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
                if (apparition || a[source].faction==2)
                    say(target,dialogue::Panic);
            }
            auto &b=bots[target];
            if (victim.faction==2 && (b.target<0 || b.target==source))
                respond(target,origin,284);
            b.rattled=time+47;
            if (victim.faction!=2 && !held(target))
                react(target,origin,true);
            // A breach has no actor slot or suspicion target.
            if (apparition) return;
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
    if (cast && target>=clients && victim.faction!=2 && !held(target)) {
        speakCue(target,dialogue::Cue::Last);
        if (victim.faction==1) for (int j=clients;j<firstScav;++j) {
            if (j==target || a[j].hp<=0 || a[j].faction!=1 || bots[j].post!=bots[target].post ||
                dist(a[j].pos,victim.pos)>11 || !clear(a[j].pos,victim.pos,bits)) continue;
            if (speakCue(j,dialogue::Cue::Loss)) break;
        }
    }
    if (haunt.holds(target)) haunt.captive=-1;
    if (choir.holds(target)) releaseChoir();
    if (source < clients && source!=target)
        p[source].kills++;
    if (target < clients)
        settle(target, false);
    else if (scav) {
        auto &s = scavs[target - firstScav];
        dropInventory(loot,victim.pos,s.gear,s.packed);
        s = {};
        s.lostAt=time;
        victim.look = 0;
    } else {
        Loot c{victim.pos, 1};
        if (victim.faction==2) {
            constexpr Item remains[]{SplitJaw,GallBladder,HaloEye,SumpMucus};
            c.bag[remains[hollow(victim)]]++;
            if (roll()<.08f) c.bag[NerveWhorl]++;
        } else if (victim.faction == 1) {
            const int post=bots[target].post;
            if (post>=0 && post<int(relief.lastLoss.size()))
                relief.lastLoss[post]=std::max(1,time);
            c.bag[rng() % 4]++;
            c.bag[roll() < .5f ? Bandage : Patch]++;
            c.bag[Shell]++;
            if (policeVest(victim)!=None) c.bag[policeVest(victim)]++;
            if (roll() < .46f) c.bag[Webbing]++;
            for (int j=0;j<2;++j) {
                Item piece=j==0 ? Shell : policeVest(victim);
                if (piece!=None) c.packs.setLoss(Pockets::storeKey(piece),bots[target].wornLoss[j]);
            }
            const auto &kit=bots[target].issued;
            if (kit.zoom()>0) {
                c.packs.setKit(Pockets::storeKey(kit.frame),kit);
                ++c.bag[kit.frame];
            } else if (roll()<.38f) c.bag[kit.frame!=None ? kit.frame : roll()<.5f ? Vesper : Lumen]++;
            if (roll() < .48f) c.bag[Torch]++;
            Item charge=c.bag[Vesper]?VesperRibbon:c.bag[Lumen]?LumenShard:KiteSpark;
            c.bag[charge]+=stockLot(charge)/2+(raidSeed+time+target)%stockLot(charge);
        }
        c.bag.arrange();
        loot.push_back(c);
    }
    victim.hp=0;
    spill(target,source,before,zone,firstDrop,true,impulse);
}
void Game::pulse(int id) {
    auto &b = p[id];
    auto &shooter = a[id];
    auto &i = input[id];
    if (b.cd > 0 || b.reload > 0 || b.energy() <= 0 || b.holstered || shooter.swing.frame)
        return;
    --b.gear.arms[b.gear.active].charge;
    b.cd = b.kit().cooldown();
    float volume = b.kit().has(Hush) ? .38f : 1;
    Vec angle=shooterAngles(b,time);
    const float yaw=shooter.yaw+angle.x,pitch=i.pitch+angle.z;
    // The playable square is 171.3 m across. Clip the ray at the map edge,
    // keeping missed trajectories and replicated effects within world bounds.
    Vec forward=front(yaw)*std::cos(pitch);
    const Vec start=shooter.view();
    auto edge=[](float p,float d,float bound){
        return std::abs(d)<.0001f ? 260.f : (std::copysign(bound,d)-p)/d;
    };
    const float rise=std::sin(pitch);
    const float reach=std::min({edge(start.x,forward.x,88),edge(start.z,forward.z,88),
                                edge(shooter.eye(bits),rise,75)});
    Ray ray{start, start+forward*reach, shooter.eye(bits),shooter.eye(bits)+reach*rise};
    // Select a past server frame using measured latency. Never trust a client timestamp.
    int back = clamp(rewindTicks[id], 0, 9), when = time - back;
    const auto &past = history[std::max(0, when) % history.size()];
    bool rewind = back > 0 && when >= 0 && past.frame == when && past.life[id] == user[id].runs;
    const auto profile=b.kit().pulse();
    auto result=sweep(id,ray,profile,rewind?past.bits:bits,AllTargets,rewind?&past:nullptr);
    const bool hit=result.target>=0 || result.song;
    flyby(id,result);
    if (hit) pulseDamage(id,result,profile.power*profile.retained(result.distance),
                         Impact::Standard,chargeHarm(b.kit().ammo()));
    effect(result.trail);
    emit(Sound::Pulse, id, shooter.pos, volume, 0, hit);
    hear(shooter.pos,30*volume,id);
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
            if (d>=range || d<.09f || smoke(at,v.view()) ||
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
    int age = choir.stage==Choir::Quiet ? time - haunt.choirAt : -1;
    const int elapsed=time-haunt.breachAt;
    if (age==0) haunt.voices={};
    if (age>=0 && age<600)
        attend(haunt.voices,Haunting::choir(rooms[0]),3.77f,17.f,true);
    if (elapsed>=65 && elapsed<Haunting::retreat && haunt.captive<0) {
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
    if (elapsed>=0 && elapsed<=Haunting::end) undertide(elapsed);
}
void Game::undertide(int elapsed) {
    using H=Haunting;
    auto &h=haunt;
    const Vec at=h.breach;
    const float eye=elevation(at,bits)+2.72f;
    auto exposed=[&](Vec point) {
        return Ray{at,point,eye,elevation(point,bits)+.36f}.loss(bits)==0;
    };
    // The initial shock travels through the flooded floor. Reaching the
    // bank before the last ring closes still avoids this hit completely.
    if (elapsed==180) {
        emit(Sound::Undertide,-1,at,1.35f);
        events.back().tone=1;
        events.back().take=uint8_t((time/23+raidSeed)%4);
        for (int j=0;j<actors;++j) {
            if (a[j].hp<=0 || dist(a[j].pos,at)>=4.8f || ground(a[j].pos,bits)!=Waterway ||
                !exposed(a[j].pos)) continue;
            if (j<clients) {p[j].stam=0; p[j].tired=1;}
            damage(j,24,tideSource,j%2 ? Zone::LeftLeg : Zone::RightLeg,Impact::Standard,Harm::Lash);
        }
    }
    if (elapsed==H::firstLash || elapsed==H::secondLash) {
        // Acquire afresh each time, then commit to the floor. A sprint
        // can outrun us, a sidestep can dodge and smoke denies a new lock.
        h.resetLash();
        int target=-1;
        float nearest=H::reach;
        for (int j=0;j<actors;++j) {
            const auto &v=a[j];
            if (v.hp<=0 || v.faction==2 || choir.holds(j)) continue;
            const float distance=dist(at,v.pos);
            if (distance>nearest || smoke(at,v.pos) || !exposed(v.pos) ||
                Ray{at,v.view(),eye,v.eye(bits)}.loss(bits)>0) continue;
            nearest=distance;
            target=j;
        }
        if (target<0) return;
        Vec d=a[target].pos-at;
        h.lashAt=uint16_t(elapsed);
        h.lashX=int16_t(std::round(d.x*100));
        h.lashZ=int16_t(std::round(d.z*100));
        if (elapsed==H::secondLash && nearest<=H::rush) {
            // The shell rushes along a free corridor and springs over
            // the last stretch. In tight spaces use another whip instead.
            h.leap=1;
            for (int n=1;n<=38;n++) {
                const Vec point=h.shell(elapsed+10+n);
                if (blocked(point,bits,.88f) || std::abs(elevation(point,bits)-elevation(at,bits))>1.2f) {
                    h.leap=0;
                    break;
                }
            }
        }
        emit(Sound::Undertide,-1,h.mark(),1.12f);
        events.back().tone=2;
        events.back().take=uint8_t((raidSeed+elapsed/8)%4);
    }
    if (h.captive>=0) {
        const int j=h.captive, age=elapsed-H::bite;
        auto &v=a[j];
        if (v.hp<=0 || age<0) { h.captive=-1; return; }
        // A bounded, swept carry replaces locomotion. Never put a launch
        // impulse on the player or feed the lift into a subsequent ragdoll.
        v.yaw=std::atan2(-h.direction().x,h.direction().z);
        v.pose=0;v.lean=v.speed=0;
        v.bearing=v.ascent=0;
        if (age<H::spit) {
            const Vec delta=h.mark()-v.pos;
            const float n=delta.len();
            if (n>.001f && age<=H::draw) {
                Vec next=v.pos+delta*(std::min(.11f,n/std::max(1,H::draw-age))/n);
                if (!blocked(next,bits)) v.pos=next;
            }
            v.jump=H::curve(float(age)/H::draw)*(.77f+.074f*std::sin(age*.201f));
            if (age==H::draw || age==H::draw+41) {
                emit(Sound::Undertide,-1,v.pos,.93f);
                events.back().tone=3;
                events.back().take=uint8_t((age+j+raidSeed)%4);
            }
        } else {
            if (age==H::spit) {
                emit(Sound::Undertide,-1,v.pos,1.2f);
                events.back().tone=4;
                events.back().take=uint8_t((raidSeed+j)%4);
            }
            const float t=clamp(float(age-H::spit)/H::flight,0.f,1.f);
            Vec next=v.pos+h.direction()*((1.4f-.8f*t)*3.6f/H::flight);
            if (age>H::spit && !blocked(next,bits) &&
                std::abs(elevation(next,bits)-elevation(v.pos,bits))<.23f) v.pos=next;
            v.jump=.8f*(1-t)+1.64f*t*(1-t);
            if (age>=H::spit+H::flight) {
                h.captive=-1;
                v.jump=0;
                if (j<clients) {
                    auto &runner=p[j];
                    runner.stam=std::max(runner.stam,36.f);
                    runner.tired=runner.vy=runner.walk=0;
                } else {
                    bots[j].dazed=time+36;
                    bots[j].cd=std::max(bots[j].cd,.75f);
                }
                emit(Sound::Step,j,v.pos,1.28f,14,false,true);
                hear(v.pos,14.f,j,false,Noise::Step);
            }
        }
        return;
    }
    if (!h.lashAt) return;
    const int phase=elapsed-h.lashAt;
    if (elapsed==H::end || (!h.leap && phase>=H::warning+H::recoil)) {h.resetLash();return;}
    if (phase!=H::warning) return;
    const Vec aim=h.mark();
    emit(Sound::HollowHit,-1,aim,1.28f);
    if (!exposed(aim)) return;
    float best=H::spread;
    int grabbed=-1;
    for (int j=0;j<actors;++j) {
        const auto &v=a[j];
        if (v.hp<=0 || v.faction==2 || choir.holds(j) || (!h.leap && v.jump>.57f) || dist(v.pos,aim)>H::spread ||
            !exposed(v.pos) || !clear(aim,v.pos,bits)) continue;
        if (!h.leap) {
            if (j<clients) p[j].stam=std::max(0.f,p[j].stam-19);
            damage(j,21,tideSource,h.lashAt==H::firstLash ? Zone::LeftLeg : Zone::RightLeg,Impact::Standard,Harm::Lash);
        } else if (dist(v.pos,aim)<=best) {
            grabbed=j;
            best=dist(v.pos,aim);
        }
    }
    if (grabbed<0) return;
    auto &v=a[grabbed];
    if (grabbed<clients) {
        auto &runner=p[grabbed];
        runner.reload=runner.progress=runner.vy=runner.walk=0;
        v.swing={runner.grip()};
        runner.changeLoad=0;
        closeSearch(grabbed);
        input[grabbed]={};
    }
    v.speed=v.jump=v.lean=0;
    v.pose=v.stride=0;
    h.captive=int8_t(grabbed);
    damage(grabbed,27,tideSource,Zone::RightArm,Impact::Standard,Harm::Bite);
    if (v.hp>0) scream(grabbed);
}
void Game::shiftDoor(int i, int source, float volume) {
    bits.reverse(i);
    emit(Sound::Door,source,world(bits).doors[i],volume);
    // A reversing carriage already travelled part of the way back. Use
    // the same elapsed tick for the motor and the catch on every client.
    events.back().tone=uint8_t(WorldState::travel-bits.remaining(i));
}
void Game::slideDoors() {
    const auto &doors=world(bits).doors;
    for (int i=0;i<int(doors.size());++i) {
        const int left=bits.remaining(i);
        if (!left) continue;
        const auto &door=doors[i];
        bits.position(i,left-1);
        if (open(bits,i)) continue;
        // Reverse before a moving edge can overlap a runner or a creature.
        // Check the next pose, including someone entering since the last tick.
        const bool obstructed=(choir.alive() && inside(choir.pos,door.shape(),.58f) &&
            gateContact(bits,i,door,[&](const Block &leaf){return inside(choir.pos,leaf,.52f);})) ||
            std::any_of(a.begin(),a.end(),[&](const Actor &v) {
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
            Ray path{a[n].pos,a[b.target].pos,1.1f,1.1f};
            float lo,hi;
            if (path.intersect(door.shape(),lo,hi) && !sight(n,b.target)) {
                b.target=-1;
                b.standDown();
                b.recognition=0;
                b.shots=0;
                respond(n,door,331);
            }
        }
    }
}

void Game::step() {
    const auto &exits = world(bits).exits;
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
    phones();
    relic();
    horrors();
    hazards();
    routes();
    if (time>=nextRival && arrivals<2) lateScavs();
    if (time>=relief.checkAt) relieveWatch();
    if (time % 1620 == 300)
        emit(Sound::Thunder, -1, {roll() * 130 - 65, roll() * 130 - 65});
    for (int id = 0; id < clients; id++) {
        auto &q = a[id];
        if (q.hp <= 0)
            continue;
        auto &b = p[id];
        auto &i = input[id];
        b.cd = std::max(0.f, b.cd - tick);
        if (b.reload > 0) {
            b.reload = std::max(0.f, b.reload - tick);
            if (!b.reload) {
                const bool changed=b.changeLoad ? b.gear.changeCharge(b.gear.active) :
                                                 b.gear.fill(b.gear.active)>0;
                b.changeLoad=0;
                if (changed) {
                    emit(Sound::Clink,id,q.pos,.78f);
                    hear(q.pos,5.4f,id,false,Noise::Gear);
                }
            }
        }
        q.pitch = i.pitch;
        bool airborne = q.jump > 0;
        const bool caught=held(id);
        if (!caught) movement(q, b, i, bits);
        if (!caught && airborne && !q.jump) {
            landing(id,-b.vy);
            b.vy=0;
            if(q.hp<=0) continue;
        }
        if (!caught && !q.jump && (airborne || b.walk > (q.pose == 2 ? .58f : q.speed > 4 ? 1.68f : 1.22f))) {
            b.walk = 0;
            float v = airborne ? 1.5f : loud(b, q);
            emit(Sound::Step, id, q.pos, v, b.load(), false, airborne);
            if (ground(q.pos,bits) == Waterway && time - haunt.breachAt > 1080 && v > .84f) {
                haunt.breachAt = time;
                haunt.breach = q.pos;
                haunt.diver = {};
                haunt.stance=0;
                haunt.resetLash();
                emit(Sound::Undertide, -1, q.pos, 1.18f);
                events.back().take=uint8_t((time/31+raidSeed)%4);
            }
            const int interval = time - lastFoot[id];
            lastFoot[id] = time;
            float reach = v*(ground(q.pos,bits)==Timber ? 14.2f : ground(q.pos,bits)==Waterway ? 16.f : 12.f);
            hear(q.pos,reach,id,false,Noise::Step);
            for (int j = clients; j < actors; j++)
                if (a[j].hp > 0 && dist(a[j].pos, q.pos) < reach) {
                    if (dist(a[j].pos, q.pos) < v * 5 || clear(a[j].pos, q.pos, bits)) {
                        auto &b = bots[j];
                        if (a[j].faction == 2 && b.target<0 && !b.release && b.rushing<=time &&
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
        else if (!caught && input[id].fire) pulse(id);
        const float drain = b.health.impaired(Zone::Abdomen) ? 2.f : 1.f;
        b.water = std::max(0.f, b.water - tick * drain * (.18f + q.speed * .032f));
        b.food = std::max(0.f, b.food - tick * drain * (.155f + q.speed * .019f));
        advanceWounds(id);
        q.wound=std::max(b.health.worst(),time<seepUntil[id]?Bleed::Light:Bleed::None);
        if (b.slick) --b.slick;
        if (b.venom) {
            b.stam=std::max(0.f,b.stam-2.6f*tick);
            if (--b.venom && b.venom%360==0) emit(Sound::Poisoned,id,q.pos,.66f);
        }
        if (q.hp <= 0 || time >= limit) {
            const bool expired = q.hp <= 0;
            const Actor before=q;
            int firstDrop=int(loot.size());
            settle(id, false);
            if (expired) spill(id, id, before, Zone::Chest, firstDrop, true);
            continue;
        }
        if (caught) continue;
        bool leaving = switchboard.platform(q.pos,time,bits);
        if (b.calling) {
            b.calling &= bonuses();
            for (int j=0;j<4;j++)
                if ((b.calling & (1<<j)) && !exits[j].contains(q.pos)) b.calling=0;
        }
        for (int j = 0; j < 4; j++)
            if (((b.exits|b.calling) & (1 << j)) && exits[j].contains(q.pos))
                leaving = true;
        b.progress = leaving ? b.progress + tick : 0;
        if (b.progress >= 4)
            settle(id, true);
        if (b.opened >= 0) {
            if (!reachable(id,b.opened)) closeSearch(id);
            else if (b.searchUntil && time>=b.searchUntil) updateSearch(id);
            else if (b.searchUntil && b.searchUntil-time==searchTicks(b.xp[3])/2) {
                rummage(id,.52f);
            }
        }
    }
    wildCalls();
    for (int j = clients; j < actors; j++)
        if (a[j].hp > 0 && !held(j)) {
            Actor prior=a[j];
            think(j);
            if (prior.faction==2) perform(j,prior);
            a[j].rememberMotion(prior.pos,(a[j].jump-prior.jump)/tick);
        }
    conversation();
}
} // namespace dc
