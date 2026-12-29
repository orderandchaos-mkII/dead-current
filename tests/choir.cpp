#include "return-fixture.hpp"
#include "audio.hpp"
#include "choir-pose.hpp"
#include "net.hpp"
#include "navigation.hpp"
#include "search-fixture.hpp"
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace dc;
using C=Choir;
using Op=Action;
#define CHECK(x) do { if(!(x))throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#x); } while(false)
namespace {
void deploy(Game &g,int area=0,int count=1) {
    CHECK(g.selectDistrict(area));
    for(int i=0;i<count;i++)CHECK(g.command(i,{Op::Deploy}));
    for(int i=clients;i<actors;i++)g.a[i].hp=0;
    g.nextRival=g.relief.checkAt=limit;
    g.invocation.remaining=0;
}
void snap(const Game &g,int id=0) {
    Snapshot s;
    CHECK(g.switchboard.valid(g.time,g.bits));
    CHECK(decodeSnapshot(encodeSnapshot(g,id),s));
    CHECK(s.tick==g.time && s.choir.stage==g.choir.stage && s.choir.captive==g.choir.captive);
    CHECK(s.choir.health==g.choir.health && s.choir.gait==g.choir.gait);
    CHECK(s.rite.seals==g.rite.seals && s.rite.station==g.rite.station);
    CHECK(s.switchboard.liftUntil==g.switchboard.liftUntil);
    for(int k=0;k<3;++k)CHECK(s.switchboard.lines[k].listener==g.switchboard.lines[k].listener);
}
void rolls() {
    for(int area=0;area<2;area++) {
        int count=0,bells=0;
        array<int,7> totals{};
        for(int seed=1;seed<=120000;++seed) {
            int draw=Invocation::roll(seed,area);
            CHECK(draw>=0 && draw<=6);
            int bell=Invocation::bellRoll(seed,area);
            CHECK(bell>=0 && bell<=6 && !(draw && bell));
            if(draw)++count;
            if(bell)++bells;
            ++totals[draw];
        }
        std::cout<<"area "<<area<<" eligible "<<count<<"/120000"<<std::endl;
        CHECK(count>9510 && count<10490 && bells>4650 && bells<5350);
        for(int i=1;i<=6;i++)CHECK(totals[i]>1380);
        WorldState state{0,uint8_t(area)};
        CallDeck deck{};
        std::bitset<handset::Count> seen;
        for(int j=0;j<handset::Count-1-3*area;j++) {
            int take=deck.next(16369,state);
            CHECK(take>=0 && take<handset::Count && !seen[take] && take!=handset::Answer);
            CHECK(!area || (take!=handset::Lastcar && take!=handset::Third && take!=handset::Store));
            seen.set(take);
        }
        CHECK(seen[handset::Freight] && seen[handset::Switch]);
    }
}
Vec approach(Game &g,int k,int id=0) {
    auto &phone=exchanges[g.bits.district][k];
    auto &v=g.a[id];
    v.yaw=std::atan2(-phone.facing.x,phone.facing.z);
    g.input[id].yaw=v.yaw;
    for(float d:{1.14f,1.45f,1.73f})for(float offset:{0.f,.42f,-.42f,.72f,-.72f}) {
        v.pos=phone.pos+phone.facing*d+right(v.yaw)*offset;
        if(!blocked(v.pos,g.bits) && g.canAnswer(id,k))return v.pos;
    }
    throw std::runtime_error("unreachable handset "+std::to_string(k)+" on "+std::to_string(g.bits.district));
}
void receivers(int area) {
    Game g;
    deploy(g,area,2);
    for(int k=0;k<telephoneCount(g.bits);++k) {
        auto &s=g.switchboard;
        auto &phone=exchanges[area][k];
        g.time=phone.first;
        CHECK(s.ringing(k,g.time,g.bits));
        CHECK(!s.ringing(k,g.time-1,g.bits));
        CHECK(!g.command(1,{Op::Answer,k}));
        Vec p=approach(g,k);
        g.a[1].pos=p;
        g.a[1].yaw=g.a[0].yaw;
        g.a[0].yaw+=pi;
        CHECK(!g.command(0,{Op::Answer,k}));
        g.a[0].yaw=g.input[0].yaw;
        CHECK(g.command(0,{Op::Answer,k}));
        CHECK(!s.ringing(k,g.time,g.bits) && !g.command(1,{Op::Answer,k}));
        CHECK(!g.command(0,{Op::Answer,999}));
        snap(g);
        g.a[0].pos=p+phone.facing*2.2f;
        ++g.time;g.phones();
        CHECK(!s.lines[k].connected() && !s.answered && !s.liftUntil);
        CHECK(!g.command(1,{Op::Answer,k}));
        // Test the real spawn geometry with the handset on a wall, a desk
        // or inside a booth. The turn must not put us through that wall.
        g.a[0].pos=p;
        g.a[1].pos={1,1};
        g.invocation.remaining=1;
        g.connect(0,k,handset::Static);
        CHECK(g.invocation.pending==0 && !g.invocation.remaining);
        g.time=s.lines[k].end();
        g.phones();
        CHECK(g.choir.stage==C::Waiting && g.invocation.pending<0 && s.answered==1);
        auto &c=g.choir;
        Vec to=c.pos-p;
        CHECK(!blocked(c.pos,g.bits,.60f) && clear(p,c.pos,g.bits));
        CHECK(nav::fits(c.pos,g.bits,nav::choirBody));
        CHECK(to.len()>1.6f && to.len()<=C::arm);
        CHECK(to.x*phone.facing.x+to.z*phone.facing.z>.55f);
        snap(g);
        for(int i=0;i<60;i++) {++g.time;g.phones();g.updateChoir();}
        CHECK(c.stage==C::Waiting && !c.waveAt);
        g.a[0].yaw=std::atan2(to.x,-to.z);
        ++g.time;g.updateChoir();
        CHECK(c.stage==C::Stare && !c.waveAt);
        for(int i=0;i<16;++i) {++g.time;g.updateChoir();CHECK(!c.waveAt);}
        ++g.time;g.updateChoir();CHECK(c.waveAt==g.time);
        snap(g);
        c={};s={};g.haunt={};g.invocation={};g.pursuit={};
    }
}
void refusal(int area) {
    for(int k=0;k<(area?2:3);k++)for(float turn:{0.f,pi*.5f,pi}) {
        Game g;
        deploy(g,area);
        const auto &phone=exchanges[area][k];
        auto &c=g.choir;
        g.time=phone.first;
        approach(g,k);
        g.invocation.remaining=1;
        CHECK(g.command(0,{Op::Answer,k}));
        g.time=g.switchboard.lines[k].end();
        g.phones();
        CHECK(c.stage==C::Waiting);
        g.input[0].yaw+=turn;
        const auto original=g.input[0].yaw;
        const int start=g.time;
        bool scream=false,grab=false;
        for(int n=0;n<C::turnGrace+C::firstCry+C::reach+8 && !grab;n++) {
            g.events.clear();
            g.step();
            for(auto &e:g.events)if(e.kind==Sound::Choir && !e.tone) {
                if(!scream && !turn)CHECK(g.time-start==C::turnGrace+C::firstCry+1);
                scream=true;
            }
            grab=c.holds(0);
            if(!grab)CHECK(std::abs(g.a[0].yaw-original)<.001f);
            if(n%10==0 || grab)snap(g);
        }
        CHECK(scream && grab && c.stage==C::Hold);
    }
}
void connection(int area) {
    Game g;
    deploy(g,area);
    g.time=exchanges[area][0].first;
    approach(g,0);
    g.connect(0,0,handset::Switch);
    auto &s=g.switchboard;
    g.time=s.lines[0].end();g.phones();
    CHECK(s.callback==1 && !s.ringing(1,g.time,g.bits));
    g.time=s.returnAt;g.phones();
    approach(g,1);
    CHECK(g.command(0,{Op::Answer,1}));
    CHECK(s.callback==-1 && s.lines[1].recording==handset::Answer);
    int prior=g.loot[3].bag[Idol]+g.loot[4].bag[Idol];
    g.time=s.lines[1].end()-1;g.phones();
    CHECK(s.lines[1].connected());
    snap(g);
    g.step();
    CHECK(!s.lines[1].connected() && s.answered==2);
    CHECK(g.loot[3].bag[Idol]+g.loot[4].bag[Idol]==prior+1);
    CHECK(!g.switchboard.platform(Exchange::cage(g.bits),g.time,g.bits));
    g.connect(0,1,handset::Freight);
    g.time=s.lines[1].end();g.phones();
    snap(g);
    auto at=Exchange::cage(g.bits);
    CHECK(!blocked(at,g.bits));
    CHECK(s.platform(at,g.time,g.bits) && !s.platform(at+Vec{2,0},g.time,g.bits));
    CHECK(!s.platform(at,s.liftUntil,g.bits) && s.platform(at,s.liftUntil-1,g.bits));
    g.a[0].pos=returnTest::approach(at,g.bits,true);
    for(int t=0;t<245 && g.live();++t)g.step();
    returnTest::cross(g);
    CHECK(g.p[0].result==1);
}
void search() {
    Game g;
    deploy(g,0,2);
    g.a[0].pos=g.a[1].pos=world(g.bits).sites[0];
    g.invocation.remaining=1;
    CHECK(g.command(0,{Op::Inspect,0}));
    CHECK(!g.loot[0].bag[RedReel] && !g.visibleBag(0)[RedReel] && !g.choir.present());
    g.time=g.p[0].searchUntil-1;
    g.updateSearch(0);
    CHECK(g.command(1,{Op::Inspect,0}));
    CHECK(!g.loot[0].bag[RedReel] && g.invocation.remaining==1);
    ++g.time;g.updateSearch(0);
    CHECK(g.choir.stage==C::Rising && g.choir.health==1400);
    CHECK(g.visibleBag(0)[RedReel] && !g.visibleBag(1)[RedReel]);
    CHECK(g.loot[0].bag[RedReel]==1 && !g.invocation.remaining);
    CHECK(g.pursuit.quarry==0 && !g.carries(0,RedReel));
    snap(g,0);snap(g,1);
    finishSearch(g,0);finishSearch(g,1);
    CHECK(g.visibleBag(1)[RedReel]==1);
    CHECK(g.command(1,{Op::Take,RedReel}));
    CHECK(g.carries(1,RedReel) && !g.carries(0,RedReel));
    CHECK(!g.loot[0].bag[RedReel]);
    int prior=g.user[1].stash[Cassette]+g.p[1].gear.count(Cassette);
    g.settle(1,true);
    CHECK(g.user[1].valid() && g.user[1].gear.count(Cassette)+g.user[1].stash[Cassette]==prior+1);
    CHECK(g.invocation.item==None);
}
void discoveryBell() {
    for(int area=0;area<2;++area) {
        Game g(1);
        deploy(g,area);
        g.invocation.bellIn=1;
        g.a[0].pos=world(g.bits).sites[0];
        CHECK(ground(g.a[0].pos,g.bits)!=Waterway);
        CHECK(g.command(0,{Op::Inspect,0}));
        CHECK(!g.visibleBag(0)[DiverBell] && g.haunt.breachAt<0);
        g.time=g.p[0].searchUntil;
        g.updateSearch(0);
        CHECK(!g.invocation.bellIn && !g.invocation.remaining && !g.choir.present());
        CHECK(g.haunt.breachAt==g.time && g.tideHunt.quarry==0 && g.invocation.active==Manifestation::Undertide);
        CHECK(g.visibleBag(0)[DiverBell] && !g.visibleBag(0)[RedReel]);
        snap(g);
        CHECK(g.command(0,{Op::Take,DiverBell}) && g.carries(0,DiverBell));
        int pearls=g.p[0].gear.count(Pearl)+g.user[0].stash[Pearl];
        g.settle(0,true);
        CHECK(g.user[0].valid() && g.user[0].gear.count(Pearl)+g.user[0].stash[Pearl]==pearls+1);
    }
}
void place(Game &g,Vec where,C::Stage stage) {
    g.time=800;
    g.haunt.choirAt=1;
    auto &c=g.choir;
    c={};c.health=C::strength;c.pos=where;c.stage=stage;c.since=g.time;
    auto &h=g.pursuit;
    h={};h.quarry=0;h.seen=g.time;h.visible=true;h.goal=g.a[0].pos;h.aim={0,1};
    h.swingAt=h.rushAt=h.singAt=g.time;
}
int livingHollow(Game &g,Vec at) {
    for(int i=clients;i<firstScav;++i)if(g.a[i].faction==2) {
        auto &v=g.a[i];v.pos=at;v.hp=210;
        return i;
    }
    throw std::runtime_error("no Hollow in district");
}
void closedThreshold(int area) {
    Game g;deploy(g,area);
    const auto &leaf=world(g.bits).doors[0];
    g.bits=WorldState(0,area);
    g.a[0].pos=leaf+Vec{0,2};
    place(g,leaf+Vec{0,-2.25f},C::Hunt);
    g.pursuit.goal=g.a[0].pos;
    g.events.clear();
    g.updateChoir();
    CHECK(g.pursuit.door==0 && !g.pursuit.visible);
    const auto pos=g.choir.pos;
    const int opens=g.pursuit.batterUntil;
    CHECK(opens==g.time+144);
    while(g.time<opens) {
        CHECK(!open(g.bits,0) && dist(g.choir.pos,pos)==0 && g.a[0].hp==maxHealth);
        ++g.time;g.updateChoir();
    }
    CHECK(open(g.bits,0) && !g.bits.aperture(0));
    CHECK(std::count_if(g.events.begin(),g.events.end(),[](const Event &e){return e.kind==Sound::DoorBatter;})==2);
    for(int j=0;j<40;++j){++g.time;g.slideDoors();g.updateChoir();}
    CHECK(g.pursuit.door<0 && g.pursuit.visible && g.choir.pos.z>pos.z);
    // A runner hiding behind another wall should not pull the boss to
    // their current position or make it open an unrelated door.
    g.bits=WorldState(0,area);
    place(g,pos,C::Hunt);g.pursuit.goal=pos+Vec{1,0};
    g.updateChoir();
    CHECK(g.pursuit.door<0 && !g.pursuit.visible);
}
void rushAndEscape() {
    Game g;
    deploy(g);
    // Open tramway down the centre of Spindle.
    auto &c=g.choir;
    auto &v=g.a[0];
    v.pos={0,5};
    place(g,{0,-5},C::Hunt);
    g.updateChoir();
    CHECK(c.stage==C::Gather);
    for(int j=0;j<C::windup;++j){++g.time;g.updateChoir();}
    CHECK(c.stage==C::Rush && dist(c.pos,{0,-5})<.01f);
    v.pos={4,5};
    int stride=0;
    while(c.stage==C::Rush) {
        auto prev=c.pos;
        ++g.time;g.updateChoir();
        CHECK(dist(c.pos,prev)<=C::dash*tick+.001f);
        CHECK(!blocked(c.pos,g.bits));
        CHECK(++stride<C::charge+2);
    }
    CHECK(c.stage==C::Winded && !g.held(0) && stride>7);
    Vec miss=c.pos;
    v.pos=c.pos+Vec{0,1};
    for(int j=0;j<C::fatigue-1;++j) {
        ++g.time;g.updateChoir();
        CHECK(dist(miss,c.pos)==0 && c.stage==C::Winded && !g.held(0));
    }
    snap(g);
    // A closed physical door must stop the rush even after commitment.
    auto door=world(g.bits).doors[0];
    g.bits.doors&=~1u;
    place(g,door+Vec{0,-2.31f},C::Rush);
    v.pos=door+Vec{0,1.15f};
    auto hp=v.hp;
    for(int i=0;i<24;i++) {++g.time;g.updateChoir();}
    CHECK(c.stage==C::Winded && c.pos.z<door.z && v.hp==hp);
    CHECK(!g.held(0));
}
void wavesAndGrab() {
    Game g;
    deploy(g,0,2);
    auto &v=g.a[0],&b=g.a[1];
    const auto gate=world(g.bits).doors[0];
    g.bits.doors&=~1u;
    v.pos=gate+Vec{0,2};
    b.pos=gate+Vec{0,-6};
    place(g,gate+Vec{0,-2},C::Winded);
    auto &c=g.choir;
    c.origin=c.pos;c.waveAt=g.time;
    // Same-distance listeners on opposite sides of a closed gate.
    float before=v.hp,other=b.hp;
    CHECK(!clear(v.pos,c.pos,g.bits) && clear(b.pos,c.pos,g.bits));
    for(int j=0;j<18;++j) {++g.time;g.updateChoir();}
    CHECK(v.hp==before && b.hp<other && g.reports[1].total()<14);
    float after=b.hp;
    g.bits.doors|=1;
    for(int j=0;j<47;++j) {++g.time;g.updateChoir();}
    CHECK(c.ring(g.time)<0 && b.hp==after && v.hp==before);
    v.pos={0,-1.25f};b.pos={-45,30};
    place(g,{0,-3},C::Hunt);
    int beast=livingHollow(g,{5,-1.5f});
    g.updateChoir();
    CHECK(c.stage==C::Swipe && !g.held(0));
    CHECK(dist(g.bots[beast].goal,c.pos)<.1f && g.bots[beast].alert);
    for(int j=0;j<C::reach;++j){++g.time;g.updateChoir();}
    CHECK(c.holds(0) && c.stage==C::Hold && v.hp>0);
    CHECK(!g.command(0,{Op::Inspect,0}));
    snap(g);
    float initial=g.reports[0].total();
    for(int i=0;i<C::grip;i++) {
        ++g.time;g.updateChoir();
        CHECK(v.jump>=0 && v.jump<1.5f && g.held(0));
        if(i%6==0)snap(g);
    }
    CHECK(c.stage==C::Toss && v.hp>0 && g.reports[0].total()>=initial+47);
    Vec from=v.pos;
    for(int i=0;i<C::flight;i++) {
        ++g.time;g.updateChoir();
        CHECK(v.jump>=0 && v.jump<1.5f && dist(v.pos,from)<6.1f);
        if(i%5==0)snap(g);
    }
    CHECK(c.stage==C::Recover && !c.holds(0) && v.jump==0 && v.pos.x>4.2f);
    CHECK(g.p[0].stam>=48 && g.held(0) && v.fall.age()==Tumble::flight);
    for(int i=0;i<Tumble::recovery;i++) {
        CHECK(!g.command(0,{Op::Melee}) && g.held(0));
        ++g.time;g.updateChoir();
        if(i%8==0)snap(g);
    }
    CHECK(!g.held(0) && !v.fall.active());
    v.pos=c.pos+Vec{0,1.42f};
    for(int i=Tumble::recovery;i<C::respite-1;i++){++g.time;g.updateChoir();CHECK(c.stage==C::Recover);}
    snap(g);
}
void contactAndRelease() {
    Game g;
    deploy(g);
    auto &c=g.choir;
    g.a[0].pos={0,6};
    place(g,{0,0},C::Hunt);
    auto hit=g.sweep(0,{{0,6},{0,-3},1.66f,1.66f},{},g.bits);
    CHECK(hit.song && hit.target<0 && hit.trail.kind==Fx::Contact);
    g.pulseDamage(0,hit,201,Impact::Standard,Harm::Spark);
    CHECK(c.health==1199 && c.mouths()==6 && !c.singing(3));
    const auto loss=ChoirPose(c,g.time+18,g.bits);
    CHECK(loss.slack(c,3,g.time+18)>.96f && !loss.slack(c,-3,g.time+18));
    // The body can move between an input and host receipt.
    History previous{};
    previous.choir=c;
    c.pos={4,0};
    CHECK(!g.sweep(0,{{0,6},{0,-3},1.66f,1.66f},{},g.bits).song);
    CHECK(g.sweep(0,{{0,6},{0,-3},1.66f,1.66f},{},g.bits,Game::AllTargets,&previous).song);
    g.a[0].pos=c.pos+Vec{0,1.52f};
    c.captive=0;c.stage=C::Hold;
    g.a[0].jump=.92f;
    const auto count=g.loot.size();
    g.hurtChoir(0,1400);
    CHECK(!c.alive() && c.stage==C::Collapse && !g.held(0) && !g.a[0].jump);
    CHECK(g.loot.size()==count+1 && !g.loot.back().bag[HaloEye]);
    CHECK(g.user[0].horrorKills[int(HorrorKind::Choir)]==1 && g.reports[0].huntTotal()==1);
    snap(g);
    for(int i=0;i<C::decay;i++) {++g.time;g.updateChoir();}
    CHECK(c.stage==C::Gone && !c.present());
    snap(g);
}
void nested(Game &g) {
    auto &inv=g.p[0].gear;
    auto &bag=g.carried[0];
    inv.worn[Backpack-Head]=Hauler;
    inv.set(readyCount,Satchel);
    auto root=Pockets::cellKey(readyCount);
    auto child=bag.allocate();
    auto &outer=bag.nodes.try_emplace(root,Satchel).first->second;
    outer.set(0,Satchel,false,child);
    auto &inner=bag.nodes.try_emplace(child,Satchel).first->second;
    inner.set(1,RedReel);
    inv.packedKg=bag.weight();
    CHECK(inv.valid() && bag.valid(inv) && g.carries(0,RedReel));
}
void rite(int area) {
    Game g;
    deploy(g,area,2);
    auto &v=g.a[0];
    const auto &panels=cabinets[area];
    v.pos=panels[area].approach();
    place(g,{0,0},C::Roam);
    g.invocation.active=Manifestation::Choir;
    g.invocation.item=RedReel;
    g.invocation.recallAt=limit;
    g.pursuit.visible=false;
    g.invocation.signalAt=g.time+1;
    nested(g);
    ++g.time;g.relic();
    CHECK(g.invocation.signals==1 && dist(g.pursuit.goal,v.pos)<.01f);
    CHECK(g.station(0)==area && g.station(1)==-1);
    CHECK(!g.command(1,{Op::Rite,area}) && !g.command(0,{Op::Rite,2}));
    CHECK(g.command(0,{Op::Rite,area}));
    CHECK(!g.command(0,{Op::Rite,area}));
    snap(g);
    g.time+=Rite::tune-1;g.relic();
    CHECK(g.rite.owner==0 && !g.rite.seals);
    v.pos=Haunting::choir(world(g.bits).rooms[0]);
    ++g.time;g.relic();
    CHECK(!g.rite.seals && g.rite.owner<0 && g.station(0)<0);
    auto complete=[&](int at) {
        CHECK(g.station(0)==at);
        CHECK(g.command(0,{Op::Rite,at}));
        g.time+=g.rite.ticks();
        g.relic();
        CHECK(g.rite.seals&(1<<at));
        CHECK(g.rite.owner<0);
        snap(g);
    };
    for(int k:{area,1-area}) {
        v.pos=panels[k].approach();
        CHECK(!blocked(v.pos,g.bits));
        complete(k);
        CHECK(!g.command(0,{Op::Rite,k}));
        CHECK(g.carries(0,RedReel));
    }
    CHECK(g.rite.seals==3 && g.choir.alive());
    v.pos=Haunting::choir(world(g.bits).rooms[0]);
    CHECK(!blocked(v.pos,g.bits));
    auto count=g.loot.size();
    complete(2);
    CHECK(g.choir.stage==C::Appeased && !g.choir.health && g.rite.seals==7);
    CHECK(!g.carries(0,RedReel) && g.loot.size()==count+1);
    CHECK(g.loot.back().bag[Pearl] && !g.loot.back().bag[ChoirLarynx] && !g.loot.back().bag[ChoirReed]);
    CHECK(!g.user[0].horrorKills[int(HorrorKind::Choir)] && !g.reports[0].huntTotal());
    CHECK(g.carried[0].valid(g.p[0].gear));
    CHECK(!g.command(0,{Op::Rite,2}));
    g.settle(0,true);
    CHECK(g.user[0].valid());
}
void cabinetCall() {
    Game g;
    deploy(g);
    place(g,{0,-5},C::Roam);
    nested(g);
    g.a[0].pos={0,54};
    g.a[0].yaw=0;
    g.choir.health=703;
    g.invocation.item=RedReel;
    g.invocation.signalAt=g.time;
    g.invocation.active=Manifestation::Choir;
    g.pursuit.visible=false;
    g.invocation.recallAt=g.time;
    for(int j=0;j<40 && g.choir.stage==C::Roam;++j) {
        g.relic();
        g.time+=240;
    }
    CHECK(g.choir.stage==C::Hunt && g.choir.health==703);
    CHECK(g.choir.pos.z<g.a[0].pos.z && dist(g.choir.pos,g.a[0].pos)<11.f);
    CHECK(clear(g.choir.pos,g.a[0].pos,g.bits) && !g.choir.waveAt);
    CHECK(!g.recall(0));
    CHECK(g.choir.callAt);
    g.settle(0,true);
    CHECK(g.user[0].valid() && g.user[0].stored.contains(Cassette));
}
void audio(const string &assets) {
    Mixer m(assets,false);
    CHECK(m.readTelephones(assets+"telephone.dcl"));
    for(int i=0;i<handset::Count;i++)CHECK(m.phoneBank[i].size()==handset::lengths[i]);
    Game g;
    deploy(g);
    g.time=exchanges[0][0].first;
    approach(g,0);
    auto &v=g.a[0];
    auto listen=[&](int id) {
        m.ambience(v,g.p[0],g.time,id,g.bits,g.switchboard);
    };
    auto voice=[&]() -> const Mixer::Voice* {
        for(auto &a:m.voices)if(a.data && a.receiver==0 && !a.fade)return &a;
        return nullptr;
    };
    listen(0);
    g.connect(0,0,handset::Shift);
    CHECK(g.events.back().kind==Sound::Clink && &m.sampleFor(g.events.back())==&m.receiverClicks[0]);
    for(auto &click:m.receiverClicks) {
        float peak=0;
        for(float x:click)peak=std::max(peak,std::abs(x));
        CHECK(peak>.23f && peak<1.12f && std::abs(click.back())<.002f);
    }
    listen(0);
    CHECK(!voice() && g.switchboard.carried(0,g.time));
    CHECK(!g.command(0,{Op::Melee}) && !g.command(0,{Op::Holster}));
    g.time+=Connection::lift;
    listen(0);listen(0);
    CHECK(voice() && voice()->r>voice()->l && voice()->route<0);
    float local=voice()->r;
    int count=0;
    for(auto &v:m.voices)if(v.data && v.receiver==0)++count;
    CHECK(count==1);
    vector<float> stream(2*4096);
    m.mix(stream.data(),4096);
    float progress=voice()->cursor;
    CHECK(progress>655 && progress<690);
    listen(0);
    CHECK(voice()->cursor==progress);
    CHECK(g.command(0,{Op::Answer,0}));
    listen(0);
    CHECK(!voice() && g.switchboard.carried(0,g.time));
    CHECK(g.switchboard.lines[0].raised(g.time)==1);
    snap(g);
    g.time+=Connection::lower;g.phones();
    CHECK(!g.switchboard.carried(0,g.time));
    CHECK(g.events.back().kind==Sound::Clink && &m.sampleFor(g.events.back())==&m.receiverClicks[1]);
    m.mix(stream.data(),4096);
    g.time+=700;
    g.connect(0,0,handset::Mercy);
    g.time+=Connection::lift+60;
    listen(1);
    CHECK(voice() && voice()->route>=0 && voice()->r<local*.42f && voice()->cursor>7710);
    g.hangup(0,false);
    listen(1);
    CHECK(!voice());
    g.connect(0,0,handset::Scream);
    v.pos={0,25};
    listen(1);
    CHECK(!voice());
}
// A simple scavenging circuit. Issue legal forward movement commands
// through the same navigation graph as the AI, stop to search each box.
struct Forage {
    vector<Vec> path;
    std::bitset<lootLimit> tried;
    int site=-1,started=0,visits=0;
    void tick(Game &g) {
        auto &in=g.input[0];
        Vec here=g.a[0].pos;
        auto &v=g.p[0];
        in.z=0;
        if(v.opened>=0) {
            if(!v.searchUntil) {
                g.command(0,{Op::Close});
                ++visits;
                site=-1;
            }
            return;
        }
        if(site>=0 && g.time-started>1150)site=-1;
        const auto &places=world(g.bits).sites;
        if(site<0) {
            float nearest=1e5f;
            vector<Vec> trial;
            for(int i=0;i<int(places.size());i++) {
                auto &p=places[i];
                if(p.loose() || tried[i] || dist(here,p)>=nearest)continue;
                if(!nav::path(here,p,g.bits,trial))continue;
                nearest=dist(here,p);
                site=i;
                path=trial;
            }
            if(site<0)return;
            started=g.time;
            tried[site]=true;
        }
        if(g.reachable(0,site) && g.command(0,{Op::Inspect,site}))return;
        while(!path.empty() && dist(here,path.back())<.11f)path.pop_back();
        Vec d=(path.empty()?Vec(places[site]):path.back())-here;
        in.yaw=std::atan2(d.x,-d.z);
        in.z=1;
    }
};
// Optional longer soak, independent of the fast test suite.
void soak(int area,int target,bool forage) {
    int candidates=0,spawned=0,eligible=0,npc=0,carried=0,early=0,ordinary=0;
    vector<int> ticks;
    int losses=0;
    for(unsigned n=0;eligible<target;n++) {
        unsigned seed=0x9789ac47u+n*397u;
        if(!area && !Invocation::roll(seed,area))continue;
        Game g(seed);
        CHECK(g.selectDistrict(area));
        ++candidates;
        if(!g.invocation.remaining) {
            // Selecting another district can consume a different draw on a
            // later revision of the simulation. Count actual host decisions.
            ++ordinary;
            if(candidates>int(50*target))throw std::runtime_error("no eligible raids");
            continue;
        }
        ++eligible;
        CHECK(g.command(0,{Op::Deploy}));
        Forage route;
        while(g.live() && !g.choir.present() && g.time<limit) {
            if(forage)route.tick(g);
            g.step();
            g.events.clear();g.effects.clear();
        }
        if(!g.live())++losses;
        if(!g.choir.present())continue;
        ++spawned;ticks.push_back(g.time);
        const auto &c=g.choir;
        int id=g.pursuit.quarry;
        if(id>=firstScav)++npc;
        if(g.carries(id,RedReel))++carried;
        if(g.time<900)++early;
        CHECK((id>=firstScav || (forage && id==0)) && !blocked(c.pos,g.bits,.59f));
        snap(g);
        if(eligible%64==0)std::cout<<area<<"  "<<eligible<<"/"<<target<<"  triggered "<<spawned<<std::endl;
    }
    std::sort(ticks.begin(),ticks.end());
    int median=ticks.empty()?0:ticks[ticks.size()/2];
    std::cout<<"district "<<area<<" eligible "<<eligible<<" triggered "<<spawned<<" NPC "<<npc
             <<" picked up "<<carried<<" first 15s "<<early<<" median seconds "<<median/60.f
             <<" lost contact "<<losses<<" skipped "<<ordinary<<std::endl;
}
}
int main(int argc,char **argv) {
    try {
        if(argc>2 && (string(argv[1])=="--raids" || string(argv[1])=="--forage")) {
            soak(std::stoi(argv[2]),argc>3?std::stoi(argv[3]):16,string(argv[1])=="--forage");
            return 0;
        }
        rolls();
        for(int area=0;area<2;area++) {receivers(area);refusal(area);connection(area);rite(area);closedThreshold(area);}
        search();discoveryBell();cabinetCall();audio(argc>1?argv[1]:"assets/");
        rushAndEscape();wavesAndGrab();contactAndRelease();
        std::cout<<"Choir encounter and secret interactions passed.\n";
    } catch(std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
