#include "net.hpp"
#include "return-fixture.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace dc;
namespace {
#define REQUIRE(x) do { if(!(x)) throw std::runtime_error(std::to_string(__LINE__)+" " #x); } while(false)
using Raid=std::unique_ptr<Game>;

Raid begin(int area,int k,int players=1) {
    auto raid=std::make_unique<Game>(216);
    auto &g=*raid;
    REQUIRE(g.selectDistrict(area));
    for(int id=0;id<players;id++) {
        REQUIRE(g.command(id,{Action::Deploy}));
        if(k<Portal::lift)g.p[id].exits=1<<k;
    }
    if(k==Portal::lift){
        g.switchboard.liftUntil=g.time+Exchange::liftTicks;
        g.bits.liftTravel=44;
    }
    g.nextRival=limit;
    for(int n=clients;n<actors;n++)g.a[n].hp=0;
    return raid;
}
void steps(Game &g,int n){while(n-->0)g.step();}
void atEveryDoor(int area,int k){
    auto raid=begin(area,k);
    Game &g=*raid;
    auto &b=g.p[0];
    auto &v=g.a[0];
    const auto centre=g.aperture(k);
    const bool lift=k==Portal::lift;
    const auto start=returnTest::approach(centre,g.bits,lift);
    v.pos=start;
    if(!lift) {
        const auto &e=world(g.bits).exits[k];
        for(float z:{-1.f,1.f}) {
            REQUIRE(e.contains(e+Vec{0,z*(Portal::reach-.01f)}));
            REQUIRE(!e.contains(e+Vec{0,z*(Portal::reach+.01f)}));
            for(float x:{-.78f,0.f,.78f})for(float d=0;d<3.65f;d+=.17f)
                REQUIRE(!blocked(e+Vec{x,z*d},g.bits));
        }
        // The controls must be real cover, the central lane navigable.
        for(float side:{-1.f,1.f})REQUIRE(blocked(e+Vec{side*2.755f,0},g.bits));
    }
    steps(g,83);
    REQUIRE(b.portal.ticks==83 && b.portal.station==k && !b.result);
    if(lift){
        g.switchboard.liftUntil=g.time+1;
        g.step();
        REQUIRE(!b.portal.ticks && b.portal.collapse && !b.result);
        g.switchboard.liftUntil=g.time+Exchange::liftTicks;
    }else{
        v.pos=centre+(start-centre)*1.82f;
        g.step();
        REQUIRE(!b.portal.ticks && b.portal.collapse && !b.result);
        REQUIRE(g.events.back().kind==Sound::PortalFade);
        steps(g,29);
        REQUIRE(!b.portal.collapse && b.portal.station<0);
        v.pos=start;
    }
    steps(g,Portal::duration-1);
    REQUIRE(!b.portal.open() && b.portal.ticks==239 && !b.result);
    g.step();
    REQUIRE(b.portal.open() && !b.result && g.events.back().kind==Sound::PortalOpen);
    steps(g,61);
    REQUIRE(b.portal.open() && !b.result && v.hp==maxHealth);
    REQUIRE(g.command(0,{Action::Jump}));
    steps(g,50);
    REQUIRE(b.portal.open() && !b.result && !v.jump);
    // Walk through the field without pressing jump, then use the other side.
    g.input[0]={start.z>centre.z?0.f:pi,0,0,1};
    for(int n=0;n<80 && (v.pos.z-centre.z)*(start.z-centre.z)>-.21f;n++)g.step();
    REQUIRE(b.portal.open() && !b.result && (v.pos.z-centre.z)*(start.z-centre.z)<0);
    g.input[0]={};
    steps(g,38);
    REQUIRE(b.portal.open() && !b.result);
    returnTest::cross(g);
    REQUIRE(g.reports[0].outcome==End::Extracted && g.p[0].result==1 && !b.portal.ticks);
}
void exposureAndReset(int k){
    auto raid=begin(mapSize::blackpine,k);
    auto &g=*raid;
    auto &player=g.p[0];
    auto &actor=g.a[0];
    auto centre=g.aperture(k);
    const float side=returnTest::approach(centre,g.bits,k==Portal::lift).z>centre.z?1.f:-1.f;
    auto spot=[&](float d){actor.pos=centre+Vec{0,d*side};};
    spot(Portal::danger(k)+.021f);
    steps(g,34);
    REQUIRE(actor.hp==maxHealth && player.portal.ticks==34);
    spot(Portal::danger(k)-.021f);
    g.step();
    REQUIRE(actor.hp==maxHealth-9 && player.portal.shock==27);
    steps(g,26);
    REQUIRE(actor.hp==maxHealth-9);
    g.step();
    REQUIRE(actor.hp==maxHealth-18 && player.portal.shock==27);
    spot(Portal::danger(k)+.021f);
    steps(g,Portal::duration-62);
    REQUIRE(player.portal.open() && actor.hp==maxHealth-18);
    spot(.15f);
    steps(g,35);
    REQUIRE(player.portal.open() && actor.hp==maxHealth-18 && !player.result);
    // Finishing a charge gives no grace period when leaving via the edge.
    spot(Portal::reach+.4f);
    g.step();
    REQUIRE(!player.portal.open() && player.portal.collapse==Portal::duration);
    spot(.15f);
    g.step();
    REQUIRE(player.portal.ticks==1 && !player.portal.collapse && actor.hp==maxHealth-27);
    g.reset();
    REQUIRE(!player.portal.ticks && !player.portal.collapse && !player.portal.shock &&
            player.portal.station<0 && !g.field(k,0).ticks);
}
void dangerAndReplication(){
    auto raid=begin(mapSize::highcross,0,3);
    auto &g=*raid;
    auto centre=g.aperture(0);
    g.a[0].pos=centre+Vec{0,1.42f};
    g.a[1].pos=centre+Vec{0,4.1f};
    g.a[2].pos=centre+Vec{0,-.86f};
    g.p[2].exits=2;
    auto &p=g.p[0].portal;
    steps(g,12);
    REQUIRE(!g.p[2].portal.ticks && g.a[2].hp==maxHealth-9);
    REQUIRE(g.reports[2].total()==9 && !g.p[2].health.bleeding());
    REQUIRE(g.a[0].hp==maxHealth && !g.p[1].portal.ticks);
    g.a[2].pos=centre+Vec{0,-4.f};
    g.a[1].pos=centre+Vec{0,-2.35f};
    steps(g,13);
    g.a[0].pos=centre;
    g.step();
    REQUIRE(g.a[0].hp==maxHealth-9 && p.shock==27);
    g.a[0].pos=centre+Vec{0,4.f};
    g.step();
    REQUIRE(!p.ticks && p.collapse && g.p[1].portal.ticks==15);
    REQUIRE(g.field(0,1).ticks==15);
    auto copy=std::make_unique<Game>(826);
    Snapshot snap;
    auto packet=encodeSnapshot(g,2);
    REQUIRE(decodeSnapshot(packet,snap));
    applySnapshot(snap,*copy,2);
    REQUIRE(copy->p[0].portal.collapse==p.collapse && copy->p[1].portal.ticks==15);
    REQUIRE(copy->field(0,2).ticks==15 && !copy->p[2].portal.ticks);
    g.a[0].pos=centre+Vec{0,1.9f}; g.step();
    REQUIRE(p.ticks==1 && !p.collapse);
    steps(g,224);
    REQUIRE(g.p[1].portal.open() && !p.open() && !g.field(0,0).open());
    returnTest::cross(g,1);
    REQUIRE(!g.p[0].result && g.p[1].result==1);
    REQUIRE(!Portal::crossed(0,centre,centre+Vec{1.3f,.05f},centre+Vec{1.3f,-.02f},.3f));
    REQUIRE(!Portal::crossed(0,centre,centre+Vec{0,2.4f},centre+Vec{0,-1.4f},.3f));
    REQUIRE(!Portal::crossed(0,centre,centre,centre,.53f));
    p.ticks=251;
    REQUIRE(!decodeSnapshot(encodeSnapshot(g,0),snap));
    REQUIRE(!decodeSnapshot(encodeSnapshot(g,2),snap));
}
}
int main() {
    try {
        for(int area:dc::mapSize::rotation)
            for(int k=0;k<Portal::count;++k)atEveryDoor(area,k);
        dangerAndReplication();
        exposureAndReset(2);
        exposureAndReset(Portal::lift);
        std::cout<<"12 Return Arrays and 3 lifts passed. Charge, cancellation, damage, jump and peer views verified.\n";
    } catch(const std::exception &e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
