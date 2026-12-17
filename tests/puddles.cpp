#include "puddles.hpp"
#include "net.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
using namespace dc;
namespace {
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(std::to_string(__LINE__)+" "+#expr); } while(false)
constexpr int lull=128, peak=2200;
void weather() {
    using namespace rainfall;
    CHECK(storm(lull).rain < storm(1800).rain);
    CHECK(storm(1800).level < storm(peak).level);
    CHECK(storm(3400).rain < storm(3000).rain && storm(3400).level > storm(1500).level);
    for (int t=0;t<4860;++t) {
        auto s=storm(t);
        CHECK(s.rain>=.3f && s.rain<=1 && s.level>=.1f && s.level<=1);
        CHECK(s.level==storm(t+4860).level);
        CHECK(std::abs(storm(t+1).level-s.level)<.001f);
    }
}
// Find a usable stretch of lane in each district that goes from dry to
// flooded. Check the CPU lookup against the exact texels sent to GL.
Vec survey(WorldState bits) {
    using namespace rainfall;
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
            if (test.len()==0 && raw>.52f && raw<.75f && !blocked(p,bits,1.2f)) test=p;
        }
    }
    std::cout<<world(bits).name<<": "<<samples<<" exposed samples, "
             <<100.f*lights/samples<<"% drizzle, "<<100.f*deep/samples<<"% storm, "
             <<100.f*road/lanes<<"% of lanes, bake "<<elapsed.count()<<" ms\n";
    CHECK(lights && deep>lights*3 && deep<samples/3 && deep>samples/25);
    CHECK(road>lanes/10 && road<lanes*2/3);
    CHECK(test.len()>0);
    for(auto start:world(bits).spawns)CHECK(surface(start,bits,peak)==ground(start,bits));
    return test;
}
void steps(int area,Vec at,int now,bool creep,bool jump=false) {
    Game g(1986);
    CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));
    for (int i=clients;i<actors;++i) g.a[i]={};
    g.events.clear();
    g.time=now-1;g.nextRival=10000;
    auto &actor=g.a[0];auto &p=g.p[0];
    actor.pos=at;actor.pose=creep?1:0;
    if(jump){actor.jump=.01f;p.vy=-1;}
    g.input[0].sprint=!creep;
    g.input[0].z=1;
    p.walk=2;
    g.step();
    const bool wet=now==peak;
    bool heard=false;
    for(auto &e:g.events)if(e.who==0 && e.kind==Sound::Step) {
        CHECK(e.floor==(wet?Waterway:Road));
        heard=true;
    }
    CHECK(heard);
    CHECK(g.haunt.present(now-g.haunt.breachAt)==(wet&&!creep));
    if(wet&&!creep) {
        CHECK(g.haunt.breachAt==now && dist(g.haunt.breach,actor.pos)<.01f);
        Snapshot s;
        CHECK(decodeSnapshot(encodeSnapshot(g,0),s));
        CHECK(s.haunt.breachAt==now);
    }
}
}
int main() {
    try {
        weather();
        for(int i=0;i<districtCount;++i) {
            auto p=survey({0,uint8_t(i)});
            steps(i,p,lull,false);steps(i,p,peak,true);
            steps(i,p,peak,false);steps(i,p,peak,false,true);
        }
    }catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
