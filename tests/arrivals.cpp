#include "dialogue.hpp"
#include "navigation.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace {
#define CHECK(x) do { if(!(x)) throw std::runtime_error(std::to_string(area)+" / seed "+std::to_string(seed)+" / line "+std::to_string(__LINE__)+" " #x); } while(false)

void openings(int area) {
    int seed=1986;
    Game g(seed);
    CHECK(g.selectDistrict(area));
    const auto &d=world(g.bits);
    CHECK(d.spawns.size()==clients && d.approaches.size()==clients);
    int lanes=0;
    for (int i=0;i<clients;i++) {
        CHECK(g.command(i,{Action::Deploy}));
        auto &v=g.a[i];
        int slot=g.p[i].spawn;
        lanes|=1<<slot;
        CHECK(!blocked(v.pos,g.bits,.59f));
        Vec to=d.approaches[slot]-v.pos;
        CHECK(to.len()>=3 && dist(front(v.yaw),to*(1.f/to.len()))<.001f);
        // An open centre line is not enough. A nearby fence or trunk
        // on either shoulder can still dominate the first camera frame.
        auto clearance=[&](const Block &wall) {
            float x=std::max(0.f,std::abs(wall.x-v.pos.x)-wall.w*.5f);
            float z=std::max(0.f,std::abs(wall.z-v.pos.z)-wall.d*.5f);
            return wall.y || std::hypot(x,z)>=5.f;
        };
        CHECK(std::all_of(d.blocks.begin(),d.blocks.end(),clearance));
        CHECK(std::all_of(d.trunks.begin(),d.trunks.end(),clearance));
        CHECK(v.yaw==g.input[i].yaw && nav::walkable(v.pos,v.pos+front(v.yaw)*12.f,g.bits,.46f));
        for (int ray=-5;ray<=5;++ray) {
            const Vec ahead=front(v.yaw+ray*.043f);
            CHECK(nav::walkable(v.pos,v.pos+ahead*9.f,g.bits,.4f));
        }
        g.input[i].z=1;
    }
    CHECK(lanes==(1<<clients)-1);
    for (int k=0;k<47;k++) g.step();
    for (int i=0;i<clients;i++) {
        const Vec start=d.spawns[g.p[i].spawn];
        CHECK(g.a[i].hp==maxHealth && dist(start,g.a[i].pos)>1.85f);
    }
    // First-contact regressions at the bus stop, quay, lift house and brick gate.
    for (int number:{0,5,14,16,29,44,155,196,218,257,274,310,311,365,416,522,548,625,642,786,863,1055,1120,1986}) {
        seed=number;
        Game idle(seed);
        CHECK(idle.selectDistrict(area));
        idle.night=seed&1;
        CHECK(idle.command(0,{Action::Deploy}));
        for(int t=0;t<600;t++) idle.step();
        CHECK(idle.a[0].hp==maxHealth);
    }
}

// Follow a route to the closest landmark using player inputs. Never move
// a guard or place the player at a post. Being killed before reaching it
// is a separate result from finding an empty post.
void arrivals(int area,int runs,int wait,const std::shared_ptr<const dialogue::Library> &bank) {
    int guarded=0,killed=0,stopped=0,active=0,elapsed=0;
    for(int seed=0;seed<runs;seed++) {
        Game g(seed);
        CHECK(g.selectDistrict(area));
        g.night=seed&1;
        g.cast=bank;
        CHECK(g.command(0,{Action::Deploy}));
        const auto &v=g.a[0];
        int post=-1;
        Vec station{};
        for (int i=clients;i<firstScav;i++) {
            const auto &b=g.bots[i];
            if (b.post>=0 && (post<0 || dist(b.station,v.pos)<dist(station,v.pos))) {
                post=b.post;
                station=b.station;
            }
        }
        CHECK(post>=0);
        vector<Vec> path;
        const float yaw=std::atan2(v.pos.x-station.x,station.z-v.pos.z);
        for (int i=0;i<12;i++) {
            const float angle=yaw+((i%2) ? 1 : -1)*((i+1)/2)*(pi/6);
            if (g.dutyRoute(v.pos,station+front(angle)*9.f,path,false)) break;
        }
        CHECK(!path.empty());
        while (g.time<(wait+75)*60 && g.live() && dist(v.pos,station)>19) {
            if (g.time>=wait*60) {
                while (!path.empty() && dist(path.back(),v.pos)<.08f) path.pop_back();
                if (path.empty()) break;
                const Vec dir=path.back()-v.pos;
                g.input[0].yaw=std::atan2(dir.x,-dir.z);
                g.input[0].z=1;
            }
            g.step();
            g.effects.clear(); g.events.clear();
        }
        if (!g.live()) {++killed;continue;}
        if (dist(v.pos,station)>19) {++stopped; continue;}
        int found=0;
        for (int i=clients;i<firstScav;i++) {
            if (g.a[i].hp<=0 || g.bots[i].post!=post) continue;
            if (dist(g.a[i].pos,station)<19) ++found;
        }
        elapsed+=g.time;
        guarded+=found>0;
        active+=found;
    }
    const int reached=runs-killed-stopped;
    std::cout<<districts[area].name<<" / wait "<<wait<<"s / "<<runs<<" approaches / "
             <<reached<<" reached at mean "<<tick*elapsed/std::max(1,reached)<<"s / "
             <<guarded<<" occupied ("<<active<<" guards), "<<killed<<" died, "<<stopped<<" interrupted\n";
    if (runs>=32 && wait<=90 && guarded*4<reached*3)
        throw std::runtime_error("Too many empty landmarks");
}
}

int main(int argc,char **argv) try {
    auto bank=argc>2 ? dialogue::readLibrary(argv[2],true) : nullptr;
    if(argc>2 && !bank) throw std::runtime_error("Missing voice bank");
    for(int area=0;area<districtCount;area++) {
        openings(area);
        for(int delay:{0,60,150}) arrivals(area,argc>1?std::stoi(argv[1]):3,delay,bank);
    }
} catch (const std::exception &e) { std::cerr<<e.what()<<'\n';return 1; }
