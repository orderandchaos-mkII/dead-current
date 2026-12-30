// Run the actual host commands against both shipped layouts, without touching a player save.
#include "net.hpp"
#include "relay.hpp"
#include "contract-view.hpp"
#include "locks.hpp"
#include "search-fixture.hpp"
#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
using namespace dc;
using A=Action;
int now=-1;
#define CHECK(x) do{if(!(x))throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+(now<0?"":string(jobs[now].name)+" ") + #x);}while(0)
string save(const Profile &p) {
    std::ostringstream out;
    CHECK(writeProfile(out,p));
    return out.str();
}
Profile load(string data) {
    Profile p;
    std::istringstream in(data);
    CHECK(readProfile(in,p) && p.valid());
    return p;
}
void oldSaves() {
    // Recreate both previous DC17 layouts. Jobs 0 and 8 were secured,
    // job 1 active, job 2 paid. Only the outstanding rewards are owed.
    auto legacy=[](bool extended,bool full) {
        Profile old;
        old.secured=1;old.accepted=2;old.done=4;old.runs=39;
        old.wardrobe.discover(62);
        if(full) {old.emptyStash();CHECK(old.stash.add(Tape,4*old.stash.capacity()));}
        auto bytes=save(old);
        const auto tag=bytes.find("JB02");
        CHECK(tag!=string::npos);
        bytes.replace(tag,10,extended?string("JB01\0\1",6):"");
        uint32_t sum=2166136261u;
        for(size_t i=0;i<bytes.size()-sizeof(sum);++i)sum=(sum^uint8_t(bytes[i]))*16777619u;
        std::memcpy(bytes.data()+bytes.size()-sizeof(sum),&sum,sizeof(sum));
        return load(bytes);
    };
    for(bool extended:{false,true})for(bool full:{false,true}) {
        auto p=legacy(extended,full);
        CHECK(p.runs==39 && !p.accepted && !p.secured && !p.done);
        const int pay=140+(extended?330:0);
        CHECK(p.legacyCredits==(full?pay:0));
        CHECK(p.stash[Credits]==(full?0:200+pay));
        if(full) {
            CHECK(p.stash.pullStack(Tape,4));
            p.placeLegacyCredits();
            CHECK(!p.legacyCredits && p.stash[Credits]==pay);
        }
        const auto data=save(p);
        CHECK(save(load(data))==data);
    }
    Profile p;
    p.done=storyMask;p.accepted=1<<LongFocus;p.secured=1<<GuardPost;
    p.gear.set(0,Credits,false,0,500);
    p.wardrobe.discover(62);
    p.table.add(Credits,66);
    const auto data=save(p);
    CHECK(save(load(data))==data);
    auto g=std::make_unique<Game>(370);
    g->user[0]=p;
    Replication tx;
    CHECK(tx.refreshMarket(*g,0));
    g->user[0]=Profile{};
    CHECK(receiveMarket(tx.market,*g,0));
    CHECK(save(g->user[0])==data);
}
void gates() {
    auto game=std::make_unique<Game>(133);
    auto &g=*game;
    auto &u=g.user[0];
    u.emptyStash();
    CHECK(u.stash.add(Credits,12000));
    int fastest=jobCount;
    for(int mask=0;mask<=storyMask;++mask) {
        if(!validProgress(0,mask))continue;
        int n=0,all=mask;
        for(int j=0;j<storyCount;++j) {
            if(mask&(1<<j))++n;
            if(jobOpen(j,all))all|=1<<j;
        }
        CHECK(all==storyMask);
        CHECK(relay::available(relay::last,mask)==(mask==storyMask));
        if(unlocked(Keel,mask)) {
            CHECK(traderLevel(0,mask)>=4 && traderLevel(2,mask)>=4);
            fastest=std::min(fastest,n);
        }
    }
    CHECK(fastest==13);
    CHECK(!jobOpen(Vale2,1<<Vale1));
    CHECK(!jobOpen(Vale3,needs(Vale2,Mara2)));
    CHECK(!jobOpen(Vale4,needs(Vale3,Mara3)));
    CHECK(!jobOpen(Vale5,needs(Vale4,Mara4)));
    CHECK(!jobOpen(Ion5,storyMask^(1<<Mara5)));
    for(int j=0;j<jobCount;++j) {
        CHECK(!g.command(0,{A::Accept,j,(jobs[j].vendor+1)%3}));
        if(jobs[j].needs) {
            CHECK(!g.command(0,{A::Accept,j,jobs[j].vendor}) && g.problem==Problem::Locked);
            CHECK(!g.command(0,{A::Deliver,j,jobs[j].vendor}));
        }
    }
    int shelf=0,modules=0;
    for(int k=0;k<Count;++k) {
        if(isModule(k)){++modules;CHECK(sold(k));}
        if(!sold(k))continue;
        ++shelf;
        auto o=offer(k);
        u.done=0;u.emptyStash();CHECK(u.stash.add(Credits,12000));
        int next=unlockJob(o);
        const int before=u.stash[Credits];
        CHECK(!g.command(0,{A::Buy,k,(o.vendor+1)%3}));
        if(next>=0) {
            CHECK(!g.command(0,{A::Buy,k,o.vendor}) && g.problem==Problem::Locked);
            u.done=next>=storyCount?storyMask:((1<<next)-1);
            CHECK(!g.command(0,{A::Buy,k,o.vendor}) && g.problem==Problem::Locked);
            u.done|=1<<next;
        }
        u.syncStash();
        int price=g.lotPrice(k);
        CHECK(u.valid() && price>0 && u.stash[Credits]==before);
        CHECK(g.command(0,{A::Buy,k,o.vendor}));
        CHECK(u.stash[k]==stockLot(k) && u.stash[Credits]==before-price && u.valid());
    }
    CHECK(shelf==72 && modules==34);
    CHECK(unlocked(Lumen,0) && !unlocked(Toll,storyMask) && unlocked(Toll,needs(Vale1,SpringRun)));
    for(Item k:frames)CHECK(unlocked(ammoFor(k),0));
}
void benches() {
    auto game=std::make_unique<Game>(790);
    auto &g=*game;
    auto &u=g.user[0];
    for(int i=0;i<int(std::size(recipes));++i) {
        const auto &r=recipes[i];
        u.done=storyMask;
        u.emptyStash();
        CHECK(u.stash.add(r.first,r.input));
        const auto before=save(u);
        CHECK(!g.command(0,{A::Fabricate,i}) && g.problem==Problem::Locked && save(u)==before);
        u.done|=1<<r.job;
        CHECK(!g.command(0,{A::Fabricate,i}) && g.problem==Problem::Missing && u.stash[r.first]==r.input);
        CHECK(u.stash.add(r.second));
        CHECK(g.command(0,{A::Fabricate,i}));
        CHECK(u.stash[r.output]==r.count && !u.stash[r.first] && !u.stash[r.second] && u.valid());
        CHECK(!g.command(0,{A::Fabricate,i}) && u.stash[r.output]==r.count);
    }
    // A full stack of each ingredient still occupies its cell after the craft.
    u.emptyStash();u.done=storyMask|(1<<MedicalRun);
    CHECK(u.stash.add(Bandage,4) && u.stash.add(Patch,2) && u.stash.add(Tape,(u.stash.capacity()-2)*4));
    const auto full=save(u);
    CHECK(!g.command(0,{A::Fabricate,0}) && g.problem==Problem::NoRoom && save(u)==full);
}
void objective(Game &g,int j,bool empty=false) {
    const auto &m=jobs[j];
    const auto &s=world(g.bits).sites.at(m.site);
    auto &b=g.p[0];
    CHECK(!s.loose() && !s.hidden() && m.address[0] && m.venue[0]);
    CHECK(!g.command(0,{A::Supply,j}) && !g.command(0,{A::Deliver,j,m.vendor}));
    CHECK(!g.command(0,{A::Fabricate,0}));
    g.a[0].pos=s;
    g.a[0].deck=s.level?s.standY()-elevation(s,g.bits):0;
    if(m.objective==Objective::Militia || m.objective==Objective::Horror) {
        const int type=m.objective==Objective::Militia?1:2;
        auto kill=[&](int slot,int faction,Vec where) {
            auto &bot=g.a[slot];
            bot={};
            bot.hp=30;bot.faction=faction;bot.pos=where;
            g.damage(slot,1000,0);
            CHECK(bot.hp<=0);
        };
        kill(clients,3-type,s);
        kill(clients+1,type,s.display()+Vec{0,contractRadius+1});
        CHECK(!b.found);
        kill(clients+2,type,s.display()+Vec{0,5});
    } else {
        if(empty)g.loot[m.site].bag={};
        CHECK(g.command(0,{A::Inspect,m.site}));
        if(b.searching())CHECK(!b.found && !g.command(0,{A::Supply,j}));
        finishSearch(g);
        if(m.objective==Objective::Supply) {
            int n=b.gear.count(m.item);
            if(!n) {
                CHECK(!g.command(0,{A::Supply,j}) && g.problem==Problem::Missing);
                int cell=readyCount;
                while(cell<cellCount && !b.gear.fitsAt(cell,m.item,false))++cell;
                CHECK(cell<cellCount);
                b.gear.set(cell,m.item);
                ++n;
            }
            CHECK(!b.found && g.command(0,{A::Supply,j}));
            CHECK(!g.command(0,{A::Supply,j}) && b.gear.count(m.item)==n-1);
        } else if(m.objective==Objective::Recover) {
            CHECK(!b.found && g.loot[m.site].bag[m.item]);
            CHECK(g.command(0,{A::Take,m.item}) && g.carries(0,m.item));
        }
        CHECK(g.command(0,{A::Close}));
    }
    CHECK(b.found==(1<<j));
}
// Follow the area clue in a real source district and extract the physical
// item before travelling. The seed can legitimately miss or use a guard.
void findKey(Game &g,const locks::Room &room) {
    CHECK(g.selectDistrict(room.source));
    int source=-1;
    for(int attempt=0;attempt<25 && source<0;++attempt) {
        g.reset();
        for(int n:room.search)if(n && g.loot[n].bag[room.key])source=n;
    }
    CHECK(source>0 && g.command(0,{A::Deploy}));
    const auto &s=world(g.bits).sites[source];
    g.a[0].pos=s;
    g.a[0].deck=s.level?s.standY()-elevation(s,g.bits):0;
    CHECK(g.command(0,{A::Inspect,source}));
    finishSearch(g);
    CHECK(g.command(0,{A::Take,room.key}));
    CHECK(g.command(0,{A::Close}) && locks::carrying(g,0,room.key));
    g.settle(0,true);
    auto &p=g.user[0];
    p=load(save(p));
    CHECK(!p.secured && p.accepted==(1<<room.job));
    if(!p.gear.count(room.key))
        CHECK(g.command(0,{A::Move,room.key,-1,{Place::Store},{Place::Auto}}));
    CHECK(g.selectDistrict(room.district));
}
void enter(Game &g,const locks::Room &room) {
    CHECK(locks::eligible(g.p[0],room.job) && locks::carrying(g,0,room.key));
    int n=WorldState::gates+2*locks::circuit(room);
    const auto &door=world(g.bits).barriers()[n];
    g.a[0].pos=door+door.normal*1.2f;
    g.a[0].yaw=std::atan2(-door.normal.x,door.normal.z);
    CHECK(g.command(0,{A::UnlockRoom,n,g.round}));
    for(int i=0;i<WorldState::travel;++i)g.slideDoors();
    CHECK(g.bits.aperture(n)==1 && g.bits.aperture(n+1)==1);
}
void route() {
    auto game=std::make_unique<Game>(2468);
    auto &g=*game;
    auto &p=g.user[0];
    const int initial=p.stash[Credits];
    int pay=0;
    int counts[2]={};
    for(int j=0;j<jobCount;++j) {
        now=j;
        const auto &m=jobs[j];
        const int bit=1<<j;
        ++counts[m.district==mapSize::blackpine];
        CHECK(g.selectDistrict(m.district));
        CHECK(g.command(0,{A::Accept,j,m.vendor}));
        CHECK(!g.command(0,{A::Accept,j,m.vendor}) && p.accepted==bit);
        p=load(save(p));
        if(auto *r=locks::mission(j))findKey(g,*r);
        CHECK(g.command(0,{A::Deploy}));
        if(auto *r=locks::mission(j))enter(g,*r);
        objective(g,j);
        if(j==LongFocus) {
            Snapshot snap;
            CHECK(decodeSnapshot(encodeSnapshot(g,0),snap) && snap.player.found==bit);
        }
        CHECK(!p.secured);
        g.settle(0,true);
        CHECK(p.secured==bit && !p.accepted && g.p[0].completed==bit);
        p=load(save(p));
        CHECK(!g.command(0,{A::Deliver,j,(m.vendor+1)%3}));
        CHECK(g.command(0,{A::Deliver,j,m.vendor}) && !g.command(0,{A::Deliver,j,m.vendor}));
        pay+=m.reward;
        CHECK(p.done==((bit<<1)-1) && !p.secured && p.stash[Credits]==initial+pay && p.valid());
        CHECK(!g.command(0,{A::Accept,j,m.vendor}));
        CHECK(relay::available(relay::last,p.done)==(j>=Ion5));
        if(j<storyCount)CHECK(traderLevel(m.vendor,p.done)==1+j/3);
    }
    CHECK(pay==10625 && counts[0]==15 && counts[1]==15);
    CHECK(p.done==jobMask && save(load(save(p)))==save(p));
    now=-1;
}
void failedRaids() {
    for(int j:{Mara1,Mara2,Mara5,Escort,ClearAir}) {
        now=j;
        auto game=std::make_unique<Game>(368);
        auto &g=*game;
        auto &p=g.user[0];
        const auto &m=jobs[j];
        p.done=(1<<j)-1;
        p.syncStash();
        CHECK(g.selectDistrict(m.district) && g.command(0,{A::Accept,j,m.vendor}));
        CHECK(g.command(0,{A::Deploy}));
        objective(g,j,m.objective==Objective::Survey || m.objective==Objective::Supply);
        g.settle(0,false);
        CHECK(p.accepted==(1<<j) && !p.secured && p.valid());
        CHECK(!g.command(0,{A::Deliver,j,m.vendor}));
    }
    now=-1;
}
void recoveryProof() {
    auto game=std::make_unique<Game>(174);
    auto &g=*game;
    auto &p=g.user[0];
    const auto &m=jobs[Mara1];
    CHECK(g.selectDistrict(m.district) && g.command(0,{A::Accept,Mara1,m.vendor}));
    // A spare in the backpack is no proof of visiting the blood bank.
    CHECK(g.command(0,{A::Deploy}));
    g.p[0].gear.set(readyCount,m.item);
    CHECK(g.carries(0,m.item));
    g.settle(0,true);
    CHECK(!p.secured && p.accepted==(1<<Mara1) && p.stash[m.item]==1);
    // The actual pickup still has to come out of the raid.
    CHECK(g.command(0,{A::Deploy}));
    objective(g,Mara1);
    CHECK(g.command(0,{A::Drop,m.item}) && !g.carries(0,m.item));
    g.settle(0,true);
    CHECK(!p.secured && p.accepted==(1<<Mara1) && p.stash[m.item]==1 && p.valid());
}
void huntingGrounds() {
    // Check actual draws as well as the kill predicate. A marked area with
    // no matching defenders would turn a tool unlock into a lure exercise.
    constexpr int runs=48;
    int visits[jobCount]={};
    for(int area:mapSize::rotation) {
        auto game=std::make_unique<Game>(178);
        auto &g=*game;
        CHECK(g.selectDistrict(area));
        for(int sample=0;sample<runs;++sample) {
            if(sample)g.reset();
            for(int j=0;j<jobCount;++j) {
                const auto &m=jobs[j];
                if(m.district!=area || !combatJob(m))continue;
                Vec where=world(g.bits).sites[m.site].display();
                for(int k=clients;k<firstVisitor;++k) {
                    const auto &a=g.a[k];
                    bool eligible=m.objective==Objective::Horror ? a.faction==2 && a.hp>0 :
                        a.faction==1 && g.relief.opening[k];
                    if(eligible && dist(a.pos,where)<=contractRadius){++visits[j];break;}
                }
            }
        }
    }
    for(int j=0;j<jobCount;++j)if(combatJob(jobs[j])) {
        now=j;
        std::cout<<jobs[j].name<<"   "<<visits[j]<<"/"<<runs<<" opening draws in range\n";
        CHECK(visits[j]>0);
    }
    now=-1;
}
}
int main() {
    try {
        gates();
        oldSaves();
        benches();
        route();
        failedRaids();
        recoveryProof();
        huntingGrounds();
        std::cout<<"15 story jobs, 15 optional jobs, 72 offers, 5 trader tools and both DC17 migrations passed.\n";
    } catch(const std::exception &e) {
        std::cerr<<e.what()<<"\n";
        return 1;
    }
}
