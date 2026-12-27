#include "district-activity.hpp"
#include "audio.hpp"
#include "navigation.hpp"
#include "../tools/districts/field-journeys.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(e) do { if (!(e)) throw std::runtime_error(std::to_string(__LINE__)+" " #e); } while (false)

namespace {
// A full district, a normal deployment and no return fire. An observer outside
// the map can't tell us what actually crossed a player's line of sight.
void opening(int area) {
    static_assert(militiaStart==480 && militiaReady==900);
    auto game=std::make_unique<Game>(789);
    auto &g=*game;
    CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));
    const int last=clients-1;
    CHECK(g.command(last,{Action::Deploy}));
    int id=clients;
    while(id<firstVisitor && g.bots[id].dutyAt!=militiaStart)++id;
    CHECK(id<firstVisitor);
    const auto post=g.bots[id].home;
    while(g.time<militiaStart-1) {
        g.step();
        CHECK(g.live());
        for(int j=clients;j<firstVisitor;++j)CHECK(g.a[j].faction!=1 || g.a[j].hp<=0);
    }
    // A second player beats a patrol to its first stop. Test the
    // real simulation, including the first step after joining.
    auto &observer=g.a[last];
    observer.pos=post;
    int stationed=0;
    while(g.time<militiaReady) {
        const auto reserved=g.relief.opening;
        g.step();
        CHECK(g.live());
        int posts=0,circuits=0;
        for(int j=clients;j<firstVisitor;j++)if(reserved[j] && !g.relief.opening[j]){
            if(j<patrolStart)++posts;
            else ++circuits;
            ++stationed;
            CHECK(g.a[j].hp>0 && g.a[j].faction==1);
            for(int player:{0,last})if(g.a[player].hp>0){
                const auto &p=g.a[player];
                const Vec at=g.a[j].pos;
                CHECK(dist(at,p.pos)>=patrolClearance-.1f);
                const Ray line{p.view(),at,p.eye(g.bits),elevation(at,g.bits)+1.55f};
                CHECK(line.loss(g.bits,true)>0);
            }
        }
        CHECK(posts<=1 && circuits<=1);
        if(g.time==militiaStart)
            CHECK(g.relief.opening[id] || (g.bots[id].joining && dist(g.a[id].pos,post)>=patrolClearance-.1f));
    }
    CHECK(stationed>=firstShift && !g.relief.arrived);
    g.reset();
    CHECK(int(g.relief.opening.count())==activity::plan(g.bits.district).guards(g.raidSeed) && g.relief.musterAt==militiaStart);
}
// Compare the first approach before most of the detours rejoin the
// through streets. Then keep listening through the next neighbourhood.
struct Contacts { int approaches25, approach, total; };
Contacts checkApproaches(int area,bool skirt=false) {
    constexpr int approachEnd=55*60;
    int early=0,earlyFights=0,earlySound=0;
    vector<int> times;
    int runs=0,saw=0,heard=0,exchanges=0;
    std::bitset<journey::starts> starts;
    // A dozen runs made one uncommon opening decide the encounter rate.
    // Sample four rolls per spawn on average and cover every entry.
    constexpr int sampleSize=journey::starts*4;
    for (int seed=0;seed<512 && (runs<sampleSize || !starts.all());seed++) {
        Game g(seed);
        CHECK(g.selectDistrict(area));
        g.night=seed%3==1;
        CHECK(g.command(0,{Action::Deploy}));
        const int slot=g.p[0].spawn;
        if (runs>=sampleSize && starts[slot]) continue;
        ++runs;
        starts.set(slot);
        const Actor &ear=g.a[0];
        vector<Vec> path;
        CHECK(journey::trace(slot,skirt,g.bits,path));
        bool seen=false,fight=false,audible=false;
        int first=91*60;
        bool near=false,shots=false,reports=false;
        for (int t=0;t<90*60 && g.live();t++) {
            while (!path.empty() && dist(path.back(),ear.pos)<.09f) path.pop_back();
            if (!path.empty()) {
                const Vec delta=path.back()-ear.pos;
                g.input[0].yaw=std::atan2(delta.x,-delta.z);
                g.input[0].z=1;
            } else g.input[0].z=0;
            g.step();
            if (t<3*60) CHECK(ear.hp==maxHealth);
            if(g.time<militiaStart)
                for(int j=clients;j<firstVisitor;++j)CHECK(g.a[j].faction!=1 || g.a[j].hp<=0);
            if (!seen && t%6==0) {
                // Check the forward view and glance down side streets while
                // crossing. Restore the heading before movement and AI run.
                const float heading=ear.yaw;
                g.a[0].yaw=heading+.91f*std::sin(t*(pi/120));
                for (int j=clients;j<firstVisitor;j++) {
                    const auto &guard=g.a[j];
                    if (guard.faction!=1 || guard.hp<=0 || dist(ear.pos,guard.pos)>=60) continue;
                    if (g.exposure(0,j)>.1f) seen=true;
                }
                g.a[0].yaw=heading;
                if (g.time<militiaStart) CHECK(!seen);
                if (seen) first=g.time;
            }
            for (auto &e:g.events) {
                if (e.kind!=Sound::Pulse || e.who<clients) continue;
                const int target=g.bots[e.who].target;
                if (target<clients || (target>=firstScav)==(e.who>=firstScav) ||
                    g.a[target].faction==2 || g.a[e.who].faction==2) continue;
                fight=true;
                if (!relaySound(e,ear.pos)) continue;
                const auto paths=gunshotPaths(ear.pos,ear.yaw,e,g.bits);
                for (int i=0;i<paths.count;i++)
                    if (paths.route[i].gain*1.49f*e.volume>.035f) audible=true;
            }
            if(g.time<=approachEnd) {
                near=seen;
                shots=fight;
                reports=audible;
            }
            g.events.clear();
            g.effects.clear();
            if (t>=6*60 && seen && audible) break;
        }
        times.push_back(first);
        early+=near;
        earlyFights+=shots;
        earlySound+=reports;
        saw+=seen;
        exchanges+=fight;
        heard+=audible;
    }
    // Keep missed encounters in the denominator. Reporting a median
    // only for successful sightings would favour the quieter route.
    std::sort(times.begin(),times.end());
    auto by=[&](int t){return int(std::upper_bound(times.begin(),times.end(),t*60)-times.begin());};
    const int middle=times[(runs-1)/2];
    std::cout<<districts[area].name<<(skirt?" service roads":"")<<" / "<<runs<<" openings"
             <<" / 15, 25, 35 s: "<<by(15)<<", "<<by(25)<<", "<<by(35)
             <<" / 50% sighted by "<<(middle>90*60 ? "over 90" : std::to_string(middle/60.))<<" s"
             <<" / 55 s: "<<early<<" seen, "<<earlyFights<<" fights, "<<earlySound<<" heard"
             <<" / 90 s: "<<saw<<" patrol sightings, "
             <<exchanges<<" militia-rival fights, "<<heard<<" carried to the player\n";
    CHECK(starts.all());
    // A majority of main-road approaches see a patrol. Detours should
    // buy space early, even if they eventually reach a busy crossing.
    if(!skirt) {
        CHECK(by(25)*3>=runs);
        CHECK(early*5>=runs*3);
        CHECK(saw*3>=runs*2);
    }
    CHECK(earlyFights*2>=runs);
    CHECK(earlySound*5>=runs);
    CHECK(exchanges*3>=runs*2);
    CHECK(heard*3>=runs);
    return {by(25),early,saw};
}

// Isolate one distant gun from the weather, checking the actual playback
// time and stereo field after the listener turns during propagation.
void reports() {
    Mixer mixer("assets/",false);
    mixer.environment=0;
    WorldState bits{};
    const auto &d=world(bits);
    Actor ear{};
    ear.pos=d.spawns[0];
    Event e{d.spawns[1],.87f,Sound::Pulse,clients,Road,0,0,3};
    const float distance=dist(ear.pos,e.pos);
    CHECK(distance>143 && distance<245 && relaySound(e,ear.pos));
    const Vec delta=e.pos-ear.pos;
    ear.yaw=std::atan2(delta.x,-delta.z)-pi*.5f;
    auto p=gunshotPaths(ear.pos,ear.yaw,e,bits);
    CHECK(p.count && p.route[0].delay>=distance/343-.0001f && p.route[0].pan>.99f);
    mixer.sound(e,ear,0,bits);
    ear.yaw+=pi;
    mixer.ambience(ear,{},10,0,bits);
    vector<float> pcm(Mixer::hz*2);
    mixer.mix(pcm.data(),Mixer::hz);
    double left=0,right=0;
    int first=Mixer::hz;
    for (int i=0;i<Mixer::hz;i++) {
        left+=pcm[2*i]*pcm[2*i];
        right+=pcm[2*i+1]*pcm[2*i+1];
        if (left+right>1e-12) first=std::min(first,i);
    }
    const float arrival=p.route[0].delay*Mixer::hz;
    CHECK(first>=arrival-1 && first<arrival+100);
    CHECK(left>.002 && left>right*3);
    e.timbre=4;
    CHECK(!relaySound(e,ear.pos) && !gunshotPaths(ear.pos,ear.yaw,e,bits).count);
    e.timbre=0;
    e.kind=Sound::Step;
    CHECK(!relaySound(e,ear.pos));
    e.kind=Sound::Pulse;
    e.pos=ear.pos+front(0)*381;
    CHECK(!relaySound(e,ear.pos) && !gunshotPaths(ear.pos,ear.yaw,e,bits).count);
    e.pos=ear.pos+front(0)*12;
    CHECK(gunshotPaths(ear.pos,0,e,bits).route[0].gain==acoustics(ear.pos,0,e.pos,bits).route[0].gain);
}
}

int main() try {
    reports();
    for(int k:dc::mapSize::rotation) {
        opening(k);
        const auto direct=checkApproaches(k);
        // Compare the same seeds and endpoints on both sides of each district.
        const auto service=checkApproaches(k,true);
        CHECK(service.approaches25<direct.approaches25);
        CHECK(4*service.approach<=3*direct.approach);
        CHECK(service.total<direct.total);
    }
} catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
