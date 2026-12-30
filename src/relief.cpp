#include "orders.hpp"
#include "militia.hpp"
#include "locks.hpp"
#include "navigation.hpp"
#include "horror-space.hpp"
#include "rooms.hpp"
#ifdef DC_FULL_DISTRICTS
#include "district-activity.hpp"
#endif

namespace dc {
using orders::decision;

// An arrival needs actual cover from every living human. Looking away,
// foliage, smoke, darkness and a temporarily blinded camera don't count.
bool Game::unseenEntry(Vec entry,bool firstWatch,bool raider) const {
    // Most rejected positions in a busy district are already occupied.
    // Check every spacing constraint before tracing sightlines to players.
    for (int j=0;j<actors;++j) {
        const auto &other=a[j];
        if (other.hp<=0) continue;
        const float range=dist(entry,other.pos);
        const float gap=firstWatch ? (other.faction==1 ? 2.6f : 12.f) : 25.f;
        const bool competing=raider && (j<clients || j>=firstScav);
        // Covered approaches can be close to an occupied street. After
        // the opening window, fall back to reinforcement distances.
        const bool opening=firstWatch && time<=militiaReady;
        const float clientGap=opening ? patrolClearance : 40.f;
        if (range<(competing ? (time ? 40.f : 105.f) : (j<clients ? clientGap : gap))) return false;
    }
    // The initial shift can take up assigned indoor stations. A later
    // reinforcement must walk in from a separate, empty street.
    if (blocked(entry,bits,.54f) || locks::restricted(entry,bits) || (!firstWatch && acoustic::roomAt(entry,bits)>=0)) return false;
    const float floor=elevation(entry,bits);
    for (int j=0;j<(raider ? actors : clients);++j) {
        if (j>=clients && j<firstScav) continue;
        const auto &other=a[j];
        if (other.hp<=0) continue;
        const float range=dist(entry,other.pos);
        const Vec off=(entry-other.pos)*(1.f/range);
        const Vec across={-off.z*.4f,off.x*.4f};
        for (Vec at:{entry,entry+across,entry-across}) {
            for (float h:{.35f,1.25f,1.98f}) {
                const Ray ray{other.view(),at,other.eye(bits),floor+h};
                if (!ray.loss(bits,true)) return false;
            }
        }
    }
    for (const auto &box:loot)
        if (box.type==1 && dist(entry,box.pos)<6.f) return false;
    return true;
}

// Humans and independent raiders draw from exactly the same deck. Reject
// occupied or exposed lanes after shuffling, so distance never ranks one
// surviving start above another. Loading a new client consumes no combat RNG.
int Game::raidEntry(int id) const {
    const auto &starts=world(bits).spawns;
    const int count=int(starts.size());
    if (!count) return -1;
    if (!mapSize::full) {
        // The compact test scenes retain their six fixed start priorities.
        int best=-1;
        float score=-1;
        for (int k=0;k<count;++k) {
            const int lane=(k+int(raidSeed%count))%count;
            const Vec at=starts[lane];
            float nearest=1000;
            for (int j=0;j<clients;++j) if (a[j].hp>0)
                nearest=std::min(nearest,p[j].spawn==lane ? -1.f : dist(at,a[j].pos));
            if (time>0) {
                if (nearest<1.5f) continue;
                for (int j=clients;j<actors;++j) if (a[j].hp>0) {
                    const float gap=dist(at,a[j].pos);
                    if (gap<1.5f) {nearest=-1;break;}
                    if (gap<22 || clear(at,a[j].pos,bits)) nearest=std::min(nearest,gap*.16f);
                }
            }
            if (nearest>score) {best=lane;score=nearest;}
        }
        return best;
    }
    vector<int> lanes(count);
    for (int i=0;i<count;++i) lanes[i]=i;
    const unsigned draw=decision(raidSeed,bits.district,211)^decision(0,id,time);
    int serial=0;
    for (unsigned n=unsigned(count);n>0;--n) {
        unsigned x;
        do x=decision(draw,id,++serial); while (x<(0u-n)%n);
        const int lane=lanes[x%n];
        lanes[x%n]=lanes[n-1];
        const Vec at=starts[lane];
        bool reserved=false;
        for (int j=0;j<clients;++j)
            if (a[j].hp>0 && p[j].spawn==lane) reserved=true;
        for (int j=0;j<scavCount;++j)
            if (a[firstScav+j].hp>0 && scavs[j].entrance==lane) reserved=true;
        if (reserved || !unseenEntry(at,false,true)) continue;
        const float eye=elevation(at,bits)+1.55f;
        bool exposed=false;
        for (int j=clients;j<firstScav;++j) {
            const auto &other=a[j];
            if (other.hp<=0 || (!time && dist(at,other.pos)>96)) continue;
            if (!Ray{other.view(),at,other.eye(bits),eye}.loss(bits)) {
                exposed=true;
                break;
            }
        }
        if (!exposed) return lane;
    }
    return -1;
}

namespace {
struct WatchPost {
    int alive=0, fallen=0;
    array<int,2> slots{};
};
struct Arrival {
    int slot=-1;
    Vec entry{};
    vector<Vec> route;
};
void assign(Game &g,Arrival &arrival,unsigned roll) {
    const int id=arrival.slot;
    auto &b=g.bots[id];
    auto &v=g.a[id];
    // Only the duty station and patrol survive. In particular this watch
    // has no knowledge of the person who killed its predecessor.
    Bot shift;
    shift.post=b.post;
    shift.station=b.station;
    shift.watchYaw=b.watchYaw;
    shift.goal=shift.home=b.home;
    shift.patrol=b.patrol;
    shift.via=b.via;
    shift.sentry=b.sentry;
    shift.joining=true;
    shift.approach=std::move(arrival.route);
    shift.approachDoors=g.bits.doors;
    // Voice assignment counts each uniform in roster order. Preserve that
    // order so other speakers cannot change voice halfway through the raid.
    const auto uniform=v.look&0x30;
    v={};
    v.pos=arrival.entry;
    v.hp=65;
    v.faction=1;
    v.look=uint8_t(uniform);
    const Vec to=shift.approach.back()-v.pos;
    v.yaw=std::atan2(to.x,-to.z);
    garrison::issue(v,shift,roll,false);
    shift.wornLoss={uint8_t(30+(roll>>6)%41),uint8_t(policeVest(v)==None ? 0 : 31+(roll>>13)%43)};
    b=std::move(shift);
    g.variations[id]={};
    g.chatter[id]={};
}

// Use the same screened entrances for a shift and a crossfire replacement.
bool walkIn(Game &g,int id,unsigned roll) {
    const auto home=g.bots[id].home;
    vector<std::pair<float,Vec>> options;
#ifdef DC_FULL_DISTRICTS
    const auto &d=trial::layout(g.bits.district);
    for (int i=0;i<int(d.thresholds.size());i++) {
        const auto &door=d.thresholds[i];
        if (door.gate>=0)continue;
        const Vec at=door.at+door.out*1.15f;
        const float gap=dist(at,home);
        if (gap>=36 && gap<=115) options.emplace_back(gap+float(decision(roll,i,92)%36),at);
    }
#endif
    for (auto at:world(g.bits).spawns)
        if (dist(at,home)>36)options.emplace_back(120+dist(at,home),at);
    std::stable_sort(options.begin(),options.end(),[](auto &x,auto &y){return x.first<y.first;});
    Arrival member;
    member.slot=id;
    int routes=0;
    for (const auto &option:options) {
        member.entry=option.second;
        if (!g.unseenEntry(member.entry) || g.nestDistance(member.entry)<21)continue;
        if (g.dutyRoute(member.entry,home,member.route,true) && !member.route.empty()) {
            assign(g,member,roll);
            return true;
        }
        if (++routes==3) break;
    }
    return false;
}

#ifdef DC_FULL_DISTRICTS
// The original nests are also used by the district editor. Include the
// additional territories in both vacancy and cross-faction replacement rolls.
vector<Vec> nestSites(int district) {
    const auto &base=trial::layout(district).nests;
    const auto &extra=activity::plan(district).nests;
    vector<Vec> sites(base.begin(),base.end());
    sites.insert(sites.end(),extra.begin(),extra.end());
    return sites;
}
#endif

bool nestArrival(Game &g,int id,Vec nest,float phase) {
    for (int p=0;p<clients;++p)
        if(g.a[p].hp>0 && dist(g.a[p].pos,nest)<45.f)return false;
    // A passing patrol can exclude an entire small nest. Check the far
    // edge of the same block before moving on to the next territory.
    // Every point has the same player, visibility and patrol exclusions.
    for (int n=0;n<(mapSize::full?108:72);++n) {
        const float radius=n<72 ? (n<36?1.5f:8.25f)+float(n%9)*.75f : 16.f+float(n%9)*1.25f;
        Vec alt=nest+front(phase+n*2.39996f)*radius;
#ifdef DC_FULL_DISTRICTS
        // The terrain continues beyond the district into the backdrop.
        // Keep replacements inside the surveyed streets, including when a
        // peripheral nest needs the wider set of search positions.
        if(!inDistrict(alt,-1,g.bits.district))continue;
#endif
        // A nest can try over a hundred offsets. Only sweep a full-sized
        // body and its first stride once the approach is clear.
        bool close=false;
        for(int p=0;p<clients;++p) if(g.a[p].hp>0 && dist(g.a[p].pos,alt)<45.f)close=true;
        if(close || g.guarded(alt,18.f) || !g.unseenEntry(alt) ||
           !nav::roamingStart(alt,g.bits,nav::body(g.a[id])))continue;
        auto &v=g.a[id];
        const int type=int(hollow(v));
        v={};
        v.pos=alt;
        v.hp=hollowHP[type];
        v.faction=2;
        v.look=uint8_t(type<<4);
        v.yaw=phase;
        auto &b=g.bots[id];
        b={};
        b.home=b.goal=alt;
        b.cd=.25f;
        g.chatter[id]={};
        g.variations[id]={};
        return true;
    }
    return false;
}
} // namespace

void Game::replaceCasualty(int id,int source) {
    if (id<clients || id>=operatorSlot || (mapSize::full && id==particleSlot) ||
        source<clients || source>choirSource || a[id].hp>0 || relief.replacementAt[id])return;
    const int killed=a[id].faction, killer=source>=actors ? 2 : a[source].faction;
    if (!((killed==1 && killer==2) || (killed==2 && killer==1)))return;
    const int when=time+60*60+int(decision(raidSeed^0xa7138b5u,id,time)%3601);
    relief.replacementAt[id]=when;
    relief.nextReplacement=std::min(relief.nextReplacement,when);
}
void Game::relieveCasualties() {
    if (time<relief.nextReplacement)return;
    relief.nextReplacement=limit+1;
    const auto living=std::count_if(a.begin(),a.end(),[](const Actor &v){return v.hp>0;});
    int free=int(lootCeiling())-int(loot.size())-int(living);
    for(int id=clients;id<operatorSlot;++id) {
        auto &due=relief.replacementAt[id];
        if(!due)continue;
        if (a[id].hp>0) {due=0; continue;}
        if (time>=due && time<limit) {
            const unsigned roll=decision(raidSeed,id,due);
            bool arrived=false;
            const bool guard=a[id].faction==1;
            const auto kind=a[id].visitor();
            const int need=kind==Visitor::Porter ? 1+carriedBags : 1;
            if (free>=need) {
                if(guard)arrived=walkIn(*this,id,roll);
                else if(kind==Visitor::None) {
                    // Try the original territory first, then the vacant nests.
                    float phase=float(roll%360)*(pi/180.f);
                    arrived=nestArrival(*this,id,bots[id].home,phase);
#ifdef DC_FULL_DISTRICTS
                    const auto homes=nestSites(bits.district);
                    for(size_t n=0;!arrived && n<homes.size();++n)
                        arrived=nestArrival(*this,id,homes[(roll+n)%homes.size()],phase);
                    // Visitor haunts are additional surveyed outdoor approaches.
                    const auto &haunts=trial::layout(bits.district).visits;
                    for(size_t n=0;!arrived && n<haunts.size();++n)
                        arrived=nestArrival(*this,id,haunts[(roll+n)%haunts.size()],phase);
#endif
                } else {
                    arrived=placeVisitor(id,kind,bots[id].home,-1,true);
#ifdef DC_FULL_DISTRICTS
                    const auto &homes=trial::layout(bits.district).visits;
                    for(size_t n=0;!arrived && n<homes.size();++n) {
                        Vec at=homes[(roll+n)%homes.size()];
                        if(kind==Visitor::Moth)at=mothRoost(at,roll+n);
                        // Check the actual offset and full body height. The
                        // centre can be occupied while a side lane is clear.
                        arrived=placeVisitor(id,kind,at,-1,true);
                    }
#endif
                }
            }
            if(arrived) {
                due=0;
                free-=need;
                if(guard)++relief.guardsReplaced;
                else ++relief.horrorsReplaced;
                continue;
            }
            // Never pop in beside a player or in a watched doorway. A blocked
            // arrival retries with a different entry order a few seconds later.
            due=time+121+int(roll%124);
        }
        relief.nextReplacement=std::min(relief.nextReplacement,due);
    }
}

#ifdef DC_FULL_DISTRICTS
// Look for the nearest usable way into the assigned watch. The destinations
// do not follow players. The first few candidates are along the guard's own
// round. Branches beside public doors and side lanes cover a watched corner.
static bool musterEntry(Game &g,int id) {
    auto &v=g.a[id];
    auto &b=g.bots[id];
    if (g.unseenEntry(b.home,true)) {
        v.pos=b.home;
        return true;
    }
    const auto &layout=trial::layout(g.bits.district);
    const unsigned seed=decision(g.raidSeed,b.post,g.time/120);
    int searches=0;
    auto enter=[&](Vec at){
        if (dist(at,b.home)<3 || dist(at,b.station)>39 ||
            !inDistrict(at,-1,g.bits.district) || blocked(at,g.bits,.58f) ||
            !g.unseenEntry(at,true)) return false;
        vector<Vec> route;
        if (nav::walkable(at,b.home,g.bits,.48f)) route.push_back(b.home);
        else {
            // A nearby point across a fence might be a block away on
            // foot. Cap both the path work and the actual walk back.
            if (searches>=4) return false;
            ++searches;
            if (!g.dutyRoute(at,b.home,route,true) || route.empty()) return false;
            float length=0;
            Vec p=at;
            for (auto it=route.rbegin();it!=route.rend();++it) {
                length+=dist(p,*it);
                if(length>55) return false;
                p=*it;
            }
        }
        v.pos=at;
        const Vec leg=route.back()-at;
        v.yaw=std::atan2(leg.x,-leg.z);
        b.joining=true;
        b.approach=std::move(route);
        b.approachDoors=g.bits.doors;
        b.goal=b.home;
        return true;
    };
    for (Vec stop : {b.patrol,b.post>=originalPosts ? b.via : b.station}) {
        Vec way=stop-b.home;
        const float distance=way.len();
        if (distance<4) continue;
        for (float along : {8.f,16.f,24.f,32.f}) {
            if (enter(b.home+way*(std::min(distance,along)/distance))) return true;
            if (along>=distance) break;
        }
    }
    for (const auto &door:layout.thresholds) {
        if(door.gate>=0 || dist(door.at,b.home)>35)continue;
        if(enter(door.at+door.out*1.5f))return true;
    }
    // Rotate the search with the shift, never with a player's bearing.
    const float yaw=(seed%360)*(pi/180.f);
    for (float radius : {9.f,17.f,25.f,31.f,37.f})
        for(int j=0;j<8;++j)
            if(enter(b.home+front(yaw+j*2.39996f)*radius))return true;
    return false;
}
#endif

void Game::musterWatch() {
    relief.musterAt=limit+1;
#ifdef DC_FULL_DISTRICTS
    // The first visibility check and patrol path are expensive. Give the
    // original watch and the district circuits one opening slot each per
    // tick. Roster order keeps partners consecutive without consuming RNG.
    int nextPost=time, nextCircuit=time;
    for (int id=clients;id<firstVisitor;id++) {
        auto &b=bots[id];
        if (!b.dutyAt) continue;
        if (relief.opening[id]) {
            if (time>=militiaStart && time>=b.dutyAt) {
                int &next=id<patrolStart ? nextPost : nextCircuit;
                const int slot=next++;
                // A deferred guard stays off the map. Test occupants, every
                // player and current shutters only on the actual arrival tick.
                if (slot>time) b.dutyAt=slot;
                else if (musterEntry(*this,id)) {
                    auto &v=a[id];
                    v.hp=65;
                    // The lead guard takes a look along the loading bay
                    // before setting off. Partners can walk on. Hearing a
                    // disturbance or spotting a threat interrupts the stop.
                    if (!b.joining && b.post>=originalPosts) {
                        const bool lead=id==patrolStart || bots[id-1].post!=b.post;
                        if (lead) {
                            b.dwell=time+61+int(decision(raidSeed,id,229)%139);
                            b.goal=b.home;
                        }
                    }
                    b.dutyAt=0;
                    relief.opening.reset(id);
                } else b.dutyAt=time+2*60;
            }
        } else if (time>=b.dutyAt) {
            // An empty doorway on a nearby side street is a plausible way
            // in. The roster, destination and candidate order are fixed.
            // An observer can veto an entry, never cause an arrival.
            const unsigned roll=decision(raidSeed,id,83);
            if (walkIn(*this,id,roll))++relief.arrived;
            if (b.dutyAt) b.dutyAt=time+(7+int(roll%5))*60;
        }
        if (b.dutyAt) relief.musterAt=std::min(relief.musterAt,b.dutyAt);
    }
#endif
}

void Game::relieveWatch() {
#ifdef DC_FULL_DISTRICTS
    const bool waveDue=time>=relief.waveAt;
    const bool checkDue=time>=relief.checkAt;
    if (!waveDue && !checkDue) return;
    // Sustain pressure across the full 20-minute raid (up to 18:30): up to 10
    // reinforcement patrols and 24 militia total, strictly unseen and delayed
    // after local casualties so clearing a post still buys time to loot.
    if (relief.patrols>=10 || relief.sent>=24 || time>=limit-90*60) {
        relief.checkAt=relief.waveAt=limit+1;
        return;
    }
    const unsigned roll=decision(raidSeed,relief.patrols+relief.waves*7,77);
    if (checkDue) relief.checkAt=time+(14+int(roll%7))*60;
    if (waveDue) {
        relief.waveAt=time+(94+int((roll>>5)%39))*60;
        ++relief.waves;
    }
    array<WatchPost,watchPosts> posts{};
    array<Vec,watchPosts> postStation{};
    array<Vec,watchPosts> postHome{};
    array<Vec,watchPosts> postPatrol{},postVia{};
    array<bool,watchPosts> postKnown{};
    vector<int> fallenSlots;
    int remaining=0;
    for (int id=clients;id<firstVisitor;++id) {
        const auto &b=bots[id];
        if (a[id].faction!=1 || b.dutyAt || b.post<0 || b.post>=watchPosts) continue;
        auto &post=posts[b.post];
        if (!postKnown[b.post]) {
            postStation[b.post]=b.station;
            postHome[b.post]=b.home;
            postPatrol[b.post]=b.patrol;
            postVia[b.post]=b.via;
            postKnown[b.post]=true;
        }
        if (a[id].hp>0) {
            ++post.alive;
            ++remaining;
        } else if(!relief.replacementAt[id] && time-relief.lastLoss[b.post]>=60*60) {
            if (post.fallen<2) post.slots[post.fallen++]=id;
            fallenSlots.push_back(id);
        }
    }
    if (fallenSlots.empty()) return;
    const auto &plan=activity::plan(bits.district);
    const int target=plan.guards(raidSeed);
    if (!waveDue && remaining*5>target*4) return;
    if (remaining>=target) return;

    // Pick a vacant or depleted post that has completed its 75-95 s quiet
    // window since the last casualty so cleared areas are never refilled mid-loot.
    const auto &d=world(bits);
    const auto &layout=trial::layout(bits.district);
    int best=-1;
    float bestScore=-1e9f;
    auto strength=[&](int i) {
        // Quiet crossings can take a relief patrol. Otherwise retain
        // each post's actual opening draw even after the squad is gone.
        return std::max(1,int(relief.staffing[i]));
    };
    for (int i=0;i<originalPosts+int(plan.beats.size());++i) {
        const auto &post=posts[i];
        const int cap=strength(i);
        if (post.alive>=cap) continue;
        if (relief.lastLoss[i]) {
            const int delay=75+int(decision(raidSeed,i,48)%21);
            if (time-relief.lastLoss[i]<delay*60) continue;
        }
        float score=(post.alive==0 ? 40.f : 12.f);
        if (i==conditions.surge || i<4) score+=14.f;
        else if (i>=fixedPosts) score+=8.f;
        if (!relief.served[i]) score+=10.f;
        score+=float(decision(roll,i,relief.patrols)%19);
        if (score>bestScore) {bestScore=score;best=i;}
    }
    if (best<0) return;

    const auto occupied=std::count_if(a.begin(),a.end(),[](const Actor &v){return v.hp>0;});
    const int free=int(lootCeiling())-int(loot.size())-int(occupied);
    const int desired=std::min({free,int(fallenSlots.size()),24-relief.sent,
                                strength(best)-posts[best].alive,target-remaining,3});
    if (desired<=0) return;

    // Resolve target station & patrol beat even for a crossing that started quiet.
    Vec station=postStation[best],destHome=postHome[best],destPatrol=postPatrol[best],destVia=postVia[best];
    if (!postKnown[best]) {
        // Even the last member of a circuit can be recycled for another
        // vacancy. Reconstruct the route from the correct district table.
        if (best>=originalPosts) {
            const auto &beat=plan.beats[best-originalPosts];
            station=destHome=beat.a;
            destPatrol=beat.b;
            destVia=beat.c;
        } else if (best>=4) {
            const auto &beat=layout.watches[best-4];
            station=best>=fixedPosts ? (beat.a+beat.b)*.5f : beat.a;
            destHome=beat.a;
            destPatrol=beat.b;
        } else {
            station=destHome=destPatrol=d.rooms[best];
        }
    }
    if (blocked(destHome,bits,.54f)) {
        for (int k=0;k<24;++k) {
            Vec alt=station+front(k*2.39996f)*(1.5f+(k%6)*1.2f);
            if (!blocked(alt,bits,.54f)) {destHome=alt;break;}
        }
    }

    // Prefer slots originally belonging to this post, then recycle any fallen slot.
    vector<int> chosen;
    for (int i=0;i<posts[best].fallen && int(chosen.size())<desired;++i)
        chosen.push_back(posts[best].slots[i]);
    for (int id:fallenSlots) {
        if (int(chosen.size())>=desired) break;
        if (std::find(chosen.begin(),chosen.end(),id)==chosen.end())
            chosen.push_back(id);
    }

    // Enter from an unseen nearby street doorway or map edge (never <40 m or
    // visible to any living player).
    vector<std::pair<float,Vec>> options;
    for (int i=0;i<int(layout.thresholds.size());++i) {
        const auto &door=layout.thresholds[i];
        if (door.gate>=0) continue;
        const Vec at=door.at+door.out*1.15f;
        const float gap=dist(at,station);
        if (gap<38 || gap>140) continue;
        options.emplace_back(gap+float(decision(roll,i,best+19)%40),at);
    }
    for (int i=0;i<int(d.spawns.size());++i) {
        const Vec edge=d.spawns[i];
        if (dist(edge,station)<30) continue;
        options.emplace_back(130+dist(edge,station)+float(decision(roll,i,best)%24),edge);
    }
    std::stable_sort(options.begin(),options.end(),[](auto &x,auto &y){return x.first<y.first;});

    array<Arrival,3> group{};
    int size=0, tried=0;
    for (const auto &opt:options) {
        const Vec entry=opt.second;
        if (nestDistance(entry)<18 || !unseenEntry(entry)) continue;
        bool overlap=false;
        for (int k=0;k<size;++k) if (dist(group[k].entry,entry)<3.2f) overlap=true;
        if (overlap) continue;
        Arrival member;
        member.slot=chosen[size];
        member.entry=entry;
        Vec target=bots[member.slot].post==best ? bots[member.slot].home : destHome;
        if (dutyRoute(member.entry,target,member.route,true) && !member.route.empty()) {
            // Reassign recycled slot cleanly to the target post if borrowed.
            if (bots[member.slot].post!=best) {
                bots[member.slot].post=best;
                bots[member.slot].station=station;
                bots[member.slot].home=destHome;
                bots[member.slot].patrol=destPatrol;
                bots[member.slot].via=destVia;
                bots[member.slot].sentry=false;
            }
            group[size++]=std::move(member);
            if (size>=int(chosen.size())) break;
        }
        if (++tried>=12) break;
    }
    if (!size) return;
    for (int i=0;i<size;++i) assign(*this,group[i],decision(roll,group[i].slot,best));
    ++relief.patrols;
    relief.sent+=size;
    relief.served.set(best);
    relief.lastLoss[best]=0;
    relief.checkAt=time+(65+int((roll>>8)%26))*60;
#else
    if (time<relief.checkAt) return;
    // Two possible relief patrols per raid, three people in
    // all. No late arrivals in the last minute and a half.
    if (relief.patrols>=2 || relief.sent>=3 || time>=limit-90*60) {
        relief.checkAt=limit+1;
        return;
    }
    const unsigned roll=decision(raidSeed,relief.patrols,77);
    relief.checkAt=time+(9+int(roll%6))*60;
    if (relief.musterAt<=limit) return;
    array<WatchPost,watchPosts> posts{};
    int remaining=0;
    for (int id=clients;id<firstScav;id++) {
        const auto &b=bots[id];
        if (a[id].faction!=1 || b.dutyAt || b.post<0 || b.post>=int(posts.size())) continue;
        auto &post=posts[b.post];
        if (a[id].hp>0) {++post.alive;++remaining;}
        else if (!relief.replacementAt[id] && post.fallen<2) post.slots[post.fallen++]=id;
    }
    if (remaining>militia-2) return;
    int best=-1;
    for (int i=0;i<int(posts.size());++i) {
        const auto &post=posts[i];
        if (!post.fallen || relief.served[i] || !relief.lastLoss[i]) continue;
        if (post.alive>0 && (remaining>militia/2 || post.alive>1)) continue;
        // The last casualty restarts the quiet period. Do not chase a
        // player, refill a post mid-fight or send two patrols to one site.
        const int delay=70+int(decision(raidSeed,i,48)%26);
        if (time-relief.lastLoss[i]<delay*60) continue;
        if (best<0 || post.alive<posts[best].alive ||
            (post.alive==posts[best].alive && relief.lastLoss[i]<relief.lastLoss[best])) best=i;
    }
    if (best<0) return;
    const auto occupied=std::count_if(a.begin(),a.end(),[](const Actor &v){return v.hp>0;});
    const int free=int(lootCeiling())-int(loot.size())-int(occupied);
    const int desired=std::min({free,posts[best].fallen,3-relief.sent,remaining<=militia*3/5 ? 2 : 1});
    if (desired<=0) return;

    const auto &d=world(bits);
    const Vec station=bots[posts[best].slots[0]].station;
    // Prefer the nearest approach, with a little variation. Enter along
    // an existing trail and reserve a clear way to the post before arrival.
    vector<int> order(d.spawns.size());
    for (int i=0;i<int(order.size());++i) order[i]=i;
    auto cost=[&](int i) {return dist(d.spawns[i],station)+float(decision(roll,i,best)%18);};
    std::sort(order.begin(),order.end(),[&](int l,int r){return cost(l)<cost(r);});
    for (int index:order) {
        const Vec edge=d.spawns[index];
        if (nestDistance(edge)<21 || dist(edge,station)<30 || !unseenEntry(edge)) continue;
        Vec along=d.approaches[index]-edge;
        along=along*(2.8f/std::max(.1f,along.len()));
        array<Arrival,2> group{};
        int size=0;
        for (int i=0;i<posts[best].fallen && size<desired;i++) {
            auto &member=group[size];
            member.slot=posts[best].slots[i];
            member.entry=size ? edge+along : edge;
            if (size && !unseenEntry(member.entry)) break;
            if (dutyRoute(member.entry,bots[member.slot].home,member.route,true)) ++size;
        }
        if (!size) continue;
        for (int i=0;i<size;i++) assign(*this,group[i],decision(roll,group[i].slot,best));
        ++relief.patrols;
        relief.sent+=size;
        relief.served.set(best);
        relief.checkAt=time+(103+int((roll>>8)%33))*60;
        return;
    }
#endif
}

void Game::relieveHorrors() {
#ifdef DC_FULL_DISTRICTS
    if (time<relief.horrorAt) return;
    if (time>=limit-90*60) {
        relief.horrorAt=limit+1;
        return;
    }
    const unsigned roll=decision(raidSeed,relief.horrorsSent+time/3600,91);
    relief.horrorAt=time+(94+int(roll%39))*60;

    const auto &layout=trial::layout(bits.district);
    const auto occupied=std::count_if(a.begin(),a.end(),[](const Actor &v){return v.hp>0;});
    int free=int(lootCeiling())-int(loot.size())-int(occupied);
    if (free<=0) return;

    // 1. Replenish Hollows into vacant nests from unseen cover (never <45 m or
    // in sight of any player) so the horror threat never dries up mid-to-late raid.
    int livingHollows=0;
    vector<int> deadHollows;
    for (int id=clients;id<particleSlot;++id) {
        if (a[id].faction!=2) continue;
        if (a[id].hp>0) ++livingHollows;
        else if(!relief.replacementAt[id])deadHollows.push_back(id);
    }
    const int population=activity::plan(bits.district).hollows();
    const int target=livingHollows*4<=population*3 ? 4 : 2;
    const int desired=std::min({free,int(deadHollows.size()),population-relief.horrorsSent,target});
    if (desired>0 && livingHollows<population+2) {
        // Favour genuinely empty blocks, then break ties by raid seed.
        const auto sites=nestSites(bits.district);
        vector<std::pair<float,int>> nests;
        for (int i=0;i<int(sites.size());++i) {
            const Vec pt=sites[i];
            float nearestBeast=999.f;
            for (int j=clients;j<firstVisitor;++j)
                if (a[j].hp>0 && a[j].faction==2)
                    nearestBeast=std::min(nearestBeast,dist(pt,a[j].pos));
            float score=std::min(76.f,nearestBeast)+float(decision(roll,i,relief.horrorsSent)%23);
            nests.emplace_back(score,i);
        }
        std::stable_sort(nests.begin(),nests.end(),[](auto &x,auto &y){return x.first>y.first;});
        int spawned=0;
        for (const auto &entry:nests) {
            if (spawned>=desired) break;
            const Vec nest=sites[entry.second];
            const int id=deadHollows[spawned];
            const float phase=float(decision(roll,id,entry.second)%360)*(pi/180.f);
            if (nestArrival(*this,id,nest,phase)) {
                ++spawned;
                ++relief.horrorsSent;
                --free;
            }
        }
    }

    // 2. Between 10:00 and 16:30, if a resident Throughborn Visitor was killed,
    // allow one fresh unseen Visitor to stalk into a distant unoccupied haunt.
    if (free>0 && !relief.visitorLate && time>=600*60 && time<=990*60) {
        int deadSlot=-1;
        unsigned aliveKinds=0;
        for (int i=0;i<residents;++i) {
            const int id=firstVisitor+i;
            if (a[id].hp>0 && a[id].named()) aliveKinds|=1u<<int(a[id].visitor());
            else if (relief.replacementAt[id])aliveKinds|=1u<<int(a[id].visitor());
            else if (deadSlot<0) deadSlot=id;
        }
        if (deadSlot>=0) {
            static constexpr Visitor pool[]={
                Visitor::Listener,Visitor::Hart,Visitor::Porter,Visitor::Bell,
                Visitor::Moth,Visitor::Collector,Visitor::Negative,Visitor::Kiln
            };
            Visitor kind=Visitor::None;
            for (int t=0;t<8;++t) {
                Visitor cand=pool[(roll+unsigned(t))&7];
                if (!(aliveKinds&(1u<<int(cand)))) {kind=cand;break;}
            }
            if (kind!=Visitor::None) {
                for (size_t i=0;i<layout.visits.size();++i) {
                    Vec haunt=layout.visits[(roll+i)%layout.visits.size()];
                    if(kind==Visitor::Moth)haunt=mothRoost(haunt,roll+i);
                    bool farEnough=true;
                    for (int pId=0;pId<clients;++pId)
                        if (a[pId].hp>0 && dist(a[pId].pos,haunt)<55.f) farEnough=false;
                    if (!farEnough || !unseenEntry(haunt)) continue;
                    if (kind==Visitor::Porter && free<=carriedBags)continue;
                    if (placeVisitor(deadSlot,kind,haunt,-1,true)) {
                        relief.visitorLate=1;
                        break;
                    }
                }
            }
        }
    }
#endif
}

bool Game::joinPost(int id) {
    auto &v=a[id];
    auto &b=bots[id];
    if (dist(v.pos,b.home)<1.45f && dist(v.pos,b.station)<19 && clear(v.pos,b.home,bits)) {
        b.joining=false;
        b.approach.clear();
        b.goal=b.home;
        b.dwell=b.until=0;
        return false;
    }
    v.speed=0;
    if (time<b.retryPath) return true;
    if (b.approach.empty() && !postRoute(id,b.home,true)) {
        // A door may have closed or a confrontation may have taken the
        // patrol off its route. Regroup outside instead of phasing through.
        if (dist(v.pos,b.station)<17.f) {
            b.joining=false;
            b.sentry=true;
            b.home=b.goal=v.pos;
            return false;
        }
        b.retryPath=time+6*60;
        orders::face(v,b.station,2.6f);
        return true;
    }
    return followPost(id,b.home);
}
} // namespace dc
