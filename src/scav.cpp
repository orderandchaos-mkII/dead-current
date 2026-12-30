#include "game.hpp"
#include "locks.hpp"
#include "navigation.hpp"
#include "district-activity.hpp"

namespace dc {
namespace {
struct Route {
    Item pack;
    int haul, searchTicks;
    float pace, returnPace, spacing;
};
// Short runs strip a container. Longer circuits skim the best find at each
// stop, then prefer a different area and leave the rest for another visitor.
constexpr Route circuits[scavCount] = {
    {Courier, 2, searchTicks(0), 1.92f, 3.65f, 0},
    {Survey, 8, 230, 1.12f, 2.95f, 16},
    {Satchel, 5, 180, 1.48f, 3.25f, 13},
    {Survey, 9, 240, 1.12f, 2.80f, 28},
#ifdef DC_FULL_DISTRICTS
    {Satchel, 4, 142, 1.68f, 3.46f, 11},  // skims parts along the sidings
    {Courier, 3, 110, 1.86f, 3.61f, 7},   // short dash through a crossing
    {Survey, 7, 206, 1.27f, 3.08f, 21},   // longer haul through the yards
#endif
};

// The two sides are separated by an irregular line. Use the local opening
// level, so that the bend in the levee leaves the pump house upstream.
bool farBank(Vec p, WorldState bits) {
    if(bits.district==mapSize::blackpine)return p.x>17.f;
    if(bits.district==mapSize::highcross)return p.z>10.f-.15f*p.x;
    const auto &cuts = passages(bits);
    auto nearest = std::min_element(cuts.begin(), cuts.end(), [&](Vec a, Vec b) {
        return std::abs(a.x - p.x) < std::abs(b.x - p.x);
    });
    return p.z > nearest->z;
}

// Scouts use known landmarks and choose a different track each raid.
// An unusually long diversion can be worse than moving quietly through
// the watched opening.
int passage(const Game &g, int id, Vec goal) {
    const auto &cuts = passages(g.bits);
    const Vec from = g.a[id].pos;
    if (farBank(from, g.bits) == farBank(goal, g.bits)) return -1;
    int best = -1;
    float cost = 1e6f;
    unsigned bias = g.raidSeed + id * 11u;
    const auto &memory = g.bots[id];
    for (int i = 0; i < int(cuts.size()); i++) {
        const Vec c = cuts[i];
        if (dist(c, from) < 2.5f) return -1;
        float score = dist(from, c) + dist(c, goal);
        if (i == g.conditions.watch) score += 39;
        // Prefer cover around the edge to the busy inspection lanes.
        if (i == 2 || i == 3) score += 11;
        if (i == 0 || i == 5) score -= 22;
        // A recent contact can make even a quiet edge worth avoiding.
        if (g.time - memory.seen < 18 * 60)
            score += 2 * std::max(0.f, 30 - dist(memory.goal, c));
        for (int room : {1, 3})
            if (dist(world(g.bits).rooms[room], c) < 19)
                score += room == g.conditions.surge ? 18 : 8;
        score += (bias * unsigned(2 * i + 1) + i * 7) % 21;
        if (score < cost) { cost = score; best = i; }
    }
    return best;
}

// One runner from each pair takes a chance on a delivery, with the last
// runner rolling independently. Lanes are shared and random, so either
// side of the railway can get a rush. Retreats and contact take priority.
bool riskRun(const Game &g,int id) {
    if (!mapSize::full) return false;
    const int runner=id-firstScav;
    const auto &s=g.scavs[runner];
    const auto choice=orders::decision(g.raidSeed,runner/2,79);
    return (choice&1u)==unsigned(runner%2) && !s.taken && s.exit<0 &&
           g.a[id].hp>=60 && g.bots[id].seen<0;
}

#ifdef DC_FULL_DISTRICTS
// The goods entrance of a staffed building or a known stopping place
// is a good bet for a fresh load. A scout knows the route, never where
// the patrol is standing or the price of an item behind a closed lid.
float delivery(const Game &g,const Site &s) {
    float gap=37;
    for(const auto &post:trial::layout(g.bits.district).watches)
        gap=std::min(gap,dist(post.a,s));
    for(const auto &beat:activity::plan(g.bits.district).beats) {
        gap=std::min(gap,dist(beat.a,s));
        // The patrol stops at the latter two less often.
        gap=std::min(gap,5+std::min(dist(beat.b,s),dist(beat.c,s)));
    }
    const bool supply=s.weapon() || s.pool==Pool::AmmoBox ||
                      s.pool==Pool::Freight || s.pool==Pool::Tackle;
    return 2.9f*(37-gap)+(supply?23.f:0.f);
}
#endif

bool itinerary(const Game &g, int id, Vec goal, vector<Vec> &path) {
    const Vec from = g.a[id].pos;
    const auto &s=g.scavs[id-firstScav];
    const float buffer=riskRun(g,id) ? 0.f : s.taken || s.exit>=0 ? 18.f : 14.f;
    // Only insist on a detour when the destination itself is outside
    // a post. An unsafe fallback is a real choice on a blocked route.
    auto route=[&](Vec point){
        return (buffer>0 && nav::path(from,point,g.bits,path,&g,buffer)) ||
               nav::path(from,point,g.bits,path,&g) || nav::path(from,point,g.bits,path);
    };
    int cut = passage(g, id, goal);
    if (cut >= 0) {
        const float across=farBank(goal,g.bits) ? 1.35f : -1.35f;
        Vec threshold = passages(g.bits)[cut] + (g.bits.district==mapSize::blackpine ? Vec{across,0} : Vec{0,across});
        if (route(threshold)) return true;
    }
    return route(goal);
}

// Estimate exposure along the approach without planning a path to every
// candidate. A threat between the runner and the cache matters too.
float approachDistance(Vec start, Vec end, Vec threat) {
    Vec d = end - start, delta = threat - start;
    float t = clamp((delta.x * d.x + delta.z * d.z) / std::max(.01f, d.x * d.x + d.z * d.z), 0.f, 1.f);
    return dist(start + d * t, threat);
}

int nextSite(const Game &g, int id, const std::bitset<lootLimit> &visited, float spacing) {
    const auto &district = world(g.bits);
    const auto &sites = district.sites;
    const auto &s = g.scavs[id - firstScav];
    const int indoors = room(g.a[id].pos, g.bits);
    const bool home = farBank(g.bots[id].home, g.bits);
    const bool side = farBank(g.a[id].pos, g.bits);
    const bool touring = s.taken >= 2 && spacing > 0;
    const bool risk=riskRun(g,id);
    int best = -1;
    float nearest = 1e6f;
    for (int i = 0; i < int(sites.size()); i++) {
        if (sites[i].level || sites[i].pool==Pool::Field || sites[i].pool==Pool::Body || sites[i].hidden() || visited[i] || !g.loot[i].bag.slots()) continue;
        // Reserve contract sites and starting supplies for players.
        bool reserved = false;
        for (auto &job : jobs) reserved |= job.objective==Objective::Recover && job.district==g.bits.district && i==job.site;
        for (int j = firstScav; j < actors; j++)
            reserved |= j != id && g.a[j].hp > 0 && g.scavs[j - firstScav].site == i;
        if (reserved) continue;
        if(locks::restricted(sites[i],g.bits))continue;
        float d = dist(g.a[id].pos, sites[i]);
        float score = d + (visited.any() ? 2 * std::max(0.f, spacing - d) : 0.f);
        // A shelf on the other side of a wall may be a long walk away.
        // Include the shortest approach through an open door.
        const int building = room(sites[i], g.bits);
        if (building >= 0 && building != indoors) {
            float throughDoor = 1e6f;
            for (int door : {2 * building, 2 * building + 1}) {
                if (!open(g.bits, door)) continue;
                Vec via = district.doors[door];
                throughDoor = std::min(throughDoor, dist(g.a[id].pos, via) + dist(via, sites[i]));
            }
            if (throughDoor == 1e6f) continue;
            score += throughDoor - d + 5;
        }
        // Long circuits do a few stops locally, then work the far bank.
        // Nearby hot sites remain tempting, especially to a lightly laden scout.
        const bool bank = farBank(sites[i], g.bits);
        if (touring && bank == home) score += spacing>20 ? 27.f : 17.f;
        else if (side != bank && !touring) score += 12;
        if constexpr (mapSize::full) {
            // Scouts will gamble on a delivery. Laden crews still prefer
            // a quieter route. Both know the district, never a case's value.
            const auto zone=activity::plan(g.bits.district).exposure(sites[i].display(),g.conditions.surge);
            score+=(risk?-24.f:12.f)*zone.risk;
        } else {
            for (int room : {1, 3})
                if (inside(sites[i], district.rooms[room], 2))
                    score += g.conditions.surge == room ? 26 : 13;
        }
#ifdef DC_FULL_DISTRICTS
        if (risk)score-=delivery(g,sites[i]);
#endif
        for (int j=clients;j<firstScav;++j) {
            if (risk && g.a[j].faction==1) continue;
            if (g.a[j].hp<=0 || (g.a[j].faction==1 && !g.bots[j].sentry)) continue;
            Vec anchor=g.a[j].faction==1 ? g.bots[j].station : g.bots[j].home;
            const bool horror = g.a[j].faction==2;
            float margin=horror ? (mapSize::full ? 34.f : 27.f) : 23.f;
            float gap=approachDistance(g.a[id].pos, sites[i],anchor);
            float weight=horror && mapSize::full ? 4.4f : (spacing>0?3.6f:2.7f);
            score+=weight*std::max(0.f,margin-gap);
        }
        const auto &memory = g.bots[id];
        if (g.time - memory.seen < 24 * 60) {
            score += 3 * std::max(0.f, 23 - approachDistance(g.a[id].pos, sites[i], memory.goal));
            if (building >= 0) score += 14;
        }
        // Longer runs avoid repeated exposure near player insertion routes.
        if (visited.any() && spacing > 0)
            for (auto spawn : district.spawns)
                score += 2 * std::max(0.f, 17 - dist(sites[i], spawn));
        if (score < nearest) {
            nearest = score;
            best = i;
        }
    }
    return best;
}

bool takeOne(Scavenger &s, Loot &source) {
    // Decide against the live stack at the moment of pickup. Another scavenger
    // or a player may have emptied it during the search animation.
    Item choice = None;
    int cell = -1, value = -1, copy = -1;
    bool turn = false;
    float kg = s.gear.weight();
    for (int k = 0; k < Count; k++) {
        if (!source.bag[k] || questKey(k)) continue;
        const int priority=k==Credits ? source.bag.unitsAt(source.bag.stackPos(Credits)) :
                           raidOnly(k) ? 1000 : items[k].value;
        if (priority <= value || kg + items[k].kg > maxLoad) continue;
        // Rivals carry a flat loadout. Leave filled packs and all their
        // contents in the cache, even when another copy of the same bag fits.
        int available = source.packs.emptyCopy(source.bag, Item(k));
        if (available < 0) continue;
        if (isFrame(k)) {
            // Keep the rivals' short salvage routes. A bare frame consumes
            // most of a Courier, so only take one with charge or modules.
            while (available<source.bag[k]) {
                const auto kit=source.packs.kitAt(Pockets::storeKey(Item(k),available));
                if ((kit.charge || kit.fitted()) && kg+items[k].kg+kit.extraWeight()<=maxLoad) break;
                ++available;
            }
            if (available==source.bag[k]) continue;
        }
        bool rotated = false;
        int index = s.gear.space(Item(k), rotated);
        if (index < 0) continue;
        choice = Item(k);
        copy = available;
        value = priority;
        cell = index;
        turn = rotated;
    }
    if (cell < 0) return false;
    if (isStackable(choice)) {
        int n=source.bag.unitsAt(source.bag.stackPos(choice));
        while (n && kg+n*items[choice].kg>maxLoad) --n;
        if (!n || !source.bag.pullStack(choice,n)) return false;
        s.gear.set(cell,choice,false,0,n);
        s.taken++;
        return true;
    }
    // The chosen copy owns its wear, even if another copy is undamaged.
    // Removing it can change the ordinal of the remaining items.
    uint8_t loss = isArmour(choice) ? source.packs.lossAt(Pockets::storeKey(choice, copy)) : 0;
    Kit kit=isFrame(choice) ? source.packs.kitAt(Pockets::storeKey(choice,copy)) : Kit{};
    if (!source.packs.removeEmpty(source.bag, choice, copy)) return false;
    if (kit.frame!=None) {
        s.packed.setKit(Pockets::cellKey(cell),kit);
        s.gear.packedKg=s.packed.weight();
    }
    s.gear.set(cell, choice, turn, loss);
    s.taken++;
    return true;
}

// A Horror's cry is audible behind a runner. Only react at the start of
// a nearby wind-up, using the origin of the sound.
int audibleHorror(const Game &g, int id) {
    if (g.bots[id].target >= 0 || g.time < g.bots[id].distracted) return -1;
    for (int other = clients; other < firstScav; ++other) {
        const auto &q = g.a[other];
        if (q.hp <= 0 || q.faction != 2) continue;
        const bool wind=q.named() ?
            (q.action()==Gesture::Coil || q.action()==Gesture::Challenge) && g.encounter[other-firstVisitor].phase==g.time :
            !q.leap && (q.look&4) && g.bots[other].release-g.time==tellTicks[hollow(q)];
        if (!wind && g.bots[other].challenge!=g.time) continue;
        if (dist(q.pos, g.a[id].pos) <= 22 && clear(q.pos, g.a[id].pos, g.bits)) return other;
    }
    return -1;
}

// Steer toward cover on a short horizon. A corner, a flanking angle or
// getting clear of a charging Hollow can outweigh progress toward loot.
Vec evade(const Game &g, int id, Vec dest, bool beast, bool tell) {
    const auto &b = g.bots[id];
    const Vec from = g.a[id].pos;
    const Vec delta = b.goal - from;
    const float range = delta.len();
    const Vec away = delta * (-1.f / std::max(.01f, range));
    const Vec side{away.z, -away.x};
    const bool flank = !beast && range < 10 && !b.shots && g.time - b.committed < 88;
    const float progress = g.scavs[id - firstScav].exit >= 0 ? 1.f : .39f;
    float best = -1e6f;
    Vec waypoint = from;
    for (int j = -4; j < 4; ++j) {
        const float angle = j * pi / 4;
        const float lateral = std::sin(angle);
        const Vec step = away * std::cos(angle) + side * lateral;
        for (float length : {3.7f, 1.5f, .64f}) {
            const Vec end = from + step * length;
            if (!nav::walkable(from, end, g.bits,.4f)) continue;
            float score = (dist(end, b.goal) - range) * (beast ? 1.45f : .68f);
            score += (dist(from, dest) - dist(end, dest)) * progress;
            if (!clear(end, b.goal, g.bits)) score += 9;
            if (blocked(end + step, g.bits, .48f)) score -= 1.8f;
            if (dist(from, end) < 1) score -= 2;
            if (flank) score += 2.f * std::abs(lateral) - 3.f * std::abs(dist(b.goal, end) - 4.25f);
            if (tell) score += std::abs(lateral) * 8;
            if (score > best) {
                best = score;
                waypoint = end;
            }
            break;
        }
    }
    return waypoint;
}
} // namespace

bool Game::dutyRoute(Vec from,Vec to,vector<Vec> &path,bool avoidNests) const {
    path.clear();
    return nav::path(from,to,bits,path,avoidNests ? this : nullptr);
}
bool Game::postRoute(int id,Vec destination,bool avoidNests) {
    bots[id].approachDoors=bits.doors;
    return dutyRoute(a[id].pos,destination,bots[id].approach,avoidNests);
}

void Game::spawnScavs() {
#ifndef DC_FULL_DISTRICTS
    static constexpr Vec starts[districtCount][scavCount] = {
        {{57, 37}, {-40, 54}, {-21, -34}, {26, 61}},
        {{-26, 61}, {39, 59}, {28, -61}, {-20, -40}}
    };
    const auto &origins=starts[bits.district];
#endif
    arrivals=departures=0;
    nextRival=(mapSize::full?95+int(raidSeed%41):140+int(raidSeed%30))*60;
    for (int i=0;i<scavCount;++i) {
#ifdef DC_FULL_DISTRICTS
        const int lane=raidEntry(firstScav+i);
        if (lane<0) {
            // A hot-reloaded map may have too few safe lanes. Re-enter
            // with the next reinforcement wave instead of stacking bodies.
            scavs[i]={};
            scavs[i].lostAt=0;
            continue;
        }
        enterScav(i,world(bits).spawns[lane],lane);
#else
        enterScav(i,origins[i]);
#endif
    }
}

void Game::enterScav(int i,Vec at,int lane) {
    int id = firstScav + i;
    a[id]={};
    bots[id]={};
    chatter[id]={};
    variations[id]={};
    auto &v = a[id];
    v.pos = bots[id].home = bots[id].goal = at;
    v.hp = 72;
    v.faction = scavFaction;
    scavs[i] = {};
    scavs[i].entrance=lane;
    if (lane>=0) {
        const Vec direction=world(bits).approaches[lane]-at;
        v.yaw=std::atan2(direction.x,-direction.z);
    }
    auto &gear = scavs[i].gear;
    gear.active = Holster;
    gear.arms[Holster].frame = Kite;
    gear.arms[Holster].charge = uint8_t(stockLot(KiteSpark));
    v.weapon={Kite};
    v.swing.grip=Grip::Short;
    gear.worn[Backpack - Head] = circuits[i].pack;
    if (i == 1 || i == 3 || i==6) gear.worn[Body - Head] = Weave;
    if (i == 0 || i == 3 || i==4) {
        gear.worn[Head - Head] = Shell;
        gear.helmetMod = Torch;
    }
    gear.set(0, Bandage);
    gear.set(1, FogCapsule);
    if (int cr=pocketCredits(raidSeed,bits,id,time)) gear.set(2,Credits,false,0,cr);
    // The two high bits signal searching and listening, leaving two
    // costume bits. A fifth runner must never start in a search pose.
    v.look = uint8_t(((i & 3) << 4) | 4 | (gear.wear(Head) != None ? 1 : 0) |
                     (gear.wear(Body) != None ? 2 : 0) | (night && gear.lamp() ? 8 : 0));
}
// A successful runner keeps their haul. A later arrival gets a fresh
// loadout, goals and memory. A corpse retains its own loot record.
void Game::lateScavs() {
    const bool large=mapSize::widthLimit(bits.district)>200;
    const int cap=mapSize::full ? (large?12:8) : 2;
    if (arrivals>=cap) {nextRival=limit+1;return;}
    if (time<nextRival) return;
    nextRival=time+6*60;
    if (time>limit-(mapSize::full?120:150)*60) {nextRival=limit+1;return;}
    int living=0, slot=-1;
    static constexpr int order[]={1,3,2,0,4,5,6};
    for (int n=0;n<scavCount;++n) {
        const int i=order[n];
        if (a[firstScav+i].hp>0) ++living;
        else if (scavs[i].lostAt>=0 && time-scavs[i].lostAt>(scavs[i].escaped?85:45)*60 &&
                 (slot<0 || (mapSize::full && scavs[i].lostAt<scavs[slot].lostAt)))
            slot=i;
    }
    const auto occupied=std::count_if(a.begin(),a.end(),[](const Actor &v){return v.hp>0;});
    if (living>=(mapSize::full?scavCount-1:2) || slot<0 || loot.size()+occupied>=lootCeiling()) return;
    const auto &starts=world(bits).spawns;
    const int lane=mapSize::full ? raidEntry(firstScav+slot) : -1;
    if (mapSize::full && lane<0) return;
    Vec selected=lane>=0 ? starts[lane] : Vec{};
    float best=lane>=0 ? 0.f : -1.f;
    for (size_t i=0;!mapSize::full && i<starts.size();++i) {
        const Vec entry=starts[(raidSeed+time/360+i)%starts.size()];
        if (!unseenEntry(entry) || nestDistance(entry)<30) continue;
        // Prefer an approach where the runner can leave the spawn lane
        // without walking straight into an open line of fire. Preserve the
        // seeded order on ties and keep every unseen-entry exclusion.
        float cover=55;
        for(int j=clients;j<actors;++j)if(a[j].hp>0) {
            const float gap=dist(entry,a[j].pos);
            if(gap<cover && clear(entry,a[j].pos,bits))cover=gap;
        }
        if(cover>best){selected=entry;best=cover;}
        if(best==55)break;
    }
    if(best>=0) {
        enterScav(slot,selected,lane);
        auto &v=a[firstScav+slot];
        if (lane<0) v.yaw=std::atan2(-selected.x,selected.z);
        v.pose=1;
        v.look&=~8;
        const unsigned interval=(raidSeed>>8)+unsigned(arrivals)*43;
        nextRival=time+(mapSize::full ? (large?67:91)+int(interval%32) : 61+int((raidSeed>>8)%19))*60;
        ++arrivals;
    }
}

void Game::scavenge(int id) {
    auto &s = scavs[id - firstScav];
    const auto &route = circuits[id - firstScav];
    auto &v = a[id];
    auto &b = bots[id];
    const auto &d = world(bits);
    v.speed = 0;
    v.lean = 0;
    // Keep a low profile on a survey, while sizing up an unfamiliar
    // silhouette, or within earshot of known nests. A pause to choose a
    // route must never flash the headlamp back on.
    const bool rushing=riskRun(*this,id);
    const bool cautious=b.suspect>=0 || time-b.seen<290 || s.waitUntil>0 ||
                        (s.exit<0 && route.pack==Survey && !rushing) || nestDistance(v.pos)<29.f;
    v.pose = cautious ? 1 : 0;
    v.look = uint8_t((v.look & ~8) | (!cautious && night && s.gear.lamp() && !outage(v.pos) ? 8 : 0));
    auto walk = [&](Vec to, float speed) {
        Vec delta = to - v.pos, before = v.pos;
        float length = delta.len();
        if (length < .01f) return;
        if (b.target < 0) v.yaw = std::atan2(delta.x, -delta.z);
        walkNpc(id,delta*std::min(1.f,speed*tick/length));
        v.speed = dist(v.pos, before) / tick;
        b.walk += v.speed * tick;
        if (b.walk > 1.25f) {
            b.walk = 0;
            const float volume=v.pose ? .36f : speed > 3 ? .98f : .67f;
            emit(Sound::Step,id,v.pos,volume,s.gear.weight());
        }
    };
    auto leave = [&] {
        s.site = -1;
        s.path.clear();
        s.waitUntil = 0;
        b.dwell = 0;
        // Long surveys favour the far shore. Couriers can take a shorter
        // trip, and wounded or overdue runners choose the closest exit.
        float best = 1e6f;
        for (int i = 0; i < int(d.exits.size()); ++i) {
            float score = dist(v.pos, d.exits[i]);
            if (v.hp > 26 && time < limit - 90 * 60 && farBank(d.exits[i], bits) == farBank(b.home, bits))
                score += route.pack == Courier ? 8 : 100;
            // A nearby pickup across a nest can be worse than the walk
            // back. Use the same fixed landmarks as the outbound route.
            for (int j=clients;j<firstScav;++j) {
                const auto &post=bots[j];
                if (a[j].hp<=0 || (a[j].faction==1 && !post.sentry)) continue;
                float gap=approachDistance(v.pos,d.exits[i],a[j].faction==2?post.home:post.station);
                score += 2.6f*std::max(0.f,(a[j].faction==2?24.f:18.f)-gap);
            }
            if (score < best) { best = score; s.exit = i; }
        }
    };
    if (s.exit < 0 && (s.cashOut || s.taken >= route.haul || s.gear.cargo() >= s.gear.capacity() - 1 ||
                       v.hp <= 26 || time > limit - 90 * 60))
        leave();

    // On the way out, check for repeated evasions around the same
    // piece of cover. Commit to a breakaway until clear of that area.
    if (s.exit >= 0 && (!b.dwell || dist(v.pos, b.retreat) > 14)) {
        b.dwell = time + 30 * 60;
        b.retreat = v.pos;
    }

    // Investigate a sound cautiously. Loaded runners keep moving until
    // they see a threat or hear a creature wind up.
    if (b.alert && !b.usingCover() && b.target<0) {
        b.alert = b.investigating();
        if (b.target < 0 && s.exit < 0) {
            s.listenUntil = b.investigating() ? b.searchUntil : time + 80;
            s.waitUntil = 0;
            s.path.clear();
        }
    }
    const int warning = audibleHorror(*this, id);
    if (warning >= 0) {
        b.goal = a[warning].pos;
        b.heard = time;
        b.until = 0;
    }
    if ((s.exit>=0 && b.response!=Bot::Response::Cover && b.response!=Bot::Response::Watch) ||
        warning>=0) b.response=Bot::Response::None;
    if(warning>=0) {b.standDown();b.underFire=0;}
    if (warning<0 && b.target<0 && (b.usingCover() || time<b.underFire)) {
        s.path.clear();s.waitUntil=0;
        if (fight(id)) return;
    }
    if (b.target >= 0 || warning >= 0) {
        const Vec delta = b.goal - v.pos;
        const float range = delta.len();
        const auto &enemy = a[b.target >= 0 ? b.target : warning];
        const bool beast = enemy.faction == 2;
        const bool tell = enemy.named() ? enemy.action()==Gesture::Coil || enemy.action()==Gesture::Strike :
                          beast && (enemy.look & 5);
        // Surveyors crouch out of sight if they spot movement first.
        // A visible turn, a cry or a close encounter breaks that restraint.
        const Vec face=front(enemy.yaw);
        const bool turned=-(face.x*delta.x+face.z*delta.z)>.32f*range;
        // Keep the initiative against a patrol that has not turned around.
        // If a loaded runner can pass quietly, do so instead of starting a
        // second firefight over someone else's haul.
        if (turned || range<5 || b.shots || time<b.underFire || time<b.rattled || beast)
            s.avoiding=false;
        const bool conceal=s.avoiding || (range>5 && !turned && !tell && warning<0 && time>=b.rattled &&
                           !b.shots && !b.usingCover() && time-b.committed<46 &&
                           (route.pack==Survey || beast));
        // Spend a real, lootable capsule when cornered. Field placement,
        // lifetime, hiss and occlusion are identical to player use.
        if (range>3 && !conceal && ((beast && (tell || range<14)) ||
            (!beast && time<b.rattled && (v.hp<27 || (v.hp<=52 && !b.shots && range<10)))) &&
            s.gear.cells[1]==FogCapsule && !smoke(v.pos,b.goal) &&
            fieldItem(id,FogCapsule)) s.gear.set(1,None);
        // Keep moving if we can slip past a distant patrol, time is short,
        // or we're already holding the exit.
        const bool pressOn = s.exit >= 0 && (time >= b.dwell || time > limit - 75 * 60 ||
                                             (!beast && range > 17) ||
                                             d.exits[s.exit].contains(v.pos));
        if (!beast && !conceal && !pressOn && b.target>=0 && warning<0 && v.hp>26) {
            s.path.clear();
            s.waitUntil=0;
            s.listenUntil=time+88;
            if (fight(id)) return;
        }
        // Against Horrors, abandon the current loot stop if one blocks the
        // approach — rivals actively route around Horrors, though an ambush
        // or corner can still catch them.
        if (mapSize::full && beast && s.site>=0 && range<22.f) s.site=-1;
        // Shoot back while breaking contact. Keep the loot or escape
        // route beyond the engagement instead of pursuing a retreating foe.
        if (b.target>=0 && warning<0 && b.cd<=0 && !conceal && !pressOn)
            fireGuard(id,b.target,17);
        v.yaw=std::atan2(delta.x,-delta.z);
        // An exposed distant crossing deserves a shot but not an endless
        // retreat. Keep the planned scavenging path beyond the immediate fight.
        if (!pressOn && (range<37 || warning>=0)) {
            // Two encounters on the same approach mean the route is unsafe.
            // Leave that cache for another day instead of endlessly peeking.
            if (b.committed == time && s.site >= 0) {
                if (time < b.dwell && dist(b.retreat, v.pos) < 7) s.site = -1;
                b.dwell = time + 12 * 60;
                b.retreat = v.pos;
            }
            s.path.clear();
            s.waitUntil = 0;
            s.listenUntil = time + (beast ? 50 : 75);
            if (range < 1.6f && time - b.committed < (beast ? 4 : 9)) {
                v.pose = 1;
                return;
            }
            if (time >= b.until || dist(v.pos, b.waypoint) < .2f) {
                const Vec dest = s.exit >= 0 ? Vec(d.exits[s.exit]) :
                                 s.site >= 0 ? loot[s.site].pos : b.home;
                b.waypoint = evade(*this, id, dest, beast, tell);
                b.until = time + (warning >= 0 ? 48 : tell ? 16 : 32);
            }
            // A short evasive sprint costs more with a full bag. Once a
            // contact drags on, settle back into a sustainable jog.
            const float sprint = 5.85f - .045f * encumbrance(s.gear.weight());
            v.pose=conceal ? 1:0;
            v.look&=~8;
            walk(b.waypoint, conceal ? 1.51f : tell || time - b.committed < 5 * 60 ? sprint : beast ? 4.35f : 3.65f);
            if (b.target < 0) v.yaw = std::atan2(delta.x, -delta.z);
            if (v.speed < .01f) { b.until = 0; v.pose = 1; }
            return;
        }
    } else if (investigate(id)) {
        return;
    } else if (time < s.listenUntil) {
        if (s.exit < 0 && s.site >= 0 && time - b.seen < 80 &&
            approachDistance(v.pos, loot[s.site].pos, b.goal) < 18) s.site = -1;
        Vec delta = b.goal - v.pos;
        v.yaw = std::atan2(delta.x, -delta.z);
        if (time < b.until) {
            walk(b.waypoint, 4.75f);
            v.yaw = std::atan2(delta.x, -delta.z);
        } else {
            v.pose = 1;
            if (time - b.heard < 48 && delta.len() > 3.f && time-b.seen>120) walk(b.goal, 1.27f);
        }
        return;
    }
    if (bags.claimed(s.site)) {
        s.site=-1;s.path.clear();s.waitUntil=0;
    }
    // Spread searches over separate ticks.
    bool canPlan = (time + id) % 12 == 0;
    if (s.site < 0 && s.exit < 0) {
        if (!canPlan) return;
        s.site = nextSite(*this, id, s.visited, route.spacing);
        if (s.site < 0) leave();
        else s.visited[s.site]=true;
    }
    bool leaving = s.exit >= 0;
    Vec goal = leaving ? Vec(d.exits[s.exit]) : loot[s.site].pos;
    if (s.waitUntil > time) {
        v.pose = 1;
        v.look &= ~8;
        if (!leaving && s.site>=0 && !d.sites[s.site].loose() && s.waitUntil-time<=route.searchTicks-8 &&
            (s.waitUntil-time)%65==0)
            rummage(id,.5f);
        return;
    }
    const bool loose=!leaving && d.sites[s.site].loose();
    if ((leaving ? d.exits[s.exit].contains(v.pos) : dist(v.pos,goal)<(loose?.94f:1.85f)) &&
        (loose ? reachable(id,s.site) : clear(v.pos, goal, bits))) {
        s.path.clear();
        const auto look=loose ? d.sites[s.site].display() : goal;
        if (!leaving && dist(v.pos, look) > .04f) v.yaw = std::atan2(look.x - v.pos.x, v.pos.z - look.z);
        v.pose = 1;
        if (!s.waitUntil) {
            if (!leaving && !loose && snareBag(id,s.site)) {
                s.site=-1;
                return;
            }
            if (cast) {
                if (leaving) speakCue(id,dialogue::Cue::Extract);
                else if (!loose && loot[s.site].searched) speakCue(id,dialogue::Cue::Signal,2);
                else if (!loose) speakCue(id,dialogue::Cue::Loot);
            }
            if (!leaving && !loose) openContainer(id,s.site);
            s.waitUntil = time + (leaving ? 240 : loose ? 39 : route.searchTicks);
            if (!leaving && !loose) rummage(id,.84f);
            else emit(Sound::Clink, id, v.pos, .56f);
        }
        if (time < s.waitUntil) return;
        auto take=[&]() {
            auto &box=loot[s.site];
            const Bag prior=box.bag;
            // Their search timer has elapsed even if nothing fits in the rig.
            // Resolve a real, previously unseen item before attempting pickup.
            if (!loose && (invocation.remaining || invocation.bellIn)) {
                for(int pos=0;pos<storeSize;++pos) {
                    if (box.uncovered[pos] || box.deposited[pos]) continue;
                    Item k=Item(box.bag.owner(pos));
                    if (k==None || (isStackable(k) ? box.bag.stackAt(pos)==None :
                        box.bag.anchor(k,box.bag.copyAt(pos))!=pos)) continue;
                    uncover(id,s.site,pos);
                    break;
                }
            }
            if (!takeOne(s,box)) return false;
            if (!loose) stockChanged(s.site,prior);
            return true;
        };
        if (leaving) {
            s.escaped = true;
            ++departures;
            if constexpr (mapSize::full) s.lostAt=time;
            v.hp = 0;
            v.look = 0;
        } else if (take()) {
            if (loose || route.spacing > 0) {
                s.site = -1;
                s.waitUntil = 0;
            } else s.waitUntil = time + searchTicks(0);
            if (loose) {
                emit(Sound::Clink,id,v.pos,.58f);
                hear(v.pos,3.4f,id);
            } else rummage(id,.65f);
        } else {
            s.site = -1;
            s.waitUntil = 0;
        }
        return;
    }
    s.waitUntil = 0;
    if (nav::interrupted(v.pos,s.path,bits,s.pathDoors)) s.path.clear();
    while (!s.path.empty() && dist(v.pos, s.path.back()) < .026f) s.path.pop_back();
    const bool quiet = cautious ||
                       dist(v.pos, passages(bits)[conditions.watch]) < 13.f ||
                       time - b.seen < 220 || b.suspect >= 0;
    // A runner with an empty pack covers ground to reach the first
    // delivery. Slow down for the last approach, before the search
    // begins. A laden surveyor uses the existing measured walking pace.
    float speed=leaving?route.returnPace:route.pace;
    if(mapSize::full && !leaving && !s.taken) {
        const float approach=clamp((dist(v.pos,goal)-5.f)/16.f,0.f,1.f);
        const float travel=rushing ? std::min(3.9f,route.returnPace+.28f) :
                           route.pack==Survey ? speed : speed+.72f;
        speed+=(travel-speed)*approach;
    }
    const float pace=quiet?std::min(1.58f,speed):speed;
    const auto intent=quiet?nav::Intent::Quiet:nav::Intent::Travel;
    if (s.path.empty()) {
        if (b.crossing.until>time && nav::shortcut(*this,id,s.path,goal,pace,intent))return;
        if (!canPlan) return;
        if (!itinerary(*this, id, goal, s.path)) {
            if(nav::shortcut(*this,id,s.path,goal,pace,intent))return;
            if (leaving) s.exit = (s.exit + 1) % int(d.exits.size());
            else s.site = -1;
            return;
        }
    }
    // Respect the route's chosen shore crossing and the caution of a
    // loaded courier, even where a fence could shorten the trip.
    if(nav::shortcut(*this,id,s.path,s.path.front(),pace,intent))return;
    if (quiet) { v.pose = 1; v.look &= ~8; }
    walk(s.path.back(),pace);
    if (v.speed < .01f) s.path.clear(); // A door may have shut since planning.
}
} // namespace dc
