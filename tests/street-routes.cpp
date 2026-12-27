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
    int gates=0;
};
// Sample each crossing along its own centreline, including the
// diagonal rail approaches. Also follow the longer continuous streets
// between the existing traffic islands and the emergency roadblocks.
const Route routes[]{
    {mapSize::highcross,"Highcross span 1",5.8f,{{-190.0f,18.0f},{-190.0f,58.0f}}},
    {mapSize::highcross,"Highcross span 2",5.8f,{{-105.0f,5.0f},{-105.0f,45.0f}}},
    {mapSize::highcross,"Highcross span 3",5.8f,{{0.0f,-10.0f},{0.0f,30.0f}}},
    {mapSize::highcross,"Highcross span 4",5.8f,{{86.0f,-23.0f},{86.0f,17.0f}}},
    {mapSize::highcross,"Station subway",6.0f,{{142,-26},{142,62}}},
    {mapSize::highcross,"Highcross span 6",5.8f,{{171,-36},{171,4}}},
    {mapSize::blackpine,"Blackpine span 1",6.5f,{{-5.0f,-336.0f},{33.0f,-336.0f}}},
    {mapSize::blackpine,"Blackpine span 2",6.5f,{{-4.07f,-205.645f},{33.93f,-218.755f}}},
    {mapSize::blackpine,"Blackpine span 3",6.5f,{{-1.63f,-62.63f},{36.37f,-51.23f}}},
    {mapSize::blackpine,"Blackpine span 4",6.5f,{{-3.0f,70.0f},{35.0f,70.0f}}},
    {mapSize::blackpine,"Blackpine span 5",6.5f,{{-1.0f,224.0f},{37.0f,224.0f}}},
    {mapSize::blackpine,"Blackpine span 6",6.5f,{{-0.76f,355.16f},{37.24f,362.38f}}},
    {mapSize::highcross,"North belt",10.0f,{{-273,-380},{-191,-380},{-142,-393},{-98,-381},{-29,-380},{44,-391},{98,-369},{126,-369}}},
    {mapSize::highcross,"Coach approach",7.0f,{{-273,-380},{-327,-380},{-351,-391},{-369,-384},{-392,-357},{-381,-335},{-354,-311}}},
    {mapSize::highcross,"Coach circuit",9.0f,{{-273,-328},{-300,-328},{-313,-311},{-354,-311},{-385,-291},{-389,-252},{-356,-235},{-306,-235},{-273,-219}}},
    {mapSize::highcross,"Southern ring",10.0f,{{-64,384},{0,384},{61,378},{98,384},{170,373},{218,388},{259,384},{309,384},{342,356},{356,324},{361,277}}},
    {mapSize::highcross,"Hospital road",9.0f,{{112,-369},{99,-333},{108,-295},{100,-247},{103,-232},{86,-184},{86,-156},{98,-112},{87,-61}}},
    {mapSize::highcross,"Central avenue",18.0f,{{0,-402},{0,399}}},
    {mapSize::highcross,"Tram interchange",11.0f,{{-198,186},{-176,210},{-171,247},{-146,270},{-84,270},{0,270},{40,289},{109,283},{148,291},{211,276},{259,285}}},
    {mapSize::highcross,"Market row",12.0f,{{-279,91},{-246,103},{-191,90},{-106,91},{0,83},{65,74},{101,83},{172,70},{238,75},{274,72}}},
    {mapSize::highcross,"Control west",13.0f,{{-283,-156},{-252,-156},{-205,-166},{-175,-167},{-145,-156},{-96,-156},{0,-156},{86,-156},{151,-184},{201,-184},{228,-182}}},
    {mapSize::highcross,"Ash yard",10.0f,{{274,175},{300,181},{345,207},{376,211},{397,235},{397,265},{374,273},{342,263},{304,255},{274,247}}},
    {mapSize::highcross,"Underpass approach",10.0f,{{-254,-59},{-187,-43},{-106,-47},{-67,-56},{0,-46},{87,-61},{128,-52},{174,-66},{218,-74},{253,-61},{279,-61}}},
    {mapSize::blackpine,"Forge rail",9.0f,{{49,-336},{37,-297},{52,-225},{48,-163},{49,-125},{52,-48},{37,-7},{37,70},{48,124},{51,224},{35,281},{35,362}}},
    {mapSize::blackpine,"Recovery west",7.0f,{{-238,-16},{-170,-24},{-123,1},{-46,1},{-26,5}}},
    {mapSize::blackpine,"Recovery east",7.0f,{{37,1},{95,1},{140,14},{176,5},{217,12},{256,4}}},
    {mapSize::blackpine,"Timber road",10.0f,{{-226,-344},{-164,-342},{-90,-325},{-16,-336},{49,-336},{110,-355},{173,-355}}},
    {mapSize::blackpine,"Smelt road",10.0f,{{173,-355},{229,-339},{240,-272},{229,-225},{245,-169},{214,-125}}},
    {mapSize::blackpine,"Furnace north",9.0f,{{-249,-209},{-208,-200},{-126,-209},{-71,-196},{-32,-196},{52,-225},{145,-225},{229,-225}}},
    {mapSize::blackpine,"Bonded freight",8.0f,{{-120,68},{-126,137},{-119,174},{-142,206},{-129,247},{-142,289},{-106,355}}},
    // Both camp checkpoints have sliding barriers. Separate tests check
    // each closed leaf. Run the entire service road after they open.
    {mapSize::blackpine,"Camp road",10.0f,{{95,1},{95,39},{81,64},{87,97},{81,137},{92,165},{82,218},{99,255},{92,300},{109,315},{109,344},{148,361}},(1<<12)|(1<<13)},
    {mapSize::blackpine,"Log road",8.0f,{{-224,15},{-239,15},{-319,31},{-348,22},{-376,41},{-400,72},{-390,93},{-362,86},{-318,66},{-235,76}}},
    {mapSize::blackpine,"Slag road",9.0f,{{237,-326},{320,-312},{349,-338},{385,-338},{401,-308},{379,-281},{323,-276},{234,-251}}},
    {mapSize::blackpine,"Bath road",5.0f,{{-166,363},{-172,338},{-173,317},{-183,298},{-208,299},{-229,302}}},
    {mapSize::blackpine,"Change of shift",10.0f,{{-244,349},{-211,341},{-182,366},{-106,355},{-69,349},{-22,351}}},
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
    const WorldState bits(r.gates,r.area);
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
