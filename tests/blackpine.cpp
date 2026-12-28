// Ordinary field tests cover the small addresses. Drive a player through
// both sides of the separate factory bays using the shipped collision data.
#include "navigation.hpp"
#include "puddles.hpp"
#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace dc;

namespace {
#define CHECK(x) do {if(!(x)) throw std::runtime_error(std::to_string(__LINE__)+" " #x);}while(0)
constexpr int area=mapSize::blackpine;
static_assert(area==4 && area<districtCount);
static_assert(storyCount==15 && jobCount==30);
const WorldState closed{0,area,1991},open{0x3fff,area,1991};

void survey(){
    const auto &m=trial::layout(area);
    CHECK(m.interiors.size()==84 && m.thresholds.size()==254);
    CHECK(m.stairs.size()==18 && m.cameras.size()==12);
    CHECK(m.trunks.size()>=2200 && m.doors.size()==14);
    int levels=0;
    for(auto &r:m.interiors){
        CHECK(!r.finishes.empty() && r.upper.size()%r.finishes.size()==0);
        levels+=1+int(r.upper.size()/r.finishes.size());
    }
    CHECK(levels==103);
    CHECK(underCanopy({80.5f,-132.1f},closed));
    CHECK(!underCanopy({80.5f,-128.1f},closed));
    CHECK(underCanopy({-94.5f,16.7f},closed));
    CHECK(std::all_of(m.sources.begin(),m.sources.end(),[](const auto &s){return s.kind<=trial::trafficSignal;}));
    // Traverse both barracks and the workers' lodge, including the
    // intersection of the cross-aisles in Barracks Two.
    auto aisle=[](Vec from,Vec to) {
        Actor walker{};
        walker.hp=maxHealth;
        walker.pos=from;
        walker.deck=3.24f;
        int steps=int(dist(from,to)/.125f)+1;
        for(int j=0;j<=steps;++j){
            Vec p=from+(to-from)*(float(j)/steps);
            Vec step=p-walker.pos;
            walkPlayer(walker,step,open);
            if(!standingRoom(p,3.24f,open) || dist(walker.pos,p)>.002f || std::abs(walker.deck-3.24f)>.02f)
                throw std::runtime_error("Blocked bunk aisle "+std::to_string(p.x)+", "+std::to_string(p.z));
        }
    };
    aisle({267.45f,76.8f},{267.45f,100.f});
    // The second barracks follows the south fence, the lodge the bath road.
    auto rotate=[](Vec point,Vec centre,float degrees) {
        const float a=degrees*pi/180;
        const Vec d=point-centre;
        return centre+Vec{d.x*std::cos(a)-d.z*std::sin(a),d.x*std::sin(a)+d.z*std::cos(a)};
    };
    auto barracks=[&](Vec p){return rotate(p,{267,131},10);};
    auto lodge=[&](Vec p){return rotate(p,{-165,233},-13);};
    aisle(barracks({267.04f,128.f}),barracks({267.04f,142.f}));
    aisle(barracks({258.5f,133.41f}),barracks({274.5f,133.41f}));
    aisle(lodge({-159.65f,224.f}),lodge({-159.65f,239.f}));
    // The wide loading door must cast a pool of light on the apron.
    CHECK(std::any_of(m.lamps.begin(),m.lamps.end(),[](const auto &l){
        return dist(l,{61.19f,-185.f})<.1f && l.y>5 && l.tint==3;
    }));
    for(int j:{12,13}){
        const auto &d=m.doors[j];
        const Vec along{0,1};
        CHECK(!nav::walkable(d-along,d+along,closed));
        CHECK(nav::walkable(d-along,d+along,open));
    }
#ifdef DC_DISTRICT_TRIAL
    for (auto &v:m.views) CHECK(standingRoom(v.point,v.deck,open));
#endif
}

void factories(){
    int count,doors=0,hollows=0;
    CHECK(std::cin>>count && count==15);
    for(int i=0;i<count;i++){
        int n;
        CHECK(std::cin>>n && n>=4);
        Vec a{},b{},end{};
        for(int j=0;j<n;j++){
            Vec at,out;
            float width;
            CHECK(std::cin>>at.x>>at.z>>width>>out.x>>out.z);
            Vec approach=at+out*1.67f,inside=at-out*1.67f;
            CHECK(underCanopy(inside,closed) && !underCanopy(approach,closed));
            // Test both shoulders as well as the centreline. A clear
            // opening alone misses a partition just inside a firing booth.
            const Vec side=Vec{out.z,-out.x}*std::min(1.015f,width*.5f-.684f);
            for(auto shift:{side,Vec{},side*(-1.f)}){
                if(!nav::walkable(approach+shift,inside+shift,closed))
                    throw std::runtime_error("Obstructed works door "+std::to_string(i)+"/"+std::to_string(j));
                Actor player{};
                player.hp=maxHealth;
                player.pos=approach+shift;
                for(int t=0;t<32;t++){
                    Vec step=out*(-3.34f/32);
                    walkPlayer(player,step,closed);
                }
                CHECK(dist(player.pos,inside+shift)<.003f);
            }
            hollows+=nav::horrorWalk(approach,inside,closed,nav::hollowBodies[0]);
            if(!j){a=inside;end=out;}
            if(end.x*out.x+end.z*out.z<-.99f)b=inside;
            doors++;
        }
        // Keep the long route indoors, even with all the shutters down.
        vector<Vec> path;
        CHECK(dist(a,b)>35 && nav::path(a,b,closed,path));
        auto last=a;
        for(auto q=path.rbegin();q!=path.rend();q++){
            CHECK(underCanopy(*q,closed) && nav::walkable(last,*q,closed));
            last=*q;
        }
        CHECK(dist(last,b)<.12f);
    }
    CHECK(doors==100 && hollows>=85);
    std::cout<<count<<" factory crossings and "<<doors<<" exits, "<<hollows<<" wide enough for a Hollow\n";
}

void shops(){
    int mechanical=0,optical=0;
    for(int i=0;i<int(world(open).sites.size());i++){
        const auto &s=world(open).sites[i];
        const bool kerr=string(s.name)=="Kerr's fittings",lens=string(s.name)=="Collimator sights";
        if(!kerr && !lens)continue;
        mechanical+=kerr;
        optical+=lens;
        CHECK(!s.level && s.pool==Pool::Tackle && inside(s.display(),world(open).rooms[kerr?2:1]));
        CHECK(standingRoom(s,0,open));
        for(int draw=0;draw<128;draw++){
            Loot parts;
            stockContainer(parts,1991+draw,open,i,draw%7);
            auto &b=parts.bag;
            const int metal=b[Spur]+b[Walnut]+b[Rake]+b[Post]+b[Strut]+b[Cradle]+b[Choke]+b[Stub]+b[QuickMag];
            const int glass=b[Pinpoint]+b[Prism]+b[Oracle]+b[Horizon];
            CHECK(metal==int(kerr) && glass==int(lens));
        }
    }
    CHECK(mechanical==1 && optical==1);
}

// Old DC17 saves have a single byte for both job sets. The extra
// contracts live in an optional extension preceding the wardrobe data.
void careers(){
    auto g=std::make_unique<Game>(1991);
    auto &p=g->user[0];
    p.done=storyMask;
    for(auto [active,held]:{std::pair{0,0},std::pair{1<<HomeVisit,1<<LongFocus},
                           std::pair{1<<GuardPost,1<<Darkroom},std::pair{0,jobMask^storyMask}}){
        p.accepted=active;
        p.secured=held;
        std::stringstream data;
        CHECK(writeProfile(data,p));
        const auto bytes=data.str();
        CHECK(bytes.find("JB02")!=string::npos);
        Profile copy;
        CHECK(readProfile(data,copy));
        CHECK(copy.accepted==active && copy.secured==held);
        std::ostringstream again;
        CHECK(writeProfile(again,copy) && bytes==again.str());
    }
    p.accepted=p.secured=1<<LongFocus;
    CHECK(!p.valid());
    p.done=p.secured=0;
    p.accepted=1<<Vale4;
    CHECK(!p.valid());
    p.accepted=1<<jobCount;
    CHECK(!p.valid());
}
}
int main(){
    try{
        survey();
        factories();
        shops();
        careers();
        return 0;
    }catch(const std::exception &e){
        std::cerr<<"Blackpine Works / "<<e.what()<<"\n";
        return 1;
    }
}
