// Offline only. Real district collision, gates, stamina, sightlines and starter kit.
// No renderer, spawns, actor brains or loot rolls modified during a measurement.
#include "game.hpp"
#include "navigation.hpp"
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>
using namespace dc;
using std::cout;

namespace {
void xy(Vec p) { cout << '[' << p.x << ',' << p.z << ']'; }
struct Run {
    float elapsed, length;
};
Run follow(Vec from, vector<Vec> turns, const Player &start, WorldState bits, bool run) {
    Actor actor{};
    actor.pos=from;
    Player player=start;
    Input input{};
    input.z=1;
    input.sprint=run;
    int frames=0;
    float length=0;
    while(!turns.empty()) {
        if(++frames>90*60) throw std::runtime_error("Stuck at "+std::to_string(actor.pos.x)+", "+std::to_string(actor.pos.z));
        Vec target=turns.back();
        Vec delta=target-actor.pos;
        if(delta.len()<.056f && nav::walkable(actor.pos,target,bits)) {
            // Finish a turn within half a step without cutting a collision corner.
            actor.pos=target;
            length+=delta.len();
            turns.pop_back();
            --frames;
            continue;
        }
        input.yaw=std::atan2(delta.x,-delta.z);
        const auto before=actor.pos;
        movement(actor,player,input,bits);
        length+=dist(before,actor.pos);
    }
    return {frames*tick,length};
}
struct Trace {
    WorldState bits;
    Player player;
    bool comma=false;
    void measure(const string &from, Vec a, const string &to, Vec b, WorldState state, const char *phase) {
        vector<Vec> path;
        if(!nav::path(a,b,state,path)) throw std::runtime_error(from+" to "+to+" is disconnected for "+phase);
        const auto sprint=follow(a,path,player,state,true);
        const auto walk=follow(a,path,player,state,false);
        if(comma) cout<<",\n";
        comma=true;
        cout<<"[\""<<from<<"\",\""<<to<<"\",\""<<phase<<"\","<<sprint.length<<','<<sprint.elapsed<<','<<walk.elapsed<<",[";
        xy(a);
        for(auto it=path.rbegin();it!=path.rend();it++) {cout<<',';xy(*it);}
        cout<<"]]";
    }
    void district(const vector<int> &sites) {
        auto &d=world(bits);
        cout<<"{\"kg\":"<<player.load()<<",\"mask\":"<<bits.doors<<",\"paths\":[\n";
        WorldState open{0x3fff,bits.district}, bypass{0,bits.district};
        std::map<string,Vec> stops;
        for(int i:sites) stops["L"+std::to_string(i)]=d.sites.at(i);
        for(int i=0;i<int(d.spawns.size());++i) {
            auto id="P"+std::to_string(i);
            auto p=d.spawns[i];
            for(int j=0;j<int(d.exits.size());++j) {
                auto end="X"+std::to_string(j);
                auto e=d.exits[j];
                if((p.z>0)==(e.z>0)) continue;
                measure(id,p,end,e,bits,"start");
                measure(id,p,end,e,bypass,"outside");
            }
            for(const auto &[to,b]:stops) {
                measure(id,p,to,b,bits,"start");
                measure(id,p,to,b,open,"open");
            }
        }
        for(const auto &[from,a]:stops) {
            for(int j=0;j<int(d.exits.size());++j)
                measure(from,a,"X"+std::to_string(j),d.exits[j],bits,"start");
            for(const auto &[to,b]:stops) if(to!=from) measure(from,a,to,b,bits,"start");
        }
        cout<<"],\"views\":{";
        bool sep=false;
        for(auto &[id,at]:stops) {
            if(sep) cout<<',';
            sep=true;
            // Sight to a standing raider using the fixture. A 1 m grid
            // samples possible observers, not the odds of being shot.
            cout<<'"'<<id<<"\":[";
            bool first=true;
            for(int z=-85;z<=85;z++) for(int x=-85;x<=85;x++) {
                Vec p{float(x),float(z)};
                if(blocked(p,bits) || !clear(p,at,bits))continue;
                if(!first)cout<<',';
                first=false;
                cout<<(z+85)*171+x+85;
            }
            cout<<']';
        }
        cout<<"},\"exposed\":[";
        sep=false;
        for(int i=0;i<int(d.spawns.size());i++) for(int j=0;j<i;j++)
            if(clear(d.spawns[i],d.spawns[j],bits)) {
                if(sep)cout<<',';
                sep=true;
                cout<<'['<<i<<','<<j<<']';
            }
        cout<<"]}";
    }
};
}
int main(int argc,char **argv) {
    try {
        std::array<vector<int>,districtCount> indices;
        for(int i=1;i<argc;++i) {
            const string arg=argv[i];
            if(arg.size()<2 || (arg[0]!='K'&&arg[0]!='S')) throw std::runtime_error("Pass K34 S56 ...");
            indices[arg[0]=='S'].push_back(std::stoi(arg.substr(1)));
        }
        cout<<std::fixed<<std::setprecision(3)<<"[";
        for(int i=0;i<districtCount;++i) {
            if(i)cout<<",\n";
            Game g(0x180d);
            if(!g.selectDistrict(i) || !g.command(0,{Action::Deploy}))throw std::runtime_error("Cannot deploy");
            Trace t{g.bits,g.p[0]};
            t.district(indices[i]);
        }
        cout<<"]\n";
    } catch(const std::exception &e) {
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
