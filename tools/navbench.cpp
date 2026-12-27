// Measure real map queries with deterministic start/end pairs. Run a
// release build. The path replay and full simulation are timed separately.
#include "game.hpp"
#include "navigation.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace dc;

namespace {
using Clock=std::chrono::steady_clock;
struct Distribution {
    std::vector<double> elapsed;
    void stop(Clock::time_point t) {
        elapsed.push_back(std::chrono::duration<double,std::micro>(Clock::now()-t).count());
    }
    void show(const char *label) {
        std::sort(elapsed.begin(),elapsed.end());
        auto p=[&](int n){return elapsed[(elapsed.size()-1)*n/100];};
        std::printf("  %s / %zu calls, us p50 %.2f p95 %.2f p99 %.2f max %.2f\n",
                    label,elapsed.size(),p(50),p(95),p(99),elapsed.back());
    }
};
// A random point near a door can fit behind furniture without any way
// in or out. Report it as a failed query even when four overlapping
// expanded footprints prove the starting pocket is sealed.
bool enclosed(Vec p,WorldState bits) {
    struct Box {float l,r,t,b;};
    Box left{},right{},top{},bottom{};
    left.r=top.b=-1e6f;right.l=bottom.t=1e6f;
    for(const auto &w:world(bits).blocks)if(!w.y) {
        const float x=w.w*.5f+.359f,z=w.d*.5f+.359f;
        Box b{w.x-x,w.x+x,w.z-z,w.z+z};
        if(b.t<p.z && p.z<b.b){
            if(b.r<p.x && b.r>left.r)left=b;
            if(b.l>p.x && b.l<right.l)right=b;
        }
        if(b.l<p.x && p.x<b.r){
            if(b.b<p.z && b.b>top.b)top=b;
            if(b.t>p.z && b.t<bottom.t)bottom=b;
        }
    }
    return std::max(left.t,right.t)<top.b && std::min(left.b,right.b)>bottom.t &&
           std::max(top.l,bottom.l)<left.r && std::min(top.r,bottom.r)>right.l;
}
void paths(int area,int count) {
    auto load=Clock::now();
    WorldState bits{0x3fff,uint8_t(area)};
    nav::prepare(bits);
    const double build=std::chrono::duration<double,std::milli>(Clock::now()-load).count();
    Game g(0x5531u);
    g.selectDistrict(area);
    const auto &map=world(g.bits);
    std::mt19937 random(1986);
    g.bits.doors=0x3fff;
    auto point=[&] {
        for (;;) {
            // Sample the complete street network on live districts.
            // The old +/-80 m square barely covered the central crossing.
#ifdef DC_FULL_DISTRICTS
            const auto &routes=trial::layout(area).routes;
            const auto &line=routes[random()%routes.size()];
            Vec p=line.a+(line.b-line.a)*(float(random()%1001)/1000.f);
#else
            Vec p{(int(random()%16100)-8050)*.01f,(int(random()%16100)-8050)*.01f};
#endif
            if (!blocked(p,g.bits,.53f)) return p;
        }
    };
    int rejected=0,sealed=0,stuck=0,exact=0,arrived=0,bends=0;
    double length=0,direct=0;
    Distribution watch,patrol;
    vector<Vec> path;
    std::printf("%s / prepare graph %.2f ms\n",map.name,build);
    auto usage=nav::stats(g.bits);
    auto heavy=nav::stats(g.bits,.71f);
    std::printf("  Heavy / %zu nodes, %zu undirected links, %zu KiB\n",heavy.nodes,heavy.links,heavy.bytes/1024);
    std::printf("  %zu nodes, %zu undirected links, %zu KiB\n",usage.nodes,usage.links,usage.bytes/1024);
    for(int i=0;i<count;i++) {
        // Open map, no danger zones. Include long journeys, short
        // approaches to a doorway, a crossing, and an exit from a spawn.
        Vec from=point(),to=point();
        if(i%4==1) {
            const Vec door=map.doors[(i/4)%map.doors.size()];
            to=door;
            for(int j=0;j<32;j++) {
                Vec nearby=door+front(float(random()%628)*.01f)*(3+(random()%160)*.1f);
                if (!blocked(nearby,g.bits,.54f)){from=nearby;break;}
            }
        }
        if(i%4==2) to=passages(g.bits)[(i/4)%passages(g.bits).size()];
        if(i%4==3) {from=map.spawns[(i/4)%map.spawns.size()];to=map.exits[(i/4/map.spawns.size())%4];}
        auto t=Clock::now();
        bool valid=g.dutyRoute(from,to,path,false);
        watch.stop(t);
        if (!valid || path.empty()) {
            const bool boxed=enclosed(from,g.bits);
            sealed+=boxed;
            if (++rejected<=8)
                std::fprintf(stderr,"%s pair %d: no route (%.4f,%.4f) to (%.4f,%.4f), blocked %d,%d%s\n",
                    map.name,i,from.x,from.z,to.x,to.z,blocked(from,g.bits),blocked(to,g.bits),
                    boxed?", sealed start":"");
            continue;
        }
        Vec at=from;
        float metres=0;
        for (auto it=path.rbegin();it!=path.rend();++it) {
            const float span=dist(at,*it);
            metres+=span;
            for(int k=0;k<int(span/.043f)+10;k++) {
                Vec off=*it-at;
                if(off.len()<.026f)break; // Same corner tolerance as steer().
                move(at,off*std::min(1.f,.052f/off.len()),g.bits);
            }
            if(dist(at,*it)>.08f)break;
        }
        if(dist(at,to)>1.7f){
            if(++stuck<=8)
                std::fprintf(stderr,"%s pair %d: stalled (%.4f,%.4f) to (%.4f,%.4f) at (%.4f,%.4f)\n",
                    map.name,i,from.x,from.z,to.x,to.z,at.x,at.z);
            continue;
        }
        exact+=dist(at,to)<.09f;
        ++arrived;
        bends+=int(path.size())-1;
        length+=metres+dist(at,to);
        direct+=dist(from,to);
        t=Clock::now();
        g.dutyRoute(from,to,path,true);
        patrol.stop(t);
    }
    std::printf("  %d pairs, %d no path, %d stalled, %d within 1.7m, %d within 9cm, %.2f bends, %.2f x direct\n",
                count,rejected,stuck,arrived,exact,float(bends)/std::max(1,arrived),length/std::max(1.,direct));
    if(sealed)std::printf("  %d of %d rejected pairs start in enclosed pockets\n",sealed,rejected);
    watch.show("route");
    if(!patrol.elapsed.empty())patrol.show("avoid nests");
}
void ticks(int area,int runs) {
    Distribution sim;
    int over=0,above=0;
    int worstSeed=0,worstTick=0;
    double worst=0;
    for(int i=0;i<runs;i++) {
        Game g(i);
        g.selectDistrict(area);g.night=i%2;
        g.command(0,{Action::Deploy});
        g.a[0].pos={-440,-450};
        for(int k=0;k<limit-1 && g.live();k++) {
            auto t=Clock::now();
            g.step();
            sim.stop(t);
            if(sim.elapsed.back()>worst){worst=sim.elapsed.back();worstSeed=i;worstTick=g.time;}
            over+=sim.elapsed.back()>1000./60*1000;
            above+=sim.elapsed.back()>2000;
            g.effects.clear();g.events.clear();
        }
    }
    sim.show("authority");
    std::printf("  %d ticks over 2ms, %d over 1/60s, slowest seed %d tick %d\n",
                above,over,worstSeed,worstTick);
}
}
int main(int argc,char **argv) {
    const int count=argc>1?std::atoi(argv[1]):1024, runs=argc>2?std::atoi(argv[2]):2;
    if (count<1 || count>50000 || runs<0 || runs>128) return 2;
    for(int d=0;d<districtCount;d++) {
        paths(d,count);
        if(runs)ticks(d,runs);
        std::fflush(stdout);
    }
}
