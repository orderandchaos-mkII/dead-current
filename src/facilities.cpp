#include "facilities.hpp"
#include "game.hpp"
#ifndef DC_WEB
#include <ctime>
#else
extern "C" uint32_t dcEpochSeconds();
#endif

namespace dc::facility {
#include "facility-plans.inc"

uint32_t now() {
#ifdef DC_WEB
    return dcEpochSeconds();
#else
    return uint32_t(std::time(nullptr));
#endif
}
int loanJob(Item k) {
    // One reusable loan on the rail for each of these story milestones.
    // A second copy found in the field can run on another line in parallel.
    constexpr int loans[]{Ion1,Vale3,Ion2,Vale2,Vale4,Mara3,Mara2,Vale1,Vale3,Ion3};
    static_assert(std::size(loans)==toolCount);
    return reusableTool(k)?loans[k-MatSnips]:-1;
}
int upgrade(Station at,int tier) {
    for(int i=0;i<upgrades;++i)
        if(plans[i].station==at && plans[i].tier==tier)return i;
    return -1;
}
int State::used() const {
    int cells=0;
    for(int k=MatLoom;k<=MatVice;++k)
        cells+=footprint(Item(k)).area()*((locker[k-MatLoom]+maxStack(k)-1)/maxStack(k));
    return cells;
}
bool State::fresh() const {
    if(power || used() || tiers!=State{}.tiers)return false;
    for(auto &job:batches)if(job.order)return false;
    for(int n:recovered)if(n)return false;
    return true;
}
namespace {
bool unlocked(const State &s,int done,const Plan &p) {
    if(p.job>=0 && !(done&(1<<p.job)))return false;
    if(p.build()) {
        for(auto level:p.before)
            if(level.at!=Stations && level.tier>s.tiers[level.at])return false;
    } else if(s.tiers[p.station]<p.tier)return false;
    return true;
}
int loansInUse(const State &s,uint32_t when) {
    int inUse=0;
    for(auto &job:s.batches)if(job.running(when))
        for(Item tool:plans[job.order-1].tool)inUse|=toolBit(tool)&~job.owned;
    return inUse;
}
bool plain(const Profile &u,Item k,int copy) {
    const auto key=Pockets::storeKey(k,copy);
    if(holdsItems(k)) {
        const auto *grid=u.stored.get(key);
        return !grid || !grid->used();
    }
    const auto kit=u.stored.kitAt(key);
    return !kit.charge && kit.parts==Kit::Sockets{};
}
int allowance(const Profile &u,Item k,uint32_t when) {
    const int job=loanJob(k);
    return job>=0 && (u.done&(1<<job)) && !(loansInUse(u.facilities,when)&toolBit(k));
}
int proof(Item k) {
    for(int i=0;i<int(std::size(salvage));++i)if(salvage[i]==k)return i;
    return -1;
}
}
bool State::valid(int done) const {
    if(!tiers[Dry] || power>capacity() || used()>room())return false;
    for(int i=0;i<Stations;++i) {
        if(tiers[i]>3)return false;
        for(int level=1;level<=tiers[i];++level) {
            const int n=upgrade(Station(i),level);
            if(n>=0 && !unlocked(*this,done,plans[n]))return false;
        }
    }
    for(int i=0;i<lines;++i) {
        const auto &b=batches[i];
        if(!b.order) {
            if(b.due || b.owned || b.loss)return false;
            continue;
        }
        if(b.order>orders || b.due==0)return false;
        const auto &p=plans[b.order-1];
        if(p.line()!=i || !unlocked(*this,done,p) || (p.build() && tiers[i]+1!=p.tier) ||
           (p.power && !tiers[Generator]))return false;
        int mask=0;
        for(Item k:p.tool)if(k!=None) {
            mask|=toolBit(k);
            if(!(b.owned&toolBit(k)) && !(done&(1<<loanJob(k))))return false;
        }
        if(b.owned&~mask)return false;
        if(p.restore ? b.loss<100-p.ceiling || b.loss>100-p.restore : b.loss!=0)return false;
    }
    return true;
}
int powered(const State &s,uint32_t when) {
    int n=0;
    for(auto &job:s.batches)if(job.running(when) && plans[job.order-1].power)++n;
    return n;
}
int salvaged(const State &s,Item k) {
    const int i=proof(k);
    return i<0 ? 0 : s.recovered[i];
}
int carried(Item k,const Loadout &gear,const Pockets &packs) {
    int result=gear.count(k);
    for(const auto &[id,grid]:packs.nodes)
        for(int i=0;i<grid.capacity();++i)if(grid.cells[i]==k)result+=grid.units(i);
    return result;
}
void account(Profile &u,const Loadout &gear,const Pockets &packs,const Manifest &outbound) {
    for(int i=0;i<int(std::size(salvage));++i) {
        auto &n=u.facilities.recovered[i];
        const int gained=carried(salvage[i],gear,packs)-outbound[i];
        n=uint8_t(std::min(255,n+std::max(gained,0)));
    }
}
int physical(const Profile &u,Item k) {
    if(!isItem(k))return 0;
    if(holdsItems(k) || isFrame(k)) {
        int n=0;
        for(int j=0;j<u.stash[k];++j)n+=plain(u,k,j);
        return n;
    }
    return u.stash[k]+(component(k)?u.facilities.locker[k-MatLoom]:0);
}
int available(const Profile &u,Item k) {
    return physical(u,k)+(reusableTool(k)?allowance(u,k,now()):0);
}
int organ(const Profile &u) {
    int choice=0;
    for(int i=0;i<int(std::size(organs));++i)
        if(u.stash[organs[i]]>u.stash[organs[choice]])choice=i;
    return choice;
}
int repairLoss(const Profile &u,const Plan &p,int copy) {
    if(!p.restore || copy<0 || copy>=u.stash[p.out])return -1;
    const int old=u.stored.lossAt(Pockets::storeKey(p.out,copy));
    if(100-old>=p.ceiling)return -1;
    return std::max(100-p.ceiling,old-p.restore);
}
int repairTarget(const Profile &u,const Plan &p,int current,int step) {
    if(!p.restore)return -1;
    int n=u.stash[p.out],worst=0,result=-1;
    for(int i=0;i<n;++i) {
        const int j=step && current>=0 && current<n ? (current+step*(i+1)+n)%n : i;
        if(repairLoss(u,p,j)<0)continue;
        if(step || current==j)return j;
        const int loss=u.stored.lossAt(Pockets::storeKey(p.out,j));
        if(loss>worst){result=j;worst=loss;}
    }
    return result;
}
Block check(const Profile &u,int order,int option,uint32_t when) {
    if(order<0 || order>=orders)return Block::Station;
    const auto &s=u.facilities;
    const auto &p=plans[order];
    if(s.batches[p.line()].order)return Block::Busy;
    if(p.job>=0 && !(u.done&(1<<p.job)))return Block::Job;
    if(!unlocked(s,u.done,p) || (p.build() && p.tier!=1+s.tiers[p.station]))return Block::Station;
    if(u.xp[3]<p.search)return Block::Search;
    if(u.stash[Credits]<p.fee)return Block::Credit;
    if(p.restore && repairLoss(u,p,option)<0)return Block::Condition;
    if(p.organic() && (option<0 || option>=int(std::size(organs))))return Block::Supply;
    for(auto cost:p.input)if(cost.units) {
        const Item k=cost.item==None ? organs[option] : cost.item;
        if(physical(u,k)<cost.units)return Block::Supply;
        if(cost.recovered>salvaged(s,k))return Block::Salvage;
    }
    for(Item k:p.tool)if(k!=None && !allowance(u,k,when) && !physical(u,k))return Block::Tool;
    if(p.power) {
        if(s.power<p.power)return Block::Power;
        if(powered(s,when)>=s.tiers[Generator])return Block::Load;
    }
    return Block::Clear;
}
const char *reason(Block why) {
    switch(why) {
    case Block::Busy: return "Station occupied";
    case Block::Station: return "Build the required stations";
    case Block::Job: return "Complete the trader job";
    case Block::Search: return "Discover more items in raids";
    case Block::Credit: return "Need more CR";
    case Block::Supply: return "Missing materials";
    case Block::Salvage: return "Extract the marked supplies";
    case Block::Tool: return "Need a free tool";
    case Block::Power: return "Refuel the generator";
    case Block::Load: return "All power lines occupied";
    case Block::Condition: return "No eligible armour in stash";
    default: return "";
    }
}

namespace {
bool spend(Profile &p,Item k,int units) {
    if(component(k)) {
        auto &n=p.facilities.locker[k-MatLoom];
        const auto take=std::min(int(n),units);
        n-=take;
        units-=take;
    }
    if(!units)return true;
    if(isStackable(k))return p.stash.pullStack(k,units);
    for(int n=0;n<units;++n) {
        int copy=p.stash[k]-1;
        if(isFrame(k) || holdsItems(k))while(copy>=0 && !plain(p,k,copy))--copy;
        if(copy<0 || !p.stored.removeEmpty(p.stash,k,copy))return false;
    }
    return true;
}
bool apply(Profile &u,const Command &c,uint32_t when,Problem &error) {
    auto fail=[&](Problem p){error=p;return false;};
    auto &s=u.facilities;
    if(c.op==Action::Refuel) {
        if(!s.capacity() || s.power+fuel>s.capacity())return fail(Problem::Limit);
        if(!spend(u,MatMarrow,1))return fail(Problem::Missing);
        s.power+=fuel;
        return true;
    }
    if(c.op==Action::StoreParts) {
        int stowed=0;
        if(!s.room())return fail(Problem::Locked);
        for(int k=MatLoom;k<=MatVice;++k) {
            auto &n=s.locker[k-MatLoom];
            while(u.stash[k]) {
                const int delta=std::min(u.stash[k],maxStack(k)-n%maxStack(k));
                if(n%maxStack(k)==0 && s.used()+footprint(Item(k)).area()>s.room())break;
                if(isStackable(k)?!u.stash.pullStack(Item(k),delta):!u.stash.take(k))return fail(Problem::Missing);
                n+=delta;
                stowed+=delta;
            }
        }
        return stowed || fail(s.used()>=s.room()?Problem::NoRoom:Problem::Missing);
    }
    if(c.op==Action::WithdrawParts) {
        if(!component(c.k))return fail(Problem::Missing);
        auto &n=s.locker[c.k-MatLoom];
        if(!n)return fail(Problem::Missing);
        const int units=std::min(int(n),maxStack(c.k));
        if(!u.stash.add(c.k,units))return fail(Problem::NoRoom);
        n-=units;
        return true;
    }
    if(c.k<0 || c.k>=orders)return fail(Problem::Missing);
    const auto &p=plans[c.k];
    auto &job=s.batches[p.line()];
    if(c.op==Action::CollectBatch) {
        if(job.order!=c.k+1 || !job.ready(when))return fail(Problem::Busy);
        if(p.build()) {
            if(s.tiers[p.station]+1!=p.tier)return fail(Problem::QuoteChanged);
            ++s.tiers[p.station];
        } else {
            if(!u.stash.add(p.out,p.count))return fail(Problem::NoRoom);
            if(p.restore)u.stored.setLoss(Pockets::storeKey(p.out,u.stash[p.out]-1),job.loss);
        }
        for(Item k:p.tool)if((job.owned&toolBit(k)) && !u.stash.add(k))return fail(Problem::NoRoom);
        job={};
        return true;
    }
    if(c.op!=Action::StartBatch)return false;
    const auto why=check(u,c.k,c.value,when);
    if(why!=Block::Clear)return fail(why==Block::Credit?Problem::NoCredit:
        why==Block::Busy || why==Block::Load?Problem::Busy:
        why==Block::Job || why==Block::Station?Problem::Locked:Problem::Missing);
    if(!when || UINT32_MAX-when<unsigned(p.minutes*60))return false;
    if(p.restore) {
        job.loss=uint8_t(repairLoss(u,p,c.value));
        if(!u.stored.removeEmpty(u.stash,p.out,c.value))return fail(Problem::Missing);
    }
    if(p.fee && !spend(u,Credits,p.fee))return fail(Problem::NoCredit);
    for(auto cost:p.input)if(cost.units) {
        const Item k=cost.item==None?organs[c.value]:cost.item;
        if(!spend(u,k,cost.units))return fail(Problem::Missing);
        if(cost.recovered)s.recovered[proof(k)]-=cost.recovered;
    }
    for(Item k:p.tool)if(k!=None && !allowance(u,k,when)) {
        if(!spend(u,k,1))return fail(Problem::Missing);
        job.owned|=toolBit(k);
    }
    s.power-=p.power;
    job.order=uint8_t(c.k+1);
    job.due=when+p.minutes*60;
    return true;
}
}
// Stage inventory, copy ordinals, reserved tools and power together. Even
// failure on the last returned tool must leave a finished batch intact.
bool transact(Profile &u,const Command &c,uint32_t when,Problem &error) {
    Profile next=u;
    if(!apply(next,c,when,error) || !next.valid())return false;
    u=std::move(next);
    return true;
}
} // namespace dc::facility
