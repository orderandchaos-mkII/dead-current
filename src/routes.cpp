#include "game.hpp"
#include "navigation.hpp"
#include "rooms.hpp"
#ifdef DC_FULL_DISTRICTS
#include "district-activity.hpp"
#endif

namespace dc {
int cacheWeight(Item k) {
    if(!isItem(k) || raidOnly(k) || k==Credits || scrap(k))return 0;
    // Relative weight per draw. The three unique mission pickups only count
    // at their named source and aren't another copy of a quest in a dead drop.
    switch (k) {
    case Recording: case Sample: case BlackBox: return 0;
    case Pearl: case NerveWhorl: return 1;
    case SplitJaw: case GallBladder: case HaloEye: case SumpMucus: return 3;
    case LumenCinder: case VesperLace: case KiteWisp: case Slug: return 12;
    case Dross: case Fray: case Damp: case SaltShot: return 28;
    case Aurora: case Razor: case Needle: case Furnace: return 3;
    case Idol: case Carapace: case NightGlass: return 2;
    case Hauler: case Amber: case Oracle: case Keel: case Breaker:
    case Horizon: case Veil: case Drum: case Cascade: case SpineMag: return 4;
    case Pinpoint: case Flywheel: case Choke: case Gyro: case Laser:
    case Spur: case Walnut: case Rake: case Post: case Cradle: case Strut:
    case Lance: case Stub: case WellMag: case HeelMag: return 10;
    case Shrike: case Morrow: case Toll: return 7;
    case Lumen: case Vesper: case Visor: case Weave: case Survey: return 9;
    case Motor: case Flux: case Hush: case Reservoir: case Echo: case Surge:
    case Glass: case Prism: case Kite: case Coil: case Liner: case QuickMag: return 17;
    case Shell: case Webbing: case Antiserum: case Trauma: case TanglePad:
    case FlareBulb: case Satchel: case Courier: case FogCapsule: return 32;
    case Water: case Ration: case Tape: case Cell: case Bandage: return 81;
    default: return isItem(k) ? 49 : 0;
    }
}
Item Game::cacheRoll() {
    static const int total=[] {
        int sum=0;
        for (int k=0;k<Count;++k) sum+=cacheWeight(Item(k));
        return sum;
    }();
    int ticket=std::uniform_int_distribution<int>(0,total-1)(rng);
    for (int k=0;k<Count;k++)
        if ((ticket-=cacheWeight(Item(k)))<0) return Item(k);
    return Water;
}
void Game::placePatrols() {
    const auto &d=world(bits);
    // Keep a recognisable garrison at each flag. One of the two high-value
    // locations has the extra shift on duty. The rest are small watches.
    array<Vec,watchPosts> posts{mapSize::full ? Vec(d.doors[0]) : bits.district ? Vec{0,32} : Vec{-10,30},d.rooms[1],d.doors[4],d.rooms[3]};
    array<Vec,watchPosts> look{d.doors[0],d.doors[3],passages(bits)[bits.district?2:1],d.doors[7]};
#ifdef DC_FULL_DISTRICTS
    const auto &beats=trial::layout(bits.district).watches;
    for(int i=4;i<originalPosts;i++) {
        posts[i]=beats[i-4].a;
        look[i]=beats[i-4].b;
    }
#endif
    array<int,watchPosts> count{},later{};
    int remaining=firstShift;
    if constexpr (mapSize::full) {
        // The marked delivery has a heavy watch. Its opposite number can
        // be a skeleton crew or a second full squad. Give the receiving
        // gate its own draw and divide the remaining roster among the
        // quieter compounds. Even the busiest roll fits the first shift.
        for (int i=0;i<fixedPosts;++i) count[i]=1;
        const int secondary=conditions.surge==1 ? 3 : 1;
        const int receiving=bits.district==mapSize::blackpine ? 10 : 12;
        count[conditions.surge]=4+int(rng()%3);
        count[secondary]=2+int(rng()%5);
        count[receiving]=2+int(rng()%3);
        // Man 4 of the 6 crossing / arterial patrols; 2 stay quiet at raid start.
        array<int,inspections> order{};
        for (int i=0;i<inspections;++i) order[i]=fixedPosts+i;
        for (int i=inspections-1;i>0;--i) std::swap(order[i],order[rng()%(i+1)]);
        for (int i=0;i<4 && i<inspections;++i) count[order[i]]=1;
        int used=0;
        for (int n:count) used+=n;
        remaining=std::max(0,firstShift-used);
        while (remaining>0) {
            int site=int(rng()%fixedPosts);
            if (site==conditions.surge || site==secondary || site==receiving) continue;
            if (count[site]<3) {++count[site];--remaining;}
        }
        // Stagger the 4 early-to-mid reserve slots across quiet crossings and
        // lighter compounds; ongoing 20-minute waves take over in relieveWatch().
        for (int n=0;n<secondShift;++n) {
            int site=n<2 && inspections>=6 ? order[4+n] : int(rng()%fixedPosts);
            int tries=0;
            while ((site==conditions.surge || site==secondary || site==receiving || count[site]>=3 || later[site]) && tries++<watchPosts)
                site=(site+1)%fixedPosts;
            later[site]=(65+110*n+int(rng()%26))*60;
            relief.musterAt=std::min(relief.musterAt,later[site]);
        }
    } else {
        count.fill(1);
        count[conditions.surge]=3+int(rng()%3);
        remaining-=count[conditions.surge]+watchPosts-1;
        while (remaining>0) {
            int site=rng()%fixedPosts;
            if (count[site]<3) {++count[site];--remaining;}
        }
        // Allocate the watch sheet at raid start. Never use player movement
        // or the number of kills as a trigger for the second shift.
        for(int n=0;n<secondShift;n++) {
            int site=rng()%fixedPosts;
            while(count[site]>=3 || later[site]) site=(site+1)%fixedPosts;
            later[site]=(35+55*n+int(rng()%21))*60;
            relief.musterAt=std::min(relief.musterAt,later[site]);
        }
    }
    auto safe=[&](int id,Vec point,float spacing,float beastGap){
        if (blocked(point,bits,.57f)) return false;
        for (Vec start:d.spawns) if (dist(point,start)<(mapSize::full ? 46.f : 23.f)) return false;
        for (int j=clients;j<actors;j++) {
            if ((mapSize::full && !a[j].faction) || j==id || (a[j].faction==1 && bots[j].post<0)) continue;
            if (dist(point,a[j].pos)<(j>=firstScav ? 24.1f : a[j].faction==2 ? beastGap : spacing)) return false;
        }
        for(auto &door:d.doors) if (inside(point,door.shape(),.75f)) return false;
        return true;
    };
    int id=clients;
    for (int site=0;site<watchPosts;site++) for (int member=0;member<count[site]+(later[site]>0);member++) {
        while (id<firstScav && a[id].faction!=1) ++id;
        if (id>=firstScav) return;
        auto &v=a[id];
        auto &b=bots[id];
        b.station=posts[site];
        const bool street=site>=4;
        b.sentry=member==0 && (!street || count[site]>(mapSize::full ? 2 : 1));
        if (member==count[site]) {
            b.dutyAt=later[site];
            v.hp=0;
        }
        // One scoped sentry at the heavy post, one at a rotating second post.
        const bool scope=b.sentry && (site==conditions.surge ||
            site==int((conditions.surge+1+raidSeed%3)%4));
        // A rotation within each post keeps the watch's original patrol
        // stream intact. Rifles cover long approaches, compact arms patrol.
        const unsigned order=(unsigned(id)*13+raidSeed)%12;
        b.issued.frame=scope ? (order<3 ? Keel : Lumen) :
                         order<2 ? Shrike : order==2 ? Morrow : order%2 ? Lumen : Vesper;
        if (scope) {
            b.issued.parts[0]=Prism;
            v.look|=1;
        }
        b.cd=0;
#ifdef DC_FULL_DISTRICTS
        if(site>=fixedPosts) {
            // Both ends are authored on the same walkable stretch. Vary
            // the starting end and how far along the verge they turn back.
            Vec start=posts[site],end=look[site];
            if(rng()&1)std::swap(start,end);
            Vec span=end-start;
            b.station=(posts[site]+look[site])*.5f;
            b.sentry=false;
            v.pos=b.home=start+span*(.14f*roll());
            b.goal=b.patrol=end-span*(.10f*roll());
            b.watchYaw=v.yaw=std::atan2(b.goal.x-v.pos.x,v.pos.z-b.goal.z);
            b.post=site;
            b.wornLoss={uint8_t(30+rng()%41),uint8_t(policeVest(v)==None ? 0 : 31+rng()%43)};
            ++id;
            continue;
        }
#endif
        float best=-1e9f;
        Vec shortBeat{};
        // Pick the best of several valid clear stretches. In full districts
        // keep the outer watch outdoors so closed shutters don't hide the
        // garrison, reserving interior spots for extra stronghold members.
        const bool major=site==1 || site==3;
        Vec prefer=major && member==1 ? Vec(d.doors[2*site]) :
                   major && member==2 ? look[site] : posts[site];
        float phase=roll()*pi*2;
        const float beastGap=street ? (mapSize::full ? 16.f : 18.f) : 11.1f;
        for (int trial=0;trial<400;++trial) {
            if ((trial==42 || trial==140) && best>-1e8f) break;
            float r=trial<42 ? 2+roll()*5 : trial<140 ? 2+roll()*10 : 2+roll()*15;
            Vec p=prefer+front(phase+2.39996f*trial)*r;
            if (dist(p,posts[site])>18 || !safe(id,p,trial<140?4.f:2.7f,beastGap)) continue;
            Vec view=(b.sentry || street) ? look[site] : prefer;
            float score=(clear(p,view,bits)?5.f:0.f)-.26f*dist(p,prefer)+roll()*2.4f;
            if constexpr (mapSize::full) {
                if (street && room(p,bits)<0) score+=4;
                if (major && member<3 && room(p,bits)==-1) score+=5;
                if (major && member>=3 && room(p,bits)==site) score+=3;
            } else {
                if (street && room(p,bits)<0) score+=3;
                if (member==0 && major && room(p,bits)==site) score+=2;
                if (member==2 && major && room(p,bits)==-1) score+=3;
            }
            if (score>best) {
                // A free patch behind a counter can be too small to leave.
                // A roving guard needs a usable first leg as well as a start.
                if (!b.sentry) {
                    int k=0;
                    for (;k<20;++k) {
                        auto to=p+front(phase+float(k)*2.39996f)*2.58f;
                        if (dist(to,b.station)<17 && safe(id,to,2.2f,beastGap) &&
                            nav::walkable(p,to,bits,.44f)) {shortBeat=to;break;}
                    }
                    if (k==20) continue;
                }
                best=score;
                v.pos=b.home=p;
            }
        }
        b.post=site;
        b.goal=b.patrol=b.home;
        b.watchYaw=v.yaw=std::atan2(look[site].x-v.pos.x,v.pos.z-look[site].z);
        b.dwell=1+int(rng()%90);
        b.wornLoss={uint8_t(30+rng()%41),uint8_t(policeVest(v)==None ? 0 : 31+rng()%43)};
        if (!b.sentry) {
            // In full districts, give roving guards real 18-32 m street/yard
            // patrols (including multi-waypoint routes around corners) instead
            // of pacing a tiny 10 m dot.
            if constexpr (mapSize::full) {
                bool found=false;
                // First try the authored street sightline if far enough and reachable.
                if (street && dist(v.pos,look[site])>=12.f && safe(id,look[site],2.2f,beastGap)) {
                    vector<Vec> route;
                    if (nav::walkable(v.pos,look[site],bits,.44f) ||
                        (nav::path(v.pos,look[site],bits,route) && route.size()<=8)) {
                        b.patrol=b.goal=look[site];
                        b.dwell=0;
                        found=true;
                    }
                }
                for (int trial=0;trial<140 && !found;trial++) {
                    const float len=(trial<60 ? 16.f : trial<100 ? 10.f : 4.f)+roll()*14.f;
                    Vec p=v.pos+front(phase+trial*2.39996f)*len;
                    if (dist(p,b.station)>30.f || !safe(id,p,2.2f,beastGap)) continue;
                    if (room(p,bits)>=0 && trial<90) continue; // keep patrols outdoors
                    if (nav::walkable(v.pos,p,bits,.44f)) {
                        b.patrol=b.goal=p;
                        b.dwell=0;
                        found=true;
                    } else if (trial>=20 && trial<70 && dist(v.pos,p)>=15.f) {
                        vector<Vec> route;
                        if (nav::path(v.pos,p,bits,route) && route.size()<=7) {
                            b.patrol=b.goal=p;
                            b.dwell=0;
                            found=true;
                        }
                    }
                }
            } else {
                for (int trial=0;trial<160;trial++) {
                    Vec p=v.pos+front(phase+trial*2.39996f)*((street && trial<60 ? 10.f : trial<80?4.5f:2.5f)+roll()*4.5f);
                    if (dist(p,b.station)>17 || !safe(id,p,2.2f,beastGap) || !nav::walkable(v.pos,p,bits,.44f)) continue;
                    b.patrol=b.goal=p;
                    b.dwell=0;
                    break;
                }
            }
            if (dist(b.patrol,b.home)<.1f) b.patrol=b.goal=shortBeat;
        }
        ++id;
    }
}
#ifdef DC_FULL_DISTRICTS
void Game::placeDistrictTraffic() {
    const auto &d=trial::layout(bits.district);
    const auto &plan=activity::plan(bits.district);
    // Independent roll stream. Adding a route never changes the base
    // garrison, named visitors or the items in another district's lockers.
    std::mt19937 draw(raidSeed^0x728f90adu^(bits.district*6781u));
    auto angle=[&] {return float(draw()%360)*(pi/180.f);};
    auto safe=[&](Vec p,bool beast,float separation) {
        if (!inDistrict(p,-2,bits.district) || acoustic::roomAt(p,bits)>=0) return false;
        for (Vec start:d.spawns) if (dist(start,p)<(beast?45.f:patrolClearance)) return false;
        for (int j=clients;j<actors;++j) {
            if (!a[j].faction) continue;
            const float gap=j>=firstScav ? 24.1f :
                (beast!=(a[j].faction==2)) ? 12.5f : separation;
            if (dist(a[j].pos,p)<gap) return false;
        }
        return true;
    };

    int id=patrolStart;
    for (int i=0;i<int(plan.beats.size());++i) {
        const auto &route=plan.beats[i];
        // Most rounds start at the goods entrance. Others are already
        // walking the block, in either direction. The roll is independent
        // of which of the shared entry points have been occupied.
        const auto phase=draw()%6;
        int start=phase<4 ? 0 : int(phase)-3,step=1+int(draw()%2);
        // A delivery sometimes draws the escort to a different entrance.
        if (draw()%3==0) for (int k=0;k<3;++k) {
            int stop=(start+k)%3;
            if (plan.exposure(route.point(stop),conditions.surge).risk==2) {start=stop;break;}
        }
        const int strength=route.strength(raidSeed,i);
        for (int member=0;member<strength && id<roamingStart;++member,++id) {
            const float phase=angle();
            // Squad members prefer the same leg. A blocked doorway, rival
            // crew or nearby nest can move the start around the circuit.
            for (int n=0;n<360;++n) {
                const int k=(start+n/120)%3;
                const Vec anchor=route.point(k);
                Vec p=anchor+front(phase+n*2.39996f)*(1.35f*std::sqrt(float(n%120)));
                if (!safe(p,false,n%120<55?4.f:2.8f) || blocked(p,bits,.57f) ||
                    !nav::walkable(p,anchor,bits,.46f)) continue;
                auto &v=a[id];
                auto &b=bots[id];
                start=k;
                v.pos=b.home=p;
                v.hp=65;
                v.faction=1;
                v.look=uint8_t(((id-clients)%3)<<4);
                b.post=originalPosts+i;
                b.station=anchor;
                b.goal=b.patrol=route.point((k+step)%3);
                b.via=route.point((k+2*step)%3);
                b.watchYaw=v.yaw=std::atan2(b.goal.x-p.x,p.z-b.goal.z);
                const unsigned kit=draw()%12;
                b.issued.frame=kit<2 ? Shrike : kit==2 ? Morrow : kit%2 ? Lumen : Vesper;
                b.wornLoss={uint8_t(30+draw()%41),uint8_t(policeVest(v)==None ? 0 : 31+draw()%43)};
                break;
            }
        }
    }
    const int season=int(draw()%4);
    for (int i=0;i<int(plan.nests.size());++i) {
        const int slot=roamingStart+i;
        const int kind=(i+season)%4;
        Actor beast{};
        beast.look=uint8_t(kind<<4);
        beast.faction=2;
        const auto hull=nav::body(beast);
        const float phase=angle();
        for (int n=0;n<320;++n) {
            const Vec p=plan.nests[i]+front(phase+n*2.39996f)*(1.28f*std::sqrt(float(n)));
            if (!safe(p,true,n<140?16.f:9.f) || !nav::roamingStart(p,bits,hull)) continue;
            beast.pos=bots[slot].home=bots[slot].goal=p;
            beast.hp=hollowHP[kind];
            beast.yaw=angle();
            bots[slot].cd=.25f;
            a[slot]=beast;
            break;
        }
    }
}
#endif

bool Game::canSwitch(int id,int k) const {
    if (id<0 || id>=clients || a[id].hp<=0 || a[id].deck>1.2f || k<0 || k>=2) return false;
    const auto &p=cabinets[bits.district][k];
    Vec offset=a[id].pos-p.centre;
    if (offset.len()>2.3f || offset.x*p.facing.x+offset.z*p.facing.z<.38f) return false;
    return clear(a[id].pos,p.centre+p.facing*.43f,bits);
}
bool Game::operate(int id,Action op,int k) {
    auto &r=conditions;
    if (op==Action::Call) {
        if (k<0 || k>=4 || !(bonuses()&(1<<k)) || (p[id].exits&(1<<k)) ||
            !world(bits).exits[k].contains(a[id].pos)) return fail(Problem::OutOfReach);
        p[id].calling=1<<k;
        emit(Sound::Note,-1,a[id].pos,.96f);
        hear(a[id].pos,21,id);
        return true;
    }
    if (op!=Action::Switchboard || !canSwitch(id,k)) return fail(Problem::OutOfReach);
    if (r.serviceUntil>time || (r.breakers&(1<<k))) return fail(Problem::AlreadyFull);
    const auto &station=cabinets[bits.district][k];
    auto point=station.approach();
    for(int i=firstVisitor;i<firstScav;i++)if(a[i].hp>0 && a[i].visitor()==Visitor::Moth)
        provoke(i,id,point);
    if (!r.breakers && k!=r.first) {
        // The lamps repeat one beat and two beats. Reversing them trips the
        // circuit with a conspicuous warning but never removes a normal exit.
        emit(Sound::Alarm,-1,point,1.19f);
        hear(point,31,id);
        return true;
    }
    r.breakers|=1<<k;
    emit(Sound::Note,-1,point,.85f);
    hear(point,13,id);
    if (r.breakers==3) {
        r.serviceUntil=time+90*60;
        Vec exit=world(bits).exits[serviceExit(bits)];
        emit(Sound::Alarm,-1,exit,1.1f);
        hear(exit,36,-1);
    }
    return true;
}
void Game::routes() {
    auto &r=conditions;
    if (r.serviceUntil && time>=r.serviceUntil) {
        r.serviceUntil=0;
        r.breakers=0;
        emit(Sound::Clink,-1,world(bits).exits[serviceExit(bits)],.96f);
    }
    if (r.sounded && time-r.sounded<960) return;
    Vec crossing=passages(bits)[r.watch];
    for (int i=0;i<actors;i++) {
        if (i>=clients && i<firstScav) continue;
        const auto &player=a[i];
        if (player.hp<=0 || dist(player.pos,crossing)>3.2f || !clear(crossing,player.pos,bits)) continue;
        // An intact light over the opening and a quiet relay click betray the
        // live post. Slow, low crossings don't wake the entire neighbourhood.
        if (player.pose!=0 && player.speed<2.3f && !(player.look&8)) continue;
        r.sounded=time;
        emit(Sound::Alarm,-1,crossing,1.19f);
        hear(crossing,42,-1);
        break;
    }
}
} // namespace dc
