#pragma once
#include "gear.hpp"

namespace dc {
struct Command;
struct Loot;
enum class Pool : uint8_t;
namespace facility {
struct Cost {Item item=None; uint8_t units=0,recovered=0;};
struct Level {Station at=Stations; uint8_t tier=0;};
struct Plan {
    Station station;
    int tier;
    Item out; // None is construction. None in a cost with units means an organ of choice.
    int count,minutes,power;
    Cost input[9]{};
    Item tool[3]{None,None,None};
    int job=-1;
    int restore=0,ceiling=0;
    const char *label="",*detail="";
    Level before[5]{};
    int fee=0,search=0;
    bool build() const {return out==None;}
    bool organic() const {return input[0].item==None && input[0].units;}
    int line() const {return out==Bandage || organic() ? int(hand) : int(station);}
    const char *name() const {return build()?label:items[out].name;}
};
constexpr int upgrades=26,crafts=66,orders=upgrades+crafts;
extern const Plan plans[orders];
inline constexpr const char *names[]{"Service table","Generator","Cutting table","Medical bench",
                                    "Weapons bench","Mod bench","Armour press","Dry room","Galley"};
inline constexpr Item organs[]{SplitJaw,GallBladder,HaloEye,SumpMucus};
constexpr int toolBit(int k) {return reusableTool(k)?1<<(k-MatSnips):0;}
int loanJob(Item k);
int upgrade(Station station,int tier);
int salvaged(const State &s,Item k);
int available(const Profile &u,Item k);
int physical(const Profile &u,Item k);
int powered(const State &s,uint32_t now);
int repairLoss(const Profile &u,const Plan &plan,int copy);
int repairTarget(const Profile &u,const Plan &plan,int current=-1,int step=0);
int organ(const Profile &u);
uint32_t now();
enum class Block { Clear, Busy, Station, Job, Search, Credit, Supply, Salvage, Tool, Power, Load, Condition };
Block check(const Profile &u,int order,int option,uint32_t now);
const char *reason(Block block);
bool transact(Profile &u,const Command &c,uint32_t now,Problem &problem);
int carried(Item k,const Loadout &gear,const Pockets &packs);
void account(Profile &u,const Loadout &gear,const Pockets &packs,const Manifest &outbound);
void stock(Loot &box,Pool pool,uint32_t seed,int index,int district,int risk);
const char *source(Item k);
}
}
