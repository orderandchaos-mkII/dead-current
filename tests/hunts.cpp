// Exercise generation, host-authoritative credit, actual kill events,
// extraction, stash limits and owner-only replication on production maps.
#include "net.hpp"
#include "field-guide.hpp"
#include "search-fixture.hpp"
#include "contract-view.hpp"
#include <cmath>
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {
using namespace dc;
using A=Action;
using K=HorrorKind;
#define CHECK(x) do {if(!(x))throw std::runtime_error(string(__func__)+":"+std::to_string(__LINE__)+" " #x);}while(0)

string save(const Profile &u) {
    std::ostringstream out;
    CHECK(writeProfile(out,u));
    return out.str();
}
Profile restore(const string &data) {
    Profile p;
    std::istringstream in(data);
    CHECK(readProfile(in,p) && p.valid() && save(p)==data);
    return p;
}
void distribution() {
    auto game=std::make_unique<Game>(6209);
    std::set<Item> unique;
    constexpr int trials=100000;
    for(const auto &entry:bestiary::reports) {
        const K k=entry.kind;
        if(k==K::Count) { CHECK(string(entry.subject)=="The Undertide");continue; }
        const auto &parts=salvageTable[int(k)];
        for(auto item:{parts.common,parts.uncommon}) {
            CHECK(unique.insert(item).second && specimen(item) && item!=NerveWhorl);
            CHECK(!sold(item) && !cacheWeight(item));
        }
        int first=0,second=0,both=0,whorls=0,dry=0;
        for(int i=0;i<trials;++i) {
            Bag bag{};
            game->rollRemains(bag,k);
            int a=bag[parts.common],b=bag[parts.uncommon],c=bag[NerveWhorl];
            CHECK(a<=1 && b<=1 && c<=1 && a+b+c==bag.slots());
            first+=a;second+=b;both+=a*b;whorls+=c;dry+=!(a+b+c);
            if(i<16)CHECK(bag.arrange() && bag.validLayout());
        }
        auto matches=[](int n,double percent) {
            const double p=percent*.01;
            CHECK(n>0 && n<trials && std::abs(n-trials*p)<6*std::sqrt(trials*p*(1-p)));
        };
        const double a=parts.commonChance,b=parts.uncommonChance,c=parts.whorlChance;
        matches(first,a);matches(second,b);matches(whorls,c);matches(both,a*b/100);
        matches(dry,(100-a)*(100-b)*(100-c)/10000);
        std::cout<<entry.subject<<" / "<<trials<<" rolls / "<<first<<" common / "<<second
                 <<" uncommon / "<<whorls<<" whorls / "<<both<<" pairs / "<<dry<<" empty\n";
    }
    CHECK(unique.size()==2*huntKinds);
    for(int k=0;k<Count;++k)CHECK(specimen(k)==(unique.count(Item(k))!=0 || k==NerveWhorl));
}
void fieldKills() {
    auto game=std::make_unique<Game>(151);
    auto &g=*game;
    CHECK(g.command(0,{A::Deploy}));
    CHECK(g.command(1,{A::Deploy}));
    g.time=100;
    auto shoot=[&](K kind,int owner) {
        int n=int(kind);
        const auto &parts=salvageTable[n];
        const auto before=g.loot.size();
        if(kind==K::Choir) {
            auto &c=g.choir;
            c={};c.pos=c.origin=g.a[0].pos;c.stage=Choir::Hunt;c.health=Choir::strength;
            c.since=g.haunt.choirAt=1;
            g.hurtChoir(owner,300);
            CHECK(c.alive() && g.loot.size()==before);
            g.hurtChoir(owner,1800);
            g.hurtChoir(owner,1800);
            CHECK(c.stage==Choir::Collapse);
        } else {
            const bool named=n>=int(K::Operator);
            const int id=named?firstVisitor:clients;
            auto &v=g.a[id];
            v={};v.hp=140;v.faction=2;v.pos=g.a[0].pos+Vec{0,4};
            v.look=uint8_t(named?8|((n-int(K::Operator))<<4):n<<4);
            CHECK(horrorKind(v)==kind);
            g.damage(id,1,owner);
            CHECK(v.hp>0 && g.loot.size()==before);
            for(int strike=0;strike<3;strike++)g.damage(id,8000,owner);
            CHECK(v.hp<=0);
        }
        CHECK(g.loot.size()==before+1+(kind==K::Porter ? carriedBags:0));
        const auto &body=g.loot.back();
        CHECK(body.bag.validLayout());
        for(int k=0;k<Count;++k)if(body.bag[k])
            CHECK(k==parts.common || k==parts.uncommon || k==NerveWhorl);
        return body.stocked();
    };
    int dry=0;
    for(int i=0;i<huntKinds;++i) {
        dry+=!shoot(K(i),0);
        CHECK(g.p[0].kills==i+1 && g.reports[0].huntTotal()==i+1);
        CHECK(g.user[0].horrorKills[i]==1 && g.reports[0].horrorKills[i]==1);
        CHECK(!g.reports[1].huntTotal());
    }
    CHECK(dry>0);
    g.a[clients+1].faction=1;g.a[clients+1].hp=100;
    shoot(K::Rasp,clients+1);
    shoot(K::Choir,clients+1);
    shoot(K::Canker,1);
    CHECK(g.reports[0].huntTotal()==huntKinds && g.user[0].horrorKills[0]==1);
    CHECK(g.reports[1].huntTotal()==1 && g.user[1].horrorKills[int(K::Canker)]==1);
    g.p[1].gear.set(readyCount,TollGland,false,0,2);
    g.settle(1,true);
    CHECK(g.user[1].specimenStock(TollGland)==2 && !g.user[1].horrorKills[int(K::Collector)]);
    CHECK(g.user[1].valid());
    g.user[0].horrorKills[0]=UINT32_MAX;
    shoot(K::Rasp,0);
    CHECK(g.user[0].horrorKills[0]==UINT32_MAX);
    g.a[0].hp=0;
    g.settle(0,false);
    CHECK(g.reports[0].outcome==End::Killed);
    auto runner=restore(save(g.user[0]));
    CHECK(runner.horrorKills==g.user[0].horrorKills && runner.horrorKills[int(K::Kiln)]==1);
    // Kill and body records survive independent of any physical loot.
    CHECK(!runner.specimenStock(KilnLung));
    auto shadow=std::make_unique<Game>(55);
    for(int id:{0,1}) {
        Replication tx;
        CHECK(tx.refreshMarket(g,id) && receiveMarket(tx.market,*shadow,id));
        CHECK(shadow->user[id].horrorKills==g.user[id].horrorKills);
        CHECK(shadow->user[id].stash.rowLimit==g.user[id].stash.rowLimit);
        Snapshot s{};
        CHECK(g.choir.valid(g.time,g.haunt.choirAt,g.bits.district));
        CHECK(decodeSnapshot(encodeSnapshot(g,id),s));
        CHECK(s.report.horrorKills==g.reports[id].horrorKills);
        auto invalid=encodeSnapshot(g,id);
        invalid.data.pop_back();--invalid.size;
        CHECK(!decodeSnapshot(invalid,s));
    }
    CHECK(g.command(1,{A::Deploy}));
    CHECK(!g.reports[1].huntTotal() && g.user[1].horrorKills[int(K::Canker)]==1);
}
// One raider kills, another searches, eats the first organ and banks the
// second. Exercise a high item ID through the live search and save paths.
void scavengedPair() {
    auto game=std::make_unique<Game>(2097);
    auto &g=*game;
    CHECK(g.command(0,{A::Deploy}) && g.command(1,{A::Deploy}));
    g.time=100;
    const int form=int(K::Negative);
    int body=-1, kills=0;
    for(int n=0;n<80 && body<0;++n) {
        auto &v=g.a[firstVisitor];
        v={};v.hp=140;v.faction=2;v.pos=g.a[0].pos;v.deck=g.a[0].deck;
        v.look=8|(int(Visitor::Negative)<<4);
        CHECK(horrorKind(v)==K::Negative);
        g.damage(firstVisitor,8000,0);
        CHECK(v.hp<=0);
        ++kills;
        const auto &bag=g.loot.back().bag;
        if(bag[NegativeLens] && bag[NegativePetal])body=int(g.loot.size())-1;
    }
    CHECK(body>=0 && g.user[0].horrorKills[form]==uint32_t(kills));
    auto &carrier=g.a[1];
    carrier.pos=g.loot[body].pos;
    carrier.deck=g.loot[body].deck;
    CHECK(g.command(1,{A::Inspect,body}));
    finishSearch(g,1);
    for(Item part:{NegativePetal,NegativeLens}){
        CHECK(g.command(1,{A::Take,part}));
        CHECK(!g.loot[body].bag[part] && g.p[1].gear.count(part)==1);
    }
    g.closeSearch(1);
    CHECK(g.command(1,{A::Inspect,body}));
    finishSearch(g,1);
    CHECK(!g.command(1,{A::Take,NegativePetal}));
    g.closeSearch(1);
    CHECK(g.command(1,{A::Use,NegativeLens}));
    CHECK(g.p[1].gear.count(NegativeLens)==0);
    CHECK(g.p[1].diet.has(Benefit::Echo)!=(carrier.heave>0));
    for(int n=0;n<heaveFrames;++n){++g.time;g.digest(1);}
    g.settle(1,true);
    auto runner=restore(save(g.user[1]));
    CHECK(runner.horrorKills==HuntRecord{} && runner.tolerance.doses==1);
    CHECK(!runner.specimenStock(NegativeLens) && runner.specimenStock(NegativePetal)==1);
    CHECK(!g.user[0].specimenStock(NegativePetal));
}
void stock() {
    Profile p;
    p.emptyStash();
    CHECK(p.stash.add(Hauler) && p.stash.add(Credits,500) && p.stash.add(RedlineCoil));
    for(auto &parts:salvageTable)for(Item item:{parts.common,parts.uncommon}) {
        CHECK(p.stash.add(item,3) && p.table.add(item,2) && p.specimenStock(item)==5);
    }
    CHECK(p.stash.place(KilnLung,0+storeWidth*16,true,1));
    CHECK(p.stash.owner(storeWidth*16)==KilnLung && p.stash.turned(KilnLung,1));
    auto &outer=p.stored.nodes.emplace(Pockets::storeKey(Hauler),Pocket(Hauler)).first->second;
    outer.set(0,Satchel,false,p.stored.next);
    auto &inner=p.stored.nodes.emplace(p.stored.next++,Pocket(Satchel)).first->second;
    inner.set(0,NegativePetal,false,0,0,2);
    p.gear.set(readyCount,NegativePetal);
    CHECK(p.specimenStock(NegativePetal)==8 && p.specimenStock(KilnLung)==5);
    CHECK(p.valid() && p.horrorKills==HuntRecord{});
    auto bytes=save(p);
    auto copy=restore(bytes);
    CHECK(copy.stash.upper==p.stash.upper && copy.table.upper==p.table.upper);
    CHECK(copy.specimenStock(NegativePetal)==8 && copy.horrorKills==HuntRecord{});
    CHECK(copy.stash.take(KilnLung,1) && copy.stash.take(KilnLung,0) && copy.valid());
    CHECK(copy.stash.arrange(true) && copy.stash[KilnLung]==1 && copy.valid());
    CHECK(copy.stash[Credits]==500);
    Packet packet(Type::Market);packet.put(p.stash);packet.offset=1;
    Bag q{};
    CHECK(packet.read(q) && q==p.stash && q.upper==p.stash.upper && q.stacks==p.stash.stacks);
    CHECK(q.place(KilnLung,storeSize-1,false,1));
    CHECK(q.take(KilnLung,1) && q.validLayout());
    q.upper[31]|=128;
    CHECK(!q.validLayout());
    auto at=bytes.find("HT01");CHECK(at!=string::npos);
    bytes[at+5]^=1;
    std::istringstream in(bytes);
    CHECK(!readProfile(in,copy));
}
void storage() {
    for(int mode=0;mode<2;mode++) {
        auto game=std::make_unique<Game>(47);
        auto &g=*game;
        auto &u=g.user[0];
        CHECK(u.stash.capacity()==160 && u.valid());
        CHECK(!g.command(0,{A::ExpandStash,0,600}) && g.problem==Problem::NoCredit);
        u.emptyStash();
        CHECK(u.stash.add(Credits,2701));
        auto buy=[&](int index) {
            const int have=u.stash[Credits], cells=u.stash.capacity();
            CHECK(!g.command(0,{A::ExpandStash,index,shelfPrices[index]-1}));
            CHECK(u.stash[Credits]==have && cells==u.stash.capacity());
            Command purchase{A::ExpandStash,index,shelfPrices[index]};
            CHECK(g.command(0,purchase) && !g.command(0,purchase));
            CHECK(u.stash[Credits]==have-shelfPrices[index] && u.stash.capacity()==cells+16);
            u=restore(save(u));
        };
        if(mode) {buy(0);buy(1);}
        u.done=storyMask;
        for(int j:{HomeVisit,Darkroom,HeavyLift}) {
            CHECK(contracts::reward(j).find("stash cells")!=string::npos);
            const int limit=u.stash.capacity(),cash=u.stash[Credits];
            u.secured=1<<j;
            CHECK(g.command(0,{A::Deliver,j,jobs[j].vendor}));
            CHECK(!g.command(0,{A::Deliver,j,jobs[j].vendor}));
            CHECK(u.stash.capacity()==limit+extraRows(j)*storeWidth && u.stash[Credits]==cash+jobs[j].reward);
            u=restore(save(u));
        }
        if(!mode){buy(0);buy(1);}
        CHECK(u.stash.capacity()==256 && !g.command(0,{A::ExpandStash,2,0}));
        Replication tx;
        CHECK(tx.refreshMarket(g,0));
        u=Profile{};
        CHECK(receiveMarket(tx.market,g,0) && u.stash.capacity()==256 && u.shelves==2);
    }
    // With no free cell the extension itself must make room for the reward.
    auto game=std::make_unique<Game>();
    auto &g=*game;
    auto &u=g.user[0];
    u.emptyStash();
    CHECK(u.stash.add(Tape,4*160) && !u.stash.add(Water));
    CHECK(!u.stash.moveStack(Tape,1,0,160) && !u.stash.putStack(Tape,1,160));
    CHECK(u.stash.arrange(true) && u.stash.rows()==20);
    CHECK(u.table.add(Cable) && !u.clearTable() && !g.command(0,{A::Deploy}));
    u.done=1<<Mara1;u.secured=1<<HomeVisit;
    CHECK(g.command(0,{A::Deliver,HomeVisit,0}) && u.stash.capacity()==176);
    CHECK(u.clearTable() && u.stash[Credits]==jobs[HomeVisit].reward && u.valid());
    CHECK(g.command(0,{A::Deploy}) && !g.command(0,{A::ExpandStash,0,600}));
}
}
int main()try {
    distribution();fieldKills();scavengedPair();stock();storage();
    std::cout<<"Species, drop rolls, owner credit and permanent stash extensions passed.\n";
    return 0;
} catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
