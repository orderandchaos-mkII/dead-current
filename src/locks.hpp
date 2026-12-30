#pragma once
#include "game.hpp"

#ifdef DC_FULL_DISTRICTS
namespace dc::locks {
// Doors belong to the authored interiors. A clue names a search area. The
// candidates are mixed pools, never a fixed quest container or a respawn.
struct Room {
    Item key;
    int district, interior, cache, job;
    const char *address, *title;
    int source;
    const char *area;
    array<int,6> search; // Unused slots are zero. Neither district uses site 0 here.
};
inline constexpr Room plans[]{
    {RadioKey,mapSize::highcross,36,178,PrivateLine,"C02","Pocket radios and clocks",
     mapSize::blackpine,"H09-10 Duty officer and repeater", {53,54,369,56}},
    {LabKey,mapSize::highcross,78,335,Darkroom,"E13","Photo lab",
     mapSize::blackpine,"F02 Lens grinding",{285,286,287,288}},
    {PayKey,mapSize::highcross,38,189,-1,"C04","Licence payments",
     mapSize::highcross,"C03-05 Civic offices",{4,186,187,193}},
    {RescueKey,mapSize::blackpine,65,316,Rescue,"G03","Quarry rescue",
     mapSize::highcross,"B13 Medical stores",{30,31,32,33,160,161}},
    {TestKey,mapSize::blackpine,60,299,Vale4,"F05","Test records",
     mapSize::highcross,"E04 Optician and darkroom",{306,307,308,309}},
    {GuardKey,mapSize::blackpine,59,30,-1,"F04","Plant security",
     mapSize::blackpine,"H01-02 Barracks",{46,341,342,47,48,49}}
};
static_assert(std::size(plans)==2*WorldState::locks);
constexpr int circuit(const Room &r) {return (r.key-RadioKey)%WorldState::locks;}
inline const Room *mission(int j) {
    if(j>=0)for(const auto &r:plans)if(r.job==j)return &r;
    return nullptr;
}
inline const Room *forDoor(WorldState bits,int i) {
    if(i<WorldState::gates || i>=int(world(bits).barriers().size()))return nullptr;
    const int k=WorldState::circuit(i);
    for(const auto &r:plans)if(r.district==bits.district && circuit(r)==k)return &r;
    return nullptr;
}
inline bool sealed(WorldState bits,const Room &r) {
    return !(bits.unlatched&(1u<<circuit(r)));
}
// All paths use the same leaves. The 14 standard gate handles and the
// acoustic room indices remain stable for older authored landmarks.
inline void fit(trial::Layout &m,int district) {
    m.shutters=m.doors;
    for(const auto &r:plans)if(r.district==district) {
        const auto &h=m.interiors.at(r.interior);
        for(int i=0;i<h.doors;++i){
            auto &t=m.thresholds.at(h.first+i);
            t.gate=int(m.shutters.size());
            m.shutters.push_back({t.at,-1,std::abs(t.out.x)>.5f,t.width,t.out});
        }
    }
}
bool restricted(Vec at,WorldState bits);
bool carrying(const Game &g,int id,Item key);
bool inReach(const Game &g,int id,int i);
void stock(Game &g,uint32_t seed);
inline bool eligible(const Player &p,int job) {
    const auto *r=mission(job);
    return !r || (p.entryKeys&(1u<<circuit(*r)));
}
}
#else
namespace dc::locks {
inline bool eligible(const Player &,int) {return true;}
inline bool restricted(Vec,WorldState) {return false;}
}
#endif
