// Sight and damage use the same local, live and replayed geometry.
#include "game.hpp"
#include "studio-bundle.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace {
#define CHECK(test) do { if(!(test)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #test); } while(false)
constexpr int guard=clients;
constexpr int studio=2;
void stage(Game &g,Vec from,Vec to) {
    auto &v=g.a[guard];
    v={};
    v.pos=from;
    v.faction=1;
    v.hp=80;
    v.yaw=std::atan2(to.x-from.x,from.z-to.z);
    g.a[0]={};
    g.a[0].pos=to;
    g.a[0].hp=maxHealth;
    g.a[0].yaw=v.yaw+pi;
    auto &b=g.bots[guard];
    b={};b.target=0;b.goal=to;b.seen=g.time;
    b.issued=Kit{Vesper};
    g.effects.clear();g.events.clear();
}

void blockedShot(Game &g){
    const auto &v=g.a[guard], &p=g.a[0];
    CHECK(!g.sight(guard,0));
    CHECK(!g.fireGuard(guard,0,14));
    CHECK(g.bots[guard].firedRounds==0 && g.effects.empty());
    const Ray line{v.view(),p.view(),v.eye(g.bits)-.14f,p.eye(g.bits)-.14f};
    CHECK(line.loss(g.bits)==1);
    const auto shot=g.sweep(guard,line,Kit{Vesper}.pulse(),g.bits,0);
    CHECK(shot.loss==1 && shot.target<0 && shot.trail.kind==Fx::Surface);
    g.pulseDamage(guard,shot,90,Impact::Militia,Harm::Spark);
    CHECK(g.a[0].hp==maxHealth);
    g.npcAttack(guard,0,19,true);
    if(g.a[0].hp!=maxHealth)std::cerr<<"Hidden victim hit from "<<v.pos.x<<", "<<v.pos.z<<" to "<<p.pos.x<<", "<<p.pos.z<<" at y "<<p.eye(g.bits)<<"\n";
    CHECK(g.a[0].hp==maxHealth);
}

// Set up a small lane at a deliberately nonzero datum. The spatial index,
// game actors, door animation, shutter, terrain and flight tests are real.
void synthetic(Game &g) {
    g.bits=WorldState(0,studio);
    g.time=420;
    auto &m=trial::mutableLayout(studio);
    m.blocks.clear();m.trunks.clear();m.bushes.clear();m.doors.clear();
    m.lifts.front()={{20,20},{0,1},0};
    for(float height:{4.25f,-3.5f,0.f}) {
        auto &field=terrain::samples[studio];
        std::fill(std::begin(field),std::end(field),int16_t(height*256));
        for(bool cross:{false,true}){
            m.blocks.clear();
            m.doors={{{0,0},0,cross,1.8f}};
            resetSpatial(studio);
            const Vec axis=cross?Vec{1,0}:Vec{0,1};
            for(float sign:{-1.f,1.f}) {
                stage(g,axis*(2*sign),axis*(-2*sign));
                g.bits=WorldState(1,studio);
                CHECK(g.sight(guard,0));
                CHECK(g.fireGuard(guard,0,14));
                stage(g,axis*(2*sign),axis*(-2*sign));
                // The previous target is still remembered when the door closes.
                CHECK(g.sight(guard,0));
                g.bits.doors=0;
                blockedShot(g);
                g.bits.reverse(0);
                g.bits.position(0,16);
                CHECK(g.sight(guard,0));
                Vec offset={axis.z*.69f,axis.x*.69f};
                stage(g,offset+axis*(2*sign),offset-axis*(2*sign));
                blockedShot(g);
            }
        }
        m.doors.clear();
        g.bits=WorldState(0,studio);
        resetSpatial(studio);
        const Vec at=g.bits.shutter();
        stage(g,at+Vec{0,2},at-Vec{0,2});
        blockedShot(g);
        g.bits.liftTravel=44;
        CHECK(g.sight(guard,0));
        // Two panels at a grid boundary, an exposed corner and a low parapet.
        m.blocks={{{7,8},2.01f,.12f,3},{{9,8},2.01f,.12f,3}};
        resetSpatial(studio);
        for(float x:{6.02f,7.999f,8.f,8.001f,9.98f}){
            stage(g,{x-1.4f,6},{x+1.4f,10});
            blockedShot(g);
        }
        stage(g,{10.45f,6},{10.45f,10});
        CHECK(g.sight(guard,0));
        g.a[0].pos={8,10};
        blockedShot(g);
        m.blocks={{{8,8},4,.15f,1.56f}};
        resetSpatial(studio);
        stage(g,{8,6},{8,10});
        CHECK(g.sight(guard,0));
        // Eye height is clear. The lower firing line is behind the parapet.
        CHECK(!g.fireGuard(guard,0,14));
        g.a[0].pose=2;
        blockedShot(g);
    }
}

// Compiled districts and live edits must agree on lights and floor finishes.
void fixtures(const std::filesystem::path &dir) {
    const char *names[]={"switchyard","breakwater","meridian"};
    for(int area=0;area<3;area++){
        const auto &map=trial::layout(area);
        const auto indices=map.streetlights;
        CHECK(!indices.empty());
        vector<uint8_t> stairs;
        vector<std::pair<uint32_t,vector<uint8_t>>> floors;
        for(auto &s:map.stairs)stairs.push_back(s.tread);
        size_t floorBytes=12+stairs.size();
        for(auto &r:map.interiors) {
            CHECK(r.columns && !r.finishes.empty());
            floors.emplace_back(r.columns,r.finishes);
            floorBytes+=8+r.finishes.size();
        }
        auto bytes=studio::readLayout((dir/(string(names[area])+".layout.bin")).string());
        const auto tail=8+4*indices.size();
        CHECK(bytes.size()>tail+floorBytes && !floors.empty());
        const size_t at=bytes.size()-floorBytes;
        CHECK(std::equal(bytes.begin()+at,bytes.begin()+at+4,"FLRS"));
        CHECK(trial::loadLiveLayout(area,bytes));
        const auto &live=trial::layout(area);
        CHECK(live.streetlights==indices);
        CHECK(live.stairs.size()==stairs.size() && live.interiors.size()==floors.size());
        for(size_t i=0;i<stairs.size();++i)CHECK(live.stairs[i].tread==stairs[i]);
        for(size_t i=0;i<floors.size();++i) {
            CHECK(live.interiors[i].columns==floors[i].first);
            CHECK(live.interiors[i].finishes==floors[i].second);
        }
        auto invalid=bytes;
        invalid.pop_back();
        CHECK(!trial::loadLiveLayout(area,invalid));
        invalid=bytes;
        auto columns=invalid.begin()+at+12+stairs.size();
        std::fill(columns,columns+4,0);
        CHECK(!trial::loadLiveLayout(area,invalid));
        invalid=bytes;
        invalid[at+8]=255; // bad tread or an inconsistent room count
        CHECK(!trial::loadLiveLayout(area,invalid));
        CHECK(trial::layout(area).interiors[0].finishes==floors[0].second);
        // A v4 bundle with lamps but no floor extension must clear old finishes.
        invalid.assign(bytes.begin(),bytes.begin()+at);
        CHECK(trial::loadLiveLayout(area,invalid));
        CHECK(trial::layout(area).interiors[0].finishes.empty());
        for(auto &s:trial::layout(area).stairs)CHECK(!s.tread);
        std::fill(invalid.end()-4,invalid.end(),255);
        CHECK(!trial::loadLiveLayout(area,invalid));
        invalid.pop_back();
        CHECK(!trial::loadLiveLayout(area,invalid));
        CHECK(trial::layout(area).streetlights==indices);
        // Legacy v4 data ends after stairs. Never reuse the last index.
        invalid.assign(bytes.begin(),bytes.begin()+at-tail);
        CHECK(trial::loadLiveLayout(area,invalid));
        CHECK(trial::layout(area).streetlights.empty());
        CHECK(trial::loadLiveLayout(area,bytes));
    }
}
// Read optional World Studio audit probes, computed from the rendered plan,
// and trace them through the actual C++ binary layout after live reload.
void probes(Game &g,const std::filesystem::path &file) {
    auto bin=file;bin.replace_extension(".layout.bin");
    CHECK(trial::loadLiveLayout(studio,bin.string()));
    g.bits=WorldState(0x3fff,studio);
    g.bits.liftTravel=44;
    std::ifstream lines(file);
    Ray ray{};
    string label;
    int expected=0,total=0,failures=0;
    while(lines>>label>>expected>>ray.a.x>>ray.a.z>>ray.y>>ray.b.x>>ray.b.z>>ray.h){
        for(int reverse=0;reverse<2;++reverse){
            const bool hidden=ray.loss(g.bits)>0;
            const auto hit=g.sweep(guard,ray,{},g.bits,Game::NoTarget);
            if(hidden!=bool(expected) || (hit.loss>=1)!=bool(expected)) {
                if(++failures<=6)std::cerr<<file.stem()<<" "<<label<<" at "<<ray.a.x<<", "<<ray.a.z<<" expected "<<expected<<" blocked, sight loss "<<hidden<<", flight loss "<<hit.loss<<"\n";
            }
            ++total;
            std::swap(ray.a,ray.b);std::swap(ray.y,ray.h);
        }
    }
    CHECK(lines.eof() && total>0);
    std::cout<<file.stem()<<"   "<<total<<" cover rays, "<<failures<<" failures\n";
    CHECK(failures==0);
}
void live(const std::filesystem::path &dir) {
    uint64_t rev=0;
    string line;
    std::ifstream in(dir/"kestrel2.rev");
    CHECK(bool(std::getline(in,line)));
    rev=std::stoull(line.substr(4));
    const auto prefix=dir.string()+"/";
    studio::Bundle pair;
    CHECK(pair.load(prefix,rev));
    CHECK(trial::loadLiveLayout(studio,pair.layout));
    auto mesh=pair.mesh;
    CHECK(!pair.load(prefix,rev+1));
    CHECK(mesh==pair.mesh);
    CHECK(!pair.load(prefix+"missing/",rev));
    CHECK(mesh==pair.mesh);
    std::cout<<"Matched live geometry installed. Stale and missing pairs left the previous mesh intact.\n";
}
} // namespace

int main(int argc,char **argv) try {
    auto game=std::make_unique<Game>(1986);
    for(int i=1;i<argc;++i) {
        if(string(argv[i])=="--lamps" && i+1<argc)fixtures(argv[++i]);
        else if(std::filesystem::is_directory(argv[i]))live(argv[i]);
        else probes(*game,argv[i]);
    }
    synthetic(*game);
    std::cout<<"Sight, live cover, door travel, shutters, stance and guard damage passed\n";
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
