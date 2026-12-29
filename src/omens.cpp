#include "game.hpp"
#include "navigation.hpp"

namespace dc {
namespace {
unsigned draw(unsigned seed) {
    seed=(seed^(seed>>16))*0x7feb352du;
    seed=(seed^(seed>>15))*0x846ca68bu;
    return seed^(seed>>16);
}
const CurseRule *ruleFor(Item k) {
    for(auto &rule:curses)if(rule.trigger==Trigger::Discovery && rule.item==k)return &rule;
    return nullptr;
}
bool ritualRange(const Game &g,int id,int k) {
    if(k<2)return g.canSwitch(id,k);
    const Vec altar=Haunting::choir(world(g.bits).rooms[0]);
    return dist(altar,g.a[id].pos)<2.16f && clear(g.a[id].pos,altar,g.bits);
}
int carrier(const Game &g,Item item,Vec &point) {
    for(int j=0;j<actors;++j) if(g.carries(j,item)) {
        point=g.a[j].pos;
        return j;
    }
    for(const auto &box:g.loot)if(box.bag[item] || box.packs.contains(item)) {
        point=box.pos;
        return -1;
    }
    return -2;
}
void replaceRelic(Game &g,int id,Item item,Item replacement) {
    auto &gear=g.p[id].gear;
    auto &grids=g.carried[id];
    // Every node is indexed directly, including the contents of bags
    // inside other bags. Don't recurse or lose the containing bag's key.
    for(int i=0;i<cellCount;i++)if(gear.cells[i]==item) {
        gear.set(i,replacement);
        return;
    }
    for(auto &node:grids.nodes) {
        auto &grid=node.second;
        for(int i=0;i<grid.capacity();i++)if(grid.cells[i]==item) {
            grid.set(i,replacement);
            gear.packedKg=grids.weight();
            return;
        }
    }
}
void offer(Game &g,int id) {
    auto &c=g.choir;
    const auto item=g.invocation.item;
    if(!g.carries(id,item))return;
    replaceRelic(g,id,item,None);
    g.invocation.item=None;
    g.invocation.active=Manifestation::None;
    g.rite.seals=7;
    if(c.captive>=0)g.releaseChoir();
    c.enter(Choir::Appeased,g.time);
    c.waveAt=c.health=0;
    g.emit(Sound::Choir,-1,c.pos,.87f,14);
    g.events.back().take=3;
    Vec altar=Haunting::choir(world(g.bits).rooms[0]);
    g.emit(Sound::Note,-1,altar,.93f,2);
    Loot gift{altar,2};
    if(g.roll()<.4f)gift.bag[NerveWhorl]=1;
    gift.bag[Pearl]=1;
    constexpr Item rare[]{Carapace,NightGlass,Oracle,Hauler};
    gift.bag[rare[draw(g.raidSeed+801)%4]]=1;
    gift.bag.arrange();
    if(g.loot.size()+actors<g.lootCeiling())g.loot.push_back(std::move(gift));
    else {
        // The host reserves the last entries for bodies. A full district
        // can still pay into the nearby original container.
        auto &box=g.loot[0];
        auto prior=box.bag;
        for(int k=0;k<Count;++k)if(gift.bag[k])box.bag.add(k,gift.bag[k]);
        g.stockChanged(0,prior);
    }
}
} // namespace

int Invocation::roll(unsigned seed,int district) {
    unsigned key=draw(seed^(district?0xa038ec31u:0x6d45bc7du));
    // Exactly one eligibility roll per raid. On quiet nights neither
    // re-opening a site nor answering repeatedly can change the result.
    return key%12==0 ? 1+int(draw(key+1567)%6) : 0;
}
int Invocation::bellRoll(unsigned seed,int district) {
    // Disjoint from the Choir's original one-in-twelve ticket. Only a
    // revealed item can ring the bell. Telephone calls cannot reserve it.
    unsigned key=draw(seed^(district?0xa038ec31u:0x6d45bc7du));
    return key%24==1 ? 1+int(draw(key+4673)%6) : 0;
}
const CurseRule *Invocation::pick(Trigger trigger,unsigned word,Item wanted) {
    auto eligible=[&](const CurseRule &rule) {
        return rule.trigger==trigger && (wanted==None || wanted==rule.item);
    };
    unsigned total=0;
    for(auto &rule:curses)if(eligible(rule))total+=rule.weight;
    if(!total)return nullptr;
    unsigned ticket=draw(word)%total;
    for(auto &rule:curses)if(eligible(rule)) {
        if(ticket<unsigned(rule.weight))return &rule;
        ticket-=rule.weight;
    }
    return nullptr;
}
bool Game::invoke(const CurseRule &rule,int id) {
    if(id<0 || id>=actors || a[id].hp<=0 || held(id) || invocation.active!=Manifestation::None)return false;
    switch(rule.effect) {
    case Manifestation::Choir:
        if(choir.stage!=Choir::Quiet)return false;
        summon(id,rule.trigger==Trigger::Receiver);
        if(!choir.alive())return false;
        break;
    case Manifestation::Undertide:
        if(!openBreach(id,true))return false;
        emit(Sound::Note,-1,haunt.breach,1.17f,3);
        break;
    default:return false;
    }
    invocation.remaining=invocation.bellIn=0;
    invocation.pending=-1;
    invocation.active=rule.effect;
    invocation.item=rule.item;
    invocation.signalAt=time+rule.interval;
    invocation.recallAt=time+900;
    return true;
}
int Game::uncover(int id,int site,int slot) {
    const bool bell=invocation.bellIn>0 && !invocation.remaining;
    int &remaining=bell ? invocation.bellIn : invocation.remaining;
    if(!remaining || site<0 || site>=int(world(bits).sites.size()) ||
       slot<0 || slot>=storeSize || world(bits).sites[site].loose())return -1;
    auto &box=loot[site];
    if(box.type || box.deposited[slot] || box.uncovered[slot] || box.bag.owner(slot)<0)return -1;
    box.uncovered.set(slot);
    // Independent discoveries can happen in the same tick. Leave time
    // between draws so a squad clearing one large case can't use the
    // entire district's chance before anybody else leaves the street.
    if(time<invocation.nextAt)return -1;
    if(--remaining) {
        invocation.nextAt=time+98+int(draw(raidSeed+remaining*953u)%252);
        return -1;
    }
    const auto *rule=Invocation::pick(Trigger::Discovery,raidSeed+37*site+slot,bell?DiverBell:RedReel);
    if(!rule || rule->item==None)return -1;
    Bag next=box.bag;
    if(!next.add(rule->item,1) || !invoke(*rule,id)) {remaining=1;return -1;}
    box.bag=next;
    return box.bag.anchor(rule->item);
}
bool Game::carries(int id,Item item) const {
    if(item==None || id<0 || id>=actors || a[id].hp<=0)return false;
    if(id<clients)return p[id].gear.count(item) || carried[id].contains(item);
    if(id<firstScav || a[id].faction!=scavFaction)return false;
    auto &s=scavs[id-firstScav];
    return s.gear.count(item) || s.packed.contains(item);
}
void Game::quietRelics(int id) {
    for(auto &rule:curses)if(rule.trigger==Trigger::Discovery && carries(id,rule.item)) {
        replaceRelic(*this,id,rule.item,rule.ordinary);
        if(invocation.item==rule.item)invocation.item=None;
    }
}
int Game::station(int id) const {
    if(id<0 || id>=clients || a[id].deck>1.2f || !choir.alive())return -1;
    // A remote client can recognise the marks from its own inventory.
    // Where the item is elsewhere in the raid stays server-only.
    bool marked=false;
    for(auto &rule:curses)
        if(rule.trigger==Trigger::Discovery && rule.effect==Manifestation::Choir && carries(id,rule.item))
            marked=true;
    if(!marked)return -1;
    for(int k=0;k<3;++k)
        if(!(rite.seals&(1<<k)) && (k!=2 || rite.seals==3) && ritualRange(*this,id,k))return k;
    return -1;
}
bool Game::touch(int id,int site) {
    if(site<0 || site>2 || rite.owner>=0 || !carries(id,invocation.item) || station(id)!=site)return false;
    rite.owner=int8_t(id);
    rite.station=int8_t(site);
    rite.started=time;
    emit(Sound::Clink,id,a[id].pos,.86f);
    hear(a[id].pos,13.f,id,false,Noise::Gear);
    return true;
}
void Game::relic() {
    auto &inv=invocation;
    if(inv.active!=Manifestation::Choir || !choir.alive())return;
    if(rite.owner>=0) {
        const int id=rite.owner,k=rite.station;
        const int elapsed=time-rite.started;
        if(held(id) || station(id)!=k) {
            rite.owner=rite.station=-1;
            emit(Sound::Clink,-1,a[id].pos,.44f);
        } else if(elapsed>=rite.ticks()) {
            rite.owner=rite.station=-1;
            if(k==2) {offer(*this,id);return;}
            rite.seals|=1<<k;
            emit(Sound::Note,-1,a[id].pos,.88f,k+1);
        } else if(elapsed%43==12) {
            emit(Sound::Note,-1,a[id].pos,.52f,float(elapsed/43));
            hear(a[id].pos,14.f,id,false,Noise::Gear);
        }
    }
    const auto *rule=ruleFor(inv.item);
    if(!rule || time<inv.signalAt)return;
    inv.signalAt=time+rule->interval;
    Vec where;
    const int id=carrier(*this,inv.item,where);
    if(id==-2) {inv.item=None;return;}
    emit(Sound::Note,-1,where,.46f,3);
    ++inv.signals;
    auto &h=pursuit;
    if(id<0 && dist(choir.pos,where)<5)return;
    // A pulse is a stale place, never a continuous wall track. The next
    // turn of the body, sight check and route query are still authoritative.
    if(choir.stage!=Choir::Hunt && choir.stage!=Choir::Roam)return;
    if(id>=0 && time>=inv.recallAt && draw(raidSeed+inv.signals*179u)%4==0 && recall(id)) {
        inv.recallAt=time+1800;
        return;
    }
    if(!h.visible) {
        h.goal=where;
        h.pathAt=0;
        h.interestUntil=h.wanderAt=time+rule->interval+48;
        h.quarry=id;
    }
}
} // namespace dc
