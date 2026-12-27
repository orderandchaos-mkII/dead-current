#include "district-activity.hpp"
#include "audio.hpp"
#include "navigation.hpp"
#ifdef DC_HIGHCROSS
#include "highcross-routes.hpp"
#endif
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(e) do { if (!(e)) throw std::runtime_error(std::to_string(__LINE__)+" " #e); } while (false)

namespace {
// A full district, a normal deployment and no return fire. An observer outside
// the map can't tell us what actually crossed a player's line of sight.
void opening(int area) {
    static_assert(militiaStart==600);
    auto game=std::make_unique<Game>(789);
    auto &g=*game;
    CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));
    int id=clients;
    while(id<firstVisitor && !g.relief.opening[id])++id;
    CHECK(id<firstVisitor);
    const auto post=g.bots[id].home;
    while(g.time<militiaStart-1){
        g.step();
        CHECK(g.live());
        for(int j=clients;j<firstVisitor;j++)CHECK(g.a[j].faction!=1 || g.a[j].hp<=0);
    }
    // The last client can keep a post empty even if the host cannot see it.
    auto &observer=g.a[clients-1];
    observer.hp=100;
    observer.pos=post;
    // Both candidates can be screened out on tick 600. Observe the entire
    // first pass and check each arrival before the next patrol step.
    int stationed=0;
    for(int t=0;t<firstShift;++t){
        const auto reserved=g.relief.opening;
        g.step();
        CHECK(g.time==militiaStart+t && !g.a[id].hp && g.relief.opening[id]);
        int posts=0,circuits=0;
        for(int j=clients;j<firstVisitor;j++)if(reserved[j] && !g.relief.opening[j]){
            if(j<patrolStart)++posts;
            else ++circuits;
            ++stationed;
            CHECK(g.a[j].hp>0 && g.a[j].faction==1);
            CHECK(dist(g.a[j].pos,post)>=40);
            CHECK(dist(g.a[j].pos,g.a[0].pos)>=40);
        }
        CHECK(posts<=1 && circuits<=1);
    }
    CHECK(stationed>0 && !g.relief.arrived);
    observer.hp=0;
    for(int i=0;i<actors;i++)g.a[i].hp=0;
    g.time=g.bots[id].dutyAt;
    g.musterWatch();
    CHECK(g.a[id].hp==65 && !g.relief.opening[id] && g.bots[id].dutyAt==0);
    g.reset();
    CHECK(int(g.relief.opening.count())==activity::plan(g.bits.district).guards() && g.relief.musterAt==militiaStart);
}
int checkApproaches(int area,bool skirt=false) {
    int runs=0,saw=0,heard=0,exchanges=0;
    std::bitset<clients> starts;
    // A dozen runs made one uncommon opening decide the encounter rate.
    // Sample eight rolls per spawn on average and cover every entry.
    constexpr int sampleSize=clients*8;
    for (int seed=0;seed<128 && (runs<sampleSize || !starts.all());seed++) {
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
#ifdef DC_HIGHCROSS
        if(area==mapSize::highcross) {
            CHECK(highcrossStudy::trace(slot,skirt,g.bits,path));
        } else
#endif
        {
            CHECK(nav::path(ear.pos,world(g.bits).spawns[(slot+3)%clients],g.bits,path));
        }
        bool seen=false,fight=false,audible=false;
        for (int t=0;t<militiaStart+45*60 && g.live();t++) {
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
            g.events.clear();
            g.effects.clear();
            if (t>=6*60 && seen && audible) break;
        }
        saw+=seen;
        exchanges+=fight;
        heard+=audible;
    }
    std::cout<<districts[area].name<<(skirt?" service roads":"")<<" / "<<runs<<" openings, "<<saw<<" patrol sightings, "
             <<exchanges<<" militia-rival fights, "<<heard<<" carried to the player\n";
    CHECK(starts.all());
    if(!skirt)CHECK(saw*3>=runs*2);
    CHECK(exchanges*3>=runs*2);
    CHECK(heard*3>=runs);
    return saw;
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
    Event e{d.spawns[2],.87f,Sound::Pulse,clients,Road,0,0,3};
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
    for (int k=0;k<districtCount;k++) {
        opening(k);
        [[maybe_unused]] const int direct=checkApproaches(k);
#ifdef DC_HIGHCROSS
        // The same firefights should still carry across the street, but
        // following the service roads should expose fewer patrols.
        if(k==mapSize::highcross)CHECK(3*checkApproaches(k,true)<=2*direct);
#endif
    }
} catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
