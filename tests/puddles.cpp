#include "puddles.hpp"
#include "horror-space.hpp"
#include "weather-fixture.hpp"
#include "net.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
using namespace dc;
namespace {
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(std::to_string(__LINE__)+" "+#expr); } while(false)
constexpr int lull=128;
int peakTime(WorldState &bits) {
    auto c=weatherTest::squall(bits);
    int peak=c.start+70*60;
    CHECK(storm::sample(bits,lull,{}).rain==0);
    CHECK(storm::sample(bits,peak,{}).rain>.6f);
    CHECK(storm::sample(bits,peak,{}).level==1);
    int dry=c.end;
    while(dry<c.next().end && storm::sample(bits,dry,{}).rain>0)dry+=60;
    CHECK(dry<c.next().end && storm::sample(bits,dry,{}).level>.12f);
    CHECK(storm::sample(bits,dry+45*60,{}).level<.121f);
    return peak;
}
// Find a usable stretch of lane in each district that goes from dry to
// flooded. Check the CPU lookup against the exact texels sent to GL.
Vec survey(WorldState bits) {
    using namespace rainfall;
    const int peak=peakTime(bits);
    const auto start=std::chrono::steady_clock::now();
    const auto &field=basins(bits.district);
    const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start);
    CHECK(field.size()==side*side);
    CHECK(depth({100,0},bits.district)==0 && depth({-96,-96},bits.district)==0);
    int samples=0,lights=0,deep=0,road=0,lanes=0;
    Vec test{};
    for(int z=20;z<side-20;z+=2)for(int x=20;x<side-20;x+=2) {
        Vec p{(x+.5f)*cell-96,(z+.5f)*cell-96};
        float raw=depth(p,bits.district);
        CHECK(std::abs(raw-field[x+side*z]/255.f)<.00001f);
        const auto base=ground(p,bits), a=surface(p,bits,lull), b=surface(p,bits,peak);
        if (sheltered(p,bits)||base==Timber||base==Waterway) {
            CHECK(a==base && b==base);
            continue;
        }
        CHECK(a!=Waterway || b==Waterway);
        if(blocked(p,bits))continue;
        ++samples;lights+=a==Waterway;deep+=b==Waterway;
        if(base==Road) {
            ++lanes;road+=b==Waterway;
            if (test.len()==0 && raw>.52f && raw<.75f && nav::fits(p,bits,nav::tideBody)) test=p;
        }
    }
    std::cout<<world(bits).name<<": "<<samples<<" exposed samples, "
             <<100.f*lights/samples<<"% dry weather, "<<100.f*deep/samples<<"% storm, "
             <<100.f*road/lanes<<"% of lanes, bake "<<elapsed.count()<<" ms\n";
    CHECK(lights && deep>lights*3 && deep<samples/3 && deep>samples/25);
    CHECK(road>lanes/10 && road<lanes*2/3);
    CHECK(test.len()>0);
    for(auto start:world(bits).spawns)CHECK(surface(start,bits,peak)==ground(start,bits));
    return test;
}
void steps(int area,Vec at) {
    Game g(1986);
    CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));
    for (int i=clients;i<actors;++i) {g.a[i]={};g.bots[i]={};}
    g.nextRival=g.relief.checkAt=limit+1;
    const int peak=peakTime(g.bits);
    g.raidSeed+=area;
    auto &actor=g.a[0];auto &p=g.p[0];
    auto step=[&](int now,bool sprint,int pose=0,bool jump=false,bool tired=false,bool ads=false) {
        g.events.clear();
        g.effects.clear();
        g.time=now-1;
        actor.pos=at;actor.pose=pose;
        actor.jump=jump?.01f:0.f;
        p.vy=jump?-1.f:0.f;
        // The sampled road can be inside an extraction zone. Do not
        // finish a raid or consume rations while looping identical steps.
        p.portal={};p.food=p.water=100;
        p.walk=2;p.stam=tired?0.f:100.f;p.tired=tired;
        g.input[0].sprint=sprint;
        g.input[0].ads=ads;
        g.input[0].z=1;
        g.step();
        bool heard=false;
        for(auto &e:g.events)if(e.who==0 && e.kind==Sound::Step) {
            CHECK(e.floor==(now==peak?Waterway:Road));
            heard=true;
        }
        CHECK(heard);
    };
    step(peak,false);
    step(peak,true,1);
    step(peak,true,2);
    step(peak,true,0,true);
    step(peak,true,0,false,true);
    step(peak,true,0,false,false,true);
    step(lull,true);
    CHECK(!g.wetRun[0].count && g.haunt.breachAt<0);
    // Freeze the rainfall while repeatedly crossing the exact same surface.
    // Clear the hunt between trials to measure odds independently of cooldown.
    int raised=0;
    constexpr int trials=10000;
    for(int i=0;i<trials;i++) {
        step(peak,true);
        CHECK(g.wetRun[0].count==i+1 && g.wetRun[0].spent);
        if (g.haunt.breachAt>=0) {
            CHECK(g.haunt.breachAt==peak && dist(g.haunt.breach,actor.pos)<.01f);
            if (!raised) {
                Snapshot s;
                CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
                CHECK(s.haunt.breachAt==peak);
            }
            ++raised;
            g.haunt={};g.tideHunt={};
        }
        step(peak,true);
        CHECK(g.haunt.breachAt<0 && g.wetRun[0].count==i+1);
        step(lull,true);
        CHECK(!g.wetRun[0].spent);
    }
    std::cout<<raised<<" summons in "<<trials<<" wet sprints\n";
    CHECK(raised>=68 && raised<=136);
}
}
int main() {
    try {
        for(int i=0;i<districtCount;++i) {
            auto p=survey({0,uint8_t(i)});
            steps(i,p);
        }
    }catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
