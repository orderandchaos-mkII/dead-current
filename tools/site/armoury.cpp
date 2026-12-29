// Compile all legal Dead Current loadouts into a reduced decision graph.
// There is no Javascript copy of Kit::valid, the item/slot compatibility
// rules, or any of the model/part bonuses. Repeated subgraphs fold together.
// An edge is 0 when forbidden, negative for a value, positive for a node.
#include "game.hpp"
#include "pulse-fx.hpp"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <stdexcept>

namespace {
using namespace dc;
constexpr int inputs=partCount+1;
constexpr const char *readings[]={"legal","power","range","arc","capacity","cycle","reload",
                                   "kick","zoom","low","radius","sound","impact","units","draw","aim","sway","ticks",
                                   "hip","bloom","reset","flash","red","green","blue"};
using Row=array<int,std::size(readings)>;
using Slots=array<vector<int>,inputs>;
std::map<vector<int>,int> index;
vector<vector<int>> nodes{{}};
int intern(const vector<int> &node) {
    auto [it,inserted]=index.emplace(node,int(nodes.size()));
    if(inserted)nodes.push_back(node);
    return it->second;
}
int value(float n) {
    if(!std::isfinite(n) || n<0)throw std::logic_error("Bad armoury statistic");
    return -1-int(std::lround(n*10000));
}
template<class T> void write(std::ostream &out,const T &row) {
    out<<'[';
    bool comma=false;
    for(auto x:row) {if(comma)out<<',';out<<x;comma=true;}
    out<<']';
}
struct Compiler {
    Kit k{};
    Slots slots{};
    array<int,inputs> choices{};
    int legal=0;
    uint32_t signature=2166136261u;
    explicit Compiler(Item frame) {
        k.frame=frame;
        for(int s=0;s<partCount;s++) {
            slots[s].push_back(0);
            for(int i=0;i<Count;i++)
                if(items[i].slot==s && frameAccepts(frame,i))slots[s].push_back(i);
        }
        for(auto load:ammoTypes(frame))slots.back().push_back(int(load));
    }
    void hash(int v) {signature=(signature^uint32_t(v))*16777619u;}
    Row leaf() {
        if(!k.valid())return {};
        auto p=k.pulse();
        const auto handling=k.handling();
        const auto cone=k.dispersion();
        const PulseStyle style{k.frame,k.reportTone(),k.parts[2]};
        const auto colour=style.print().dye;
        Row v{-1,value(p.power),value(p.range),value(p.arc),value(k.fullShots()),value(k.cooldown()),
              value(k.reloadSeconds(k.capacity())),value(k.kickDegrees()),value(k.zoom()),
              value(k.zoom()?k.minZoom():1),value(k.scatterRadius(10)),value(k.reportGain()),
              value(float(loadImpact(k.ammo()))),value(k.capacity()),value(float(k.winding().draw)/ticksPerUnit),
              value(handling.ms),value(handling.mrad),value(k.cycleTicks()),value(cone.hip),
              value(cone.impulse),value(cone.resetTicks()*1000.f/60),value(style.flash()),value(colour.x),value(colour.y),value(colour.z)};
        for(int i:choices)hash(i);
        for(int i:v)hash(i);
        ++legal;
        return v;
    }
    Row reduce(int s=0) {
        if (s==inputs)return leaf();
        vector<Row> children;
        int common=-1;
        for(int id:slots[s]) {
            choices[s]=id;
            if(s==partCount)k.choose(Item(id));
            else k.parts[s]=id?Item(id):None;
            children.push_back(reduce(s+1));
            if(children.back()[0])common=int(children.size())-1;
        }
        if(common<0)return {};
        Row row{};
        vector<int> node(children.size()+1);
        node[0]=s;
        for(int r=0;r<int(row.size());++r) {
            int same=children[common][r];
            bool fixed=true;
            for(int i=0;i<int(children.size());++i) {
                const auto &child=children[i];
                // An invalid choice has no stats. Only the legal graph needs
                // to remember that edge. Keep every choice in the legal DAG
                // to support walk counts, unranking and closest valid edits.
                node[i+1]=child[0]?child[r]:(r==0?0:same);
                fixed&=node[i+1]==same;
            }
            row[r]=r&&fixed?same:intern(node);
        }
        return row;
    }
};
} // namespace
int main(int argc,char **argv) {
    if(argc!=2) {std::cerr<<"armoury-catalogue FILE\n";return 2;}
    std::ofstream out(argv[1]);
    out<<"{\"version\":1,\"keys\":[";
    for(int i=0;i<int(std::size(readings));i++)out<<(i?",":"")<<std::quoted(readings[i]);
    out<<"],\"items\":[";
    bool comma=false;
    for(int i=0;i<Count;i++) {
        const auto &it=items[i];
        if(!isFrame(i)&&!isAmmo(i)&&!(it.slot>=0 && std::any_of(frames.begin(),frames.end(),
              [i](Item f){return frameAccepts(f,i);}))) continue;
        out<<(comma?",":"")<<"{\"id\":"<<i<<",\"name\":"<<std::quoted(it.name)
           <<",\"description\":"<<std::quoted(it.desc)<<",\"slot\":"<<it.slot
           <<",\"bench\":"<<(requiresBench(i)?"true":"false")
           <<",\"grams\":"<<std::lround(it.kg*1000)<<",\"stack\":"<<maxStack(i)<<"}";
        comma=true;
    }
    out<<"],\"frames\":[";
    int total=0;
    for(Item frame:frames) {
        Compiler graph(frame);
        Row root=graph.reduce();
        out<<(total?",":"")<<"{\"id\":"<<int(frame)<<",\"semi\":"<<int(Kit{frame}.semiAuto())
           <<",\"count\":"<<graph.legal<<",\"signature\":"<<graph.signature<<",\"root\":";
        write(out,root);
        out<<",\"slots\":[";
        for(int i=0;i<inputs;++i){if(i)out<<',';write(out,graph.slots[i]);}
        out<<"]}";
        total+=graph.legal;
    }
    // Sample the native attenuation curve in its dimensionless units,
    // share it across weapons and interpolate between adjacent samples.
    out<<"],\"retention\":[";
    const PulseProfile attenuation{1,11,0};
    for(int i=0;i<=1600;i++)
        out<<(i?",":"")<<std::lround(1000000*attenuation.retained(10.f+i/64.f));
    out<<"],\"nodes\":[";
    for(size_t i=0;i<nodes.size();++i){if(i)out<<',';write(out,nodes[i]);}
    out<<"]}\n";
    std::cout<<total<<" valid loadouts in "<<nodes.size()<<" nodes\n";
    return out.good()?0:1;
}
