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
// Sample each crossing along its own centreline, including the
// diagonal rail approaches. Also follow the longer continuous streets
// between the existing traffic islands and the emergency roadblocks.
const Route routes[]{
    {mapSize::highcross,"Highcross span 1",5.8f,{{-190.0f,18.0f},{-190.0f,58.0f}}},
    {mapSize::highcross,"Highcross span 2",5.8f,{{-105.0f,5.0f},{-105.0f,45.0f}}},
    {mapSize::highcross,"Highcross span 3",5.8f,{{0.0f,-10.0f},{0.0f,30.0f}}},
    {mapSize::highcross,"Highcross span 4",5.8f,{{86.0f,-23.0f},{86.0f,17.0f}}},
    {mapSize::highcross,"Highcross span 5",5.8f,{{171.0f,-36.0f},{171.0f,4.0f}}},
    {mapSize::highcross,"Highcross span 6",5.8f,{{234.0f,-45.0f},{234.0f,-5.0f}}},
    {mapSize::blackpine,"Blackpine span 1",6.5f,{{-5.0f,-336.0f},{33.0f,-336.0f}}},
    {mapSize::blackpine,"Blackpine span 2",6.5f,{{-4.07f,-205.645f},{33.93f,-218.755f}}},
    {mapSize::blackpine,"Blackpine span 3",6.5f,{{-1.63f,-62.63f},{36.37f,-51.23f}}},
    {mapSize::blackpine,"Blackpine span 4",6.5f,{{-3.0f,70.0f},{35.0f,70.0f}}},
    {mapSize::blackpine,"Blackpine span 5",6.5f,{{-1.0f,224.0f},{37.0f,224.0f}}},
    {mapSize::blackpine,"Blackpine span 6",6.5f,{{-0.76f,355.16f},{37.24f,362.38f}}},
    {mapSize::highcross,"North belt",7.5f,{{-243.0f,-380.0f},{-51.0f,-380.0f}}},
    {mapSize::highcross,"Southern ring",7.5f,{{-245.0f,384.0f},{245.0f,384.0f}}},
    {mapSize::highcross,"Hospital road",7.5f,{{108.0f,-362.0f},{108.0f,-246.0f}}},
    {mapSize::highcross,"Central avenue",7.5f,{{0.0f,-390.0f},{0.0f,380.0f}}},
    {mapSize::highcross,"Tram interchange",7.5f,{{-263.0f,286.0f},{-93.0f,286.0f}}},
    {mapSize::highcross,"Market row",7.5f,{{-95.0f,91.0f},{44.0f,91.0f}}},
    {mapSize::highcross,"Control west",7.5f,{{-235.0f,-156.0f},{48.0f,-156.0f}}},
    {mapSize::blackpine,"Forge rail",7.5f,{{49.0f,-312.0f},{49.0f,-193.0f}}},
    {mapSize::blackpine,"Recovery road",7.5f,{{-115.0f,1.0f},{84.0f,1.0f}}},
    {mapSize::blackpine,"Timber road",7.5f,{{-220.0f,-344.0f},{-90.0f,-344.0f}}},
    {mapSize::blackpine,"Smelt road",7.5f,{{53.0f,-125.0f},{196.0f,-125.0f}}},
    {mapSize::blackpine,"Furnace north",7.5f,{{55.0f,-225.0f},{212.0f,-225.0f}}},
    {mapSize::blackpine,"Bonded freight",7.5f,{{-135.0f,181.0f},{-135.0f,270.0f}}},
    {mapSize::blackpine,"Camp road",7.5f,{{223.0f,199.0f},{223.0f,296.0f}}},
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
