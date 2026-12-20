#include "navigation.hpp"
#include "field-lanes.hpp"
#include "net.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace {
using V=Visitor;
const char *common[]={"Rasp","Venin","Halo","Canker"};
#define CHECK(test) do { if(!(test)) throw std::runtime_error(std::to_string(__LINE__)+" " #test); }while(false)

// A long stretch of street in each production district. Remove
// bystanders before the trial, then drive the actual simulation with input.
void prepare(Game &g,int area) {
    CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));
    g.night=false;
    g.events.clear();
    g.encounter={};
    for (int i=clients;i<actors;i++) {g.a[i]={};g.bots[i]={};}
    g.nextRival=g.relief.checkAt=limit;
    g.a[0].yaw=g.input[0].yaw=-pi*.5f;
}
Vec street(int area) {return field::chase[area];}
void spawn(Game &g,int id,int kind,Vec base) {
    auto &v=g.a[id];
    v.faction=2;v.hp=255;v.pos=base;v.yaw=pi*.5f;
    v.look=kind<4?kind<<4:((kind-4)<<4)|8;
    auto &b=g.bots[id];
    b.home=b.goal=base;
    b.until=400;
    if (kind>=4) {
        g.encounter[id-firstVisitor].start=base;
        if (v.visitor()==V::Moth || v.visitor()==V::Negative) {
            g.a[0].look|=8;
            g.p[0].torch=1;
        }
        if (v.visitor()==V::Kiln) g.seepUntil[0]=500;
        g.provoke(id,0,g.a[0].pos);
    }
}
enum class Run { Stand, Back, Break, Cross, Brake, Sprint };
struct Result {int warning=0,strike=0,hit=0;bool fork=false;};
Result attempt(const Game &seed,int kind,float range,Run how) {
    auto simulation=std::make_unique<Game>(seed);
    Game &g=*simulation;
    const Vec base=street(g.bits.district);
    const int id=kind<4 ? clients:firstVisitor;
    auto &q=g.a[0], &v=g.a[id];
    auto &in=g.input[0];
    q.pos=base+Vec{range,0};
    spawn(g,id,kind,base);
    CHECK(!blocked(q.pos,g.bits) && !blocked(base,g.bits) && clear(base,q.pos,g.bits));
    if (how==Run::Cross || how==Run::Brake) in.x=1;
    else if (how!=Run::Stand) in.z=-1;
    if (how==Run::Sprint) in.sprint=1;
    Result r;
    Vec locked;
    while (g.time<360) {
        if (r.warning && g.time==r.warning+12) {
            if (how==Run::Break) {
                in.z=0;
                if (v.visitor()!=V::Bell) {in.x=1;in.sprint=1;}
            }
            if (how==Run::Brake) in.x=0;
        }
        if (v.visitor()==V::Bell && how==Run::Break && r.strike &&
            (g.time==r.strike+4 || g.time==r.strike+4+threat::bellPeriod))
            CHECK(g.command(0,{Action::Jump}));
        g.step();
        if (v.action()==Gesture::Coil) {
            if (!r.warning) {
                r.warning=g.time;
                r.fork=kind==Venin && (v.look&1);
                locked=g.bots[id].aim;
            } else if (kind<4) {
                CHECK(dist(locked,g.bots[id].aim)<.0001f);
            }
        }
        if (!r.strike && v.action()==Gesture::Strike) r.strike=g.time;
        if (q.hp<maxHealth) { r.hit=g.time; break; }
        if (r.strike) {
            if (kind>=4 || kind==Rasp) {
                if (v.action()==Gesture::Land) break;
            } else if (g.bolts[0].impact && (!r.fork || g.bolts[1].impact)) break;
        }
    }
    return r;
}
void pairsAndPools(Game &g) {
    const Vec base=street(g.bits.district);
    auto &q=g.a[0];
    q.pos=base+Vec{9.f,0};
    spawn(g,clients,Venin,base);
    spawn(g,clients+1,Halo,base+Vec{0,1.7f});
    int first=0,second=0;
    while(g.time<65) {
        g.step();
        if (!first && g.bots[clients].release) first=g.time;
        if (!second && g.bots[clients+1].release) second=g.time;
    }
    CHECK(first && second && std::abs(first-second)>=tellSpacing);
    while (g.time<100) g.step();
    CHECK(dist(g.a[clients].pos,base)>1.f);
    // A witness that loses line of sight cannot reuse motion after
    // reacquisition or apply it to the next person.
    SightTrack observation;
    CHECK(!observation.observe(0,1,base));
    CHECK(observation.observe(3,1,base+Vec{.15f,0}) && observation.pace.len()>2.9f);
    CHECK(!observation.observe(6,2,base) && !observation.pace.len());
    CHECK(!observation.observe(13,2,base+Vec{.2f,0}) && !observation.pace.len());
}
void puddle(Game &g) {
    auto &q=g.a[0];
    q.pos=street(g.bits.district);
    g.time=80;
    // A double pool, an early jump and leaving the edge. No second
    // creature can deal a duplicate burn on the same pulse.
    for (int i=0;i<2;i++)
        g.bolts[i]={q.pos,q.pos,1,.035f,60,80,80,int8_t(clients+i),Canker};
    g.hazards();
    CHECK(q.hp==maxHealth && g.p[0].slick);
    g.time+=bilePulse;
    q.jump=.32f;
    g.hazards();
    CHECK(q.hp==maxHealth);
    q.jump=0;
    g.time+=15;
    g.hazards();
    CHECK(q.hp==maxHealth-5);
    g.time+=bilePulse;
    q.pos.x+=poolRadius+.1f;
    g.hazards();
    CHECK(q.hp==maxHealth-5);
}
void tide(Game &g,bool dodge) {
    using H=Haunting;
    g.haunt.breach=street(g.bits.district);
    g.haunt.breachAt=g.time;
    g.a[0].pos=g.haunt.breach+Vec{6,0};
    while (g.time<H::commit-15) g.step();
    g.input[0].z=-1;
    while (g.time<H::commit) g.step();
    auto &h=g.haunt;
    CHECK(h.leapAt && dist(h.jaws(),g.a[0].pos)>2.f);
    const Vec at=h.jaws();
    while(g.time<H::commit+H::bite) {
        if (dodge && g.time==H::commit+12) {
            g.input[0].z=0;g.input[0].x=1;
        }
        g.step();
    }
    CHECK(h.holds(0)!=dodge && dist(at,h.jaws())<.01f);
}
void openings(const Game &seed) {
    constexpr float original[]={8,19,29,21};
    for (int k=0;k<4;k++) {
        // Old reach, new reach and an up-close challenge. All tests start
        // facing the animal. A deliberate break follows the cue by 200 ms.
        const float ranges[]={5.5f,.88f*original[k],.88f*attackReach[k]};
        for (int n=0;n<(k==Rasp ? 2:3);n++) {
            const float d=ranges[n];
            auto stand=attempt(seed,k,d,Run::Stand);
            auto back=attempt(seed,k,d,Run::Back);
            auto dodge=attempt(seed,k,d,Run::Break);
            std::cout<<common[k]<<" "<<d<<"m / still, retreat, break "<<stand.hit<<" "
                     <<back.hit<<" "<<dodge.hit<<"\n";
            CHECK(stand.hit && back.hit && !dodge.hit);
            for (auto r:{stand,back,dodge})
                CHECK(r.warning && r.strike==r.warning+tellTicks[k] && (!r.hit || r.hit>=r.strike));
        }
    }
    for (int i=0;i<visitorCount;i++) {
        auto back=attempt(seed,4+i,5.5f,Run::Back);
        auto dodge=attempt(seed,4+i,5.5f,Run::Break);
        std::cout<<profile(V(i)).name<<" / retreat, break "<<back.hit<<" "<<dodge.hit<<"\n";
        CHECK(back.warning && back.hit && dodge.warning && dodge.strike && !dodge.hit);
    }
    int splitHits=0;
    for (int metres=6;metres<=20;metres++) {
        const auto across=attempt(seed,Venin,float(metres),Run::Cross);
        const auto brake=attempt(seed,Venin,float(metres),Run::Brake);
        CHECK(across.fork && brake.fork && !brake.hit);
        splitHits+=across.hit>0;
    }
    // A change in footing after commitment can spoil a good lead.
    std::cout<<"Venin continuous strafe "<<splitHits<<"/15, stop 0/15\n";
    CHECK(splitHits>=11);

}
}
int main() try {
    for (int d=0;d<districtCount;d++) {
        Game seed(882);
        prepare(seed,d);
        std::cout<<districts[d].name<<" / "<<seed.p[0].load()<<" kg\n";
        openings(seed);
        auto copy=[&]{return std::make_unique<Game>(seed);};
        pairsAndPools(*copy());
        puddle(*copy());
        tide(*copy(),false);
        tide(*copy(),true);
    }
} catch (const std::exception &e) {
    std::cerr<<e.what()<<"\n";
    return 1;
}
