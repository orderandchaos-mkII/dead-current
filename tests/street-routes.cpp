// Traverse the shipped districts. A global pathfinder can pass a broken
// bridge test by taking the next bridge, so stay inside the painted lane.
#include "navigation.hpp"
#include <iostream>

using namespace dc;
namespace {
struct Route {
    int area;
    const char *name;
    float width;
    vector<Vec> axis;
};
// At closed ends, stop 1.25 m short of the centre of the existing
// concrete roadblock, leaving its collision in place throughout the test.
const Route routes[]{
    {0,"Orbit to coach garage",5.2f,{{-92,-135},{-43,-135},{8,-135},{48,-139},{120.75f,-139}}},
    {0,"Warehouse bridge",5.2f,{{32.9f,-53},{-6.6f,-34.1f}}},
    {0,"Pump House bridge",3.2f,{{7,32},{52,32}}},
    {0,"Freight bridge and sidings",3.8f,{{-118,148},{-58,148},{6,150},{83,150},{124,164}}},
    {0,"Signal level crossing",5.2f,{{-58,114},{-58,148},{-42,187}}},
    {0,"East apron",3.2f,{{55,-59.6f},{113.3f,92.3f}}},
    {1,"Red Sluice",6.2f,{{-45.3f,-12.6f},{-59.7f,44.3f},{-68,59},{-106.5f,96.7f}}},
    {1,"Drain Works",3.2f,{{-31,-3},{-32,39}}},
    {1,"Ferry Shed causeway",3.8f,{{65,-72},{65,115}}},
    {1,"North landing",3.2f,{{13,-6},{65,-2},{110,3}}},
    {1,"South landing",3.2f,{{0,43},{65,46},{109,51}}},
    {1,"Ice road",5.2f,{{-122,-134},{-72,-134},{6,-139},{91,-130},{115,-164}}},
    {1,"Tide Quay",6.2f,{{-114,112},{-60,114},{-19,114},{65,115},{124,115}}},
    {2,"Far Star to Night Press",5.2f,{{-117.75f,-130.97f},{-76,-130},{-10,-139},{52,-139},{117.77f,-125.26f}}},
    {2,"Market street",4.6f,{{-110,127},{-48,127},{18,127},{85,127},{116.76f,122.19f}}},
    {2,"Despatch service lane",3.2f,{{-50,161},{29,163},{90,163}}},
    {2,"Radio Cabs approach",5.2f,{{13.2f,97.5f},{18,127},{29,163},{29,184.75f}}},
};

struct Step { Vec p; float cost; int prev; };
using Row=vector<Step>;

// Find the shortest continuous forward route across successive sections.
// Leave a small margin for the independent X and Z moves within each tick.
vector<Vec> trace(const Route &r,WorldState bits) {
    vector<Row> rows;
    constexpr float margin=.46f;
    for(size_t leg=1;leg<r.axis.size();++leg) {
        Vec a=r.axis[leg-1],d=r.axis[leg]-a,side=Vec{-d.z,d.x}*(1/d.len());
        int n=int(std::ceil(d.len()/.6f));
        for(int i=leg==1?0:1;i<=n;++i) {
            const Vec centre=a+d*(float(i)/n);
            Row next;
            const int half=int((.5f*r.width-margin)/.22f);
            for(int offset=-half;offset<=half;++offset) {
                Vec p=centre+side*(offset*.22f);
                if(blocked(p,bits,margin))continue;
                if(rows.empty()){
                    next.push_back({p,0,-1});
                    continue;
                }
                const auto &last=rows.back();
                Step best{p,1e6f,-1};
                for(int j=0;j<int(last.size());++j) {
                    const auto &q=last[j];
                    float length=dist(p,q.p);
                    if(length>1.5f || length+q.cost>=best.cost)continue;
                    if(nav::walkable(q.p,p,bits,margin))best={p,q.cost+length,j};
                }
                if(best.prev>=0)next.push_back(best);
            }
            if(next.empty()) {
                std::cerr<<r.name<<" cut off near "<<centre.x<<","<<centre.z<<"\n";
                return {};
            }
            rows.push_back(std::move(next));
        }
    }
    auto &last=rows.back();
    int j=int(std::min_element(last.begin(),last.end(),[](Step a,Step b){return a.cost<b.cost;})-last.begin());
    vector<Vec> path;
    for(auto i=rows.rbegin();i!=rows.rend();++i) {
        path.push_back((*i)[j].p);
        j=(*i)[j].prev;
    }
    return path;
}

bool run(const Route &r) {
    const WorldState bits(0,r.area);
    auto path=trace(r,bits);
    if(path.size()<2)return false;
    for(int pass=0;pass<2;++pass) {
        for(float speed:{3.85f,6.4f}) {
            Vec at=path.front();
            for(size_t i=1;i<path.size();++i) {
                Vec delta=path[i]-at;
                int frames=std::max(1,int(std::ceil(delta.len()/(speed*tick))));
                for(int j=0;j<frames;++j)move(at,delta*(1.f/frames),bits);
                if(dist(at,path[i])>.002f) {
                    std::cerr<<r.name<<" clipped at "<<at.x<<","<<at.z<<"\n";
                    return false;
                }
            }
        }
        std::reverse(path.begin(),path.end());
    }
    std::cout<<r.name<<" / "<<path.size()<<" sections, walk and sprint both ways\n";
    return true;
}
}
int main() {
    int failures=0;
    for(const auto &r:routes)if(!run(r))++failures;
    return failures?1:0;
}
