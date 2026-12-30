// Reproduce each approach both ways at two movement speeds and measure the
// useful opening, not the distance between the ends of a damaged wall.
#include "navigation.hpp"
#include <iostream>
#include <string>
using namespace dc;
namespace {
int steps=0,walks=0,barriers=0;

// Probe between supports and directly through a metal upright. The mesh
// holds a raider back, while a shot or noise can pass between its posts.
bool barrier(Vec a,Vec b,bool wire,WorldState w){
    const float length=dist(a,b);
    const Vec unit=(b-a)*(1/length);
    const Vec cross=Vec{-unit.z,unit.x}*.23f;
    auto reaches=[&](Vec p,bool clear){
        const float y=elevation(p,w)+.60f;
        Ray ray{p-cross,p+cross,y,y};
        return ray.loss(w)==(clear?0.f:1.f) && ray.loss(w,true)==(clear?0.f:1.f);
    };
    if(wire && !reaches(a,false))return false;
    // Skip extra supports along long fence runs. Require free transmission
    // through at least half the panels, and full solidity along masonry.
    int passed=0;
    for(int i=1;i<=9;++i){
        Vec p=a+(b-a)*(.1f*i);
        if(standingRoom(p,0,w))return false;
        passed+=reaches(p,wire);
    }
    ++barriers;
    return wire?passed>=5:passed==9;
}

bool follow(const std::vector<Vec> &route,float stride,WorldState w,Vec &fault){
    Actor actor{};
    actor.pos=fault=route.front();
    if(!standingRoom(actor.pos,0,w))return false;
    for(size_t i=1;i<route.size();++i){
        const Vec a=route[i-1],b=route[i];
        int n=std::max(1,int(std::ceil(dist(a,b)/stride)));
        Vec last=a;
        for(int j=1;j<=n;j++){
            fault=j==n?b:a+(b-a)*(float(j)/n);
            Vec step=fault-last;
            walkPlayer(actor,step,w);
            ++steps;
            if(dist(actor.pos,fault)>.002f || actor.deck>.01f || !standingRoom(actor.pos,actor.deck,w))return false;
            last=fault;
        }
    }
    ++walks;
    return true;
}

std::vector<Vec> through(Vec a,Vec b,bool breach,WorldState w){
    const float length=dist(a,b);
    const Vec unit=(b-a)*(1/length);
    const Vec cross=Vec{-unit.z,unit.x}*(breach?1.53f:.79f);
    const int count=int(std::ceil(length/.025f));
    int run=0,best=0,last=0;
    for(int i=0;i<=count;i++){
        Vec p=a+(b-a)*(float(i)/count);
        bool clear=true;
        for(int j=-36;j<=36 && clear;j++)clear=standingRoom(p+cross*(float(j)/36),0,w);
        run=clear?run+1:0;
        if(run>best){best=run;last=i;}
    }
    if(best<5)return {};
    Vec p=a+(b-a)*((last-(best-1)*.5f)/count);
    return {p-cross,p+cross};
}
}
int main(){
    char key;
    std::string mode,name;
    int faults=0;
    while(std::cin>>key>>mode>>name){
        WorldState w{0x3fff,uint8_t(key=='H'?mapSize::highcross:mapSize::blackpine),1991};
        w.unlatched=7;
        std::vector<Vec> pts;
        if(mode=="walk"){
            int n=0;
            if(!(std::cin>>n) || n<2 || n>10000)return 2;
            pts.resize(n);
            for(auto &p:pts)if(!(std::cin>>p.x>>p.z))return 2;
        }else{
            Vec a,b;
            if(!(std::cin>>a.x>>a.z>>b.x>>b.z))return 2;
            if(mode=="mesh"||mode=="rail"||mode=="brick"||mode=="concrete"){
                if(!barrier(a,b,mode=="mesh"||mode=="rail",w)){
                    std::cerr<<key<<' '<<name<<" collision or cover mismatch on "<<mode<<" at "<<a.x<<' '<<a.z<<'\n';
                    ++faults;
                }
                continue;
            }
            pts=through(a,b,mode=="torn"||mode=="break",w);
            if(pts.empty()){
                std::cerr<<key<<' '<<name<<" obstructed "<<mode<<" at "<<a.x<<' '<<a.z<<'\n';
                ++faults;
                continue;
            }
        }
        for(float stride:{.042f,.093f})for(int i=0;i<2;i++){
            Vec fault{};
            if(!follow(pts,stride,w,fault)){
                std::cerr<<key<<' '<<name<<" obstruction "<<fault.x<<' '<<fault.z<<" at "<<stride<<" m/step\n";
                ++faults;
            }
            std::reverse(pts.begin(),pts.end());
        }
    }
    std::cout<<barriers<<" boundaries, "<<walks<<" traversals, "<<steps<<" steps, "<<faults<<" failures\n";
    return faults||!walks||!barriers||!std::cin.eof();
}
