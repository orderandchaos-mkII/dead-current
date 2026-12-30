#include "locks.hpp"
#ifdef DC_FULL_DISTRICTS
#include "orders.hpp"

namespace dc::locks {
bool restricted(Vec at,WorldState bits) {
    if(bits.unlatched==7)return false;
    for(const auto &r:plans)
        if(r.district==bits.district && sealed(bits,r) &&
           trial::layout(r.district).interiors[r.interior].contains(at))return true;
    return false;
}
bool carrying(const Game &g,int id,Item key) {
    if(!roomKey(key) || id<0 || id>=clients)return false;
    const auto &gear=g.p[id].gear;
    for(int i=0;i<cellCount;++i)
        if(gear.cells[i]==key && !gear.pending(i))return true;
    return g.carried[id].contains(key);
}
bool inReach(const Game &g,int id,int i) {
    if(id<0 || id>=clients || !forDoor(g.bits,i) || open(g.bits,i))return false;
    const auto &a=g.a[id];
    if(a.hp<=0 || a.deck>1.2f || a.fall.active())return false;
    const auto &door=world(g.bits).barriers()[i];
    const auto delta=door-a.pos, look=front(a.yaw);
    const float distance=delta.len(), side=delta.x*door.normal.x+delta.z*door.normal.z;
    if(distance>2.5f || side>-.23f || look.x*delta.x+look.z*delta.z<.42f*distance)return false;
    // Aim at the outside face of the reader. End the ray just clear of
    // the leaf itself, even on oblique thresholds and sloping ground.
    const auto reader=door+door.normal*.56f;
    return !Ray{a.pos,reader,a.eye(g.bits),elevation(door,g.bits)+1.28f}.loss(g.bits,true);
}
namespace {
void reserves(Game &g,const Room &r,uint32_t seed) {
    auto &b=g.loot[r.cache].bag;
    const unsigned draw=orders::decision(seed,r.key,287);
    auto one=[&](std::initializer_list<Item> parts){
        b.add(*(parts.begin()+draw%parts.size()));
    };
    const bool rare=orders::decision(seed,r.key,288)%100<12;
    switch(r.key) {
        case RadioKey:
            b.add(Circuit);
            one({MatMeter,MatLoom,MatBraid,MatDriver});
            if(rare)b.add(Hush);
            break;
        case LabKey:
            one({MatQuartz,MatOpticKey,MatBlank,MatLamp});
            b.add(rare?NightGlass:Glass);
            break;
        case PayKey:
            b.add(rare?Pearl:Amber);
            b.add(Credits,65+int(draw%136));
            break;
        case RescueKey:
            b.add(Trauma);
            one({MatSterile,MatForceps,MatScale,Stim});
            if(rare)b.add(Antiserum);
            break;
        case TestKey:
            one({MatGauge,MatQuartz,MatOpticKey,MatBlank});
            if(rare)b.add(Horizon);
            break;
        case GuardKey:
            b.add(LumenCinder,9+int(draw%13));
            one({Laser,Pinpoint,Choke,Spur,MatDie});
            if(rare)b.add(Visor);
            break;
        default:break;
    }
}
bool guard(Game &g,const Room &r,unsigned draw) {
    // Only the initial neighbourhood watch can receive the key. The
    // replacement watch draws fresh equipment without a second key roll.
    array<int,actors> eligible{};
    int count=0;
    const auto &sites=world(g.bits).sites;
    for(int i=clients;i<firstVisitor;++i) {
        const auto &b=g.bots[i];
        if(!g.relief.opening[i] || g.a[i].faction!=1 || b.passKey!=None)continue;
        for(const int n:r.search)if(n && dist(b.home,sites[n])<45) {
            eligible[count++]=i;
            break;
        }
    }
    if(!count)return false;
    g.bots[eligible[draw%count]].passKey=r.key;
    return true;
}
}
void stock(Game &g,uint32_t seed) {
    // One decision per key per new raid. Containers, militia and absence
    // are mutually exclusive. No extra rolls on inspection or mission accept.
    for(const auto &r:plans) {
        if(r.district==g.bits.district)reserves(g,r,seed);
        if(r.source!=g.bits.district)continue;
        const unsigned roll=orders::decision(seed,r.key,289)%100;
        if(roll>=(r.job>=0?75u:49u))continue;
        const unsigned draw=orders::decision(seed,r.key,290);
        if(roll<(r.job>=0?9u:27u) && guard(g,r,draw))continue;
        const int count=int(std::count_if(r.search.begin(),r.search.end(),[](int n){return n>0;}));
        for(int i=0;i<count;++i){
            const int n=r.search[(draw%count+i)%count];
            if(g.loot[n].bag.add(r.key))break;
        }
    }
}
}
#endif
