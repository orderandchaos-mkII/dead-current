#include "game.hpp"
#include "navigation.hpp"

namespace dc {
int cacheWeight(Item k) {
    if(k>=surfaceItems)return 0;
    // Relative weight per draw. The three unique mission pickups only count
    // at their named source and aren't another copy of a quest in a dead drop.
    switch (k) {
    case Recording: case Sample: case BlackBox: return 0;
    case Pearl: case NerveWhorl: return 1;
    case SplitJaw: case GallBladder: case HaloEye: case SumpMucus: return 3;
    case LumenCinder: case VesperLace: case KiteWisp: return 12;
    case Idol: case Carapace: case NightGlass: return 2;
    case Hauler: case Amber: case Oracle: return 4;
    case Lumen: case Vesper: case Visor: case Weave: case Survey: return 9;
    case Motor: case Flux: case Hush: case Reservoir: case Echo: case Surge:
    case Glass: case Prism: case Kite: case Coil: case Liner: return 17;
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
    const Vec posts[]={mapSize::trial ? Vec(d.doors[0]) : bits.district ? Vec{0,32} : Vec{-10,30},d.rooms[1],d.doors[4],d.rooms[3]};
    const Vec look[]={d.doors[0],d.doors[3],passages(bits)[bits.district?2:1],d.doors[7]};
    array<int,4> count{1,1,1,1};
    int remaining=0;
    for (int id=clients;id<firstScav;id++) remaining+=a[id].faction==1;
    count[conditions.surge]=3+int(rng()%3);
    remaining-=count[conditions.surge]+3;
    while (remaining>0) {
        int site=rng()%count.size();
        if (count[site]<3) {++count[site];--remaining;}
    }
    auto safe=[&](int id,Vec point,float spacing,float beastGap){
        if (blocked(point,bits,.57f)) return false;
        for (Vec start:d.spawns) if (dist(point,start)<23) return false;
        for (int j=clients;j<actors;j++) {
            if (j==id || (a[j].faction==1 && bots[j].post<0)) continue;
            if (dist(point,a[j].pos)<(j>=firstScav ? 24.1f : a[j].faction==2 ? beastGap : spacing)) return false;
        }
        for(auto &door:d.doors) if (inside(point,door.shape(),.75f)) return false;
        return true;
    };
    int id=clients;
    for (int site=0;site<4;site++) for (int member=0;member<count[site];member++) {
        while (id<firstScav && a[id].faction!=1) ++id;
        if (id>=firstScav) return;
        auto &v=a[id];
        auto &b=bots[id];
        b.station=posts[site];
        b.sentry=member==0;
        // One scoped sentry at the heavy post, one at a rotating second post.
        const bool scope=b.sentry && (site==conditions.surge ||
            site==int((conditions.surge+1+raidSeed%3)%4));
        b.issued.frame=scope || ((id+raidSeed)&1) ? Lumen : Vesper;
        if (scope) {
            b.issued.parts[0]=Prism;
            v.look|=1;
        }
        b.cd=0;
        float best=-1e9f;
        // Pick the best of several valid clear stretches. The first guard
        // watches a threshold. The others get different short loops, with
        // at least one on the opposite side of a major building.
        const bool major=site==1 || site==3;
        Vec prefer=major && member==1 ? Vec(d.doors[2*site]) :
                   major && member==2 ? look[site] : posts[site];
        float phase=roll()*pi*2;
        for (int trial=0;trial<400;++trial) {
            if ((trial==42 || trial==140) && best>-1e8f) break;
            float r=trial<42 ? 2+roll()*5 : trial<140 ? 2+roll()*10 : 2+roll()*15;
            Vec p=prefer+front(phase+2.39996f*trial)*r;
            if (dist(p,posts[site])>18 || !safe(id,p,trial<140?4.f:2.7f,11.1f)) continue;
            Vec view=b.sentry ? look[site] : prefer;
            float score=(clear(p,view,bits)?5.f:0.f)-.26f*dist(p,prefer)+roll()*2.4f;
            if (member==0 && major && room(p,bits)==site) score+=2;
            if (member==2 && major && room(p,bits)==-1) score+=3;
            if (score>best) {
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
            for (int trial=0;trial<160;trial++) {
                Vec p=v.pos+front(phase+trial*2.39996f)*((trial<80?4.5f:2.5f)+roll()*4.5f);
                if (dist(p,b.station)>17 || !safe(id,p,2.2f,11.1f) || !nav::walkable(v.pos,p,bits,.44f)) continue;
                b.patrol=b.goal=p;
                b.dwell=0;
                break;
            }
            if (dist(b.patrol,b.home)<.1f) b.sentry=true;
        }
        ++id;
    }
}
bool Game::canSwitch(int id,int k) const {
    if (id<0 || id>=clients || a[id].hp<=0 || k<0 || k>=2) return false;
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
        r.sounded=uint16_t(time);
        emit(Sound::Alarm,-1,crossing,1.19f);
        hear(crossing,42,-1);
        break;
    }
}
} // namespace dc
