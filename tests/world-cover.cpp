// Sight and damage use the same local, live and replayed geometry.
#include "game.hpp"
#include "studio-bundle.hpp"
#include <filesystem>
#include <cstring>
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
    m.lifts.resize(1);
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
        // A stand straddling a cell boundary hides a low silhouette while
        // leaving the standing head visible. It is neither glass nor armour.
        m.blocks.clear();
        m.bushes={{{8,8},3,3,1.41f}};
        resetSpatial(studio);
        stage(g,{8,5},{8,11});
        CHECK(g.sight(guard,0));
        g.a[0].pose=2;
        CHECK(!g.sight(guard,0));
        const Ray low{{8,5},{8,11},height+1.48f,height+.34f};
        CHECK(low.loss(g.bits)==0 && low.loss(g.bits,true)==0);
        // One shrub is deep enough to break prone contact. Crouching in
        // the same place needs more cover. A remembered target cannot be
        // shot through a stand after breaking contact.
        m.bushes[0].h=1.9f;
        m.bushes[0].d=1.24f;
        resetSpatial(studio);
        CHECK(!g.sight(guard,0) && !g.fireGuard(guard,0,14));
        g.a[0].pose=1;
        CHECK(g.sight(guard,0));
        m.bushes[0].d=1.45f;
        resetSpatial(studio);
        CHECK(!g.sight(guard,0));
        g.a[0].pose=0;
        CHECK(g.sight(guard,0));
        g.a[0].pose=2;
        // A narrow stand attenuates, including at the non-zero ground
        // levels above. Overlapping volumes may not double its depth.
        m.bushes[0].d=.96f;
        resetSpatial(studio);
        const float single=g.exposure(guard,0);
        CHECK(single>0 && single<.5f);
        m.bushes.push_back(m.bushes.front());
        resetSpatial(studio);
        CHECK(std::abs(single-g.exposure(guard,0))<.0001f);
        for(auto &b:m.bushes)b.y=2;
        resetSpatial(studio);
        CHECK(g.exposure(guard,0)>single);
        // Stay inside a freestanding crown. At range a crouch breaks
        // recognition. Standing exposes the head. Leaves cannot stop a
        // shot, and a guard close enough to bump into us still sees us.
        m.bushes={{{8,8},2.24f,2.24f,1.24f,0,-7}};
        resetSpatial(studio);
        stage(g,{8,-5},{8,8});
        auto &target=g.a[0];
        CHECK(!blocked(target.pos,g.bits));
        CHECK(g.sight(guard,0));
        CHECK(brushPace(target,g.bits,true)<brushPace(target,g.bits,false));
        target.pose=1;
        CHECK(!g.sight(guard,0));
        const Ray shot{{8,-5},{8,8},height+1.32f,height+.83f};
        CHECK(shot.loss(g.bits,true)==0 && shot.loss(g.bits)==0);
        target.pose=2;
        CHECK(!g.sight(guard,0));
        g.a[guard].pos={8,6};
        CHECK(g.sight(guard,0));
        target.deck=3;
        CHECK(brushPace(target,g.bits,true)==1);
        // A ray past a rounded corner crosses the box but misses the bush.
        stage(g,{5,9.35f},{9.35f,5});
        g.a[0].pose=2;
        CHECK(g.exposure(guard,0)>.99f);
        m.bushes.clear();
        resetSpatial(studio);
    }
}

// Compiled districts and live edits must agree on routes, lights and finishes.
void fixtures(const std::filesystem::path &dir) {
    for(int area:mapSize::rotation){
        const auto &map=trial::layout(area);
        const auto indices=map.streetlights;
        CHECK(!indices.empty());
        const auto beams=map.beams;
        CHECK(beams.size()==indices.size());
        const auto stairs=map.stairs;
        vector<std::pair<uint32_t,vector<uint8_t>>> floors;
        vector<vector<uint8_t>> upper;
        const auto panes=map.panes;
        CHECK(panes.size()>0 && panes.size()<=Glazing::capacity);
        const size_t windowBytes=8+panes.size()*28;
        size_t floorBytes=12+stairs.size()+windowBytes;
        for(auto &r:map.interiors) {
            CHECK(r.columns && !r.finishes.empty());
            floors.emplace_back(r.columns,r.finishes);
            upper.push_back(r.upper);
            floorBytes+=16+r.finishes.size()+r.upper.size();
        }
        auto bytes=studio::readLayout((dir/(string(mapSize::slug(area))+".layout.bin")).string());
        const auto lenses=8+9*beams.size();
        const auto tail=8+4*indices.size()+lenses;
        CHECK(bytes.size()>tail+floorBytes && !floors.empty());
        const size_t at=bytes.size()-floorBytes;
        CHECK(std::equal(bytes.begin()+at,bytes.begin()+at+4,"FLRS"));
        CHECK(trial::loadLiveLayout(area,bytes));
        const auto &live=trial::layout(area);
        CHECK(live.streetlights==indices);
        CHECK(live.beams.size()==beams.size());
        for(size_t i=0;i<beams.size();++i){
            CHECK(dist(live.beams[i].direction,beams[i].direction)<.0001f);
            CHECK(live.beams[i].yard==beams[i].yard);
        }
        CHECK(live.panes.size()==panes.size());
        const auto pane=bytes.size()-windowBytes;
        CHECK(std::equal(bytes.begin()+pane,bytes.begin()+pane+4,"PANE"));
        for(size_t i=0;i<panes.size();++i) {
            const auto &p=live.panes[i], &q=panes[i];
            CHECK(dist(p.pos,q.pos)<.001f && dist(p.normal,q.normal)<.001f &&
                std::abs(p.sill-q.sill)<.001f && std::abs(p.height-q.height)<.001f &&
                std::abs(p.width-q.width)<.001f);
        }
        CHECK(live.stairs.size()==stairs.size() && live.interiors.size()==floors.size());
        // The generated C++ floors round coordinates to millimetres. The live
        // payload carries original floats including the rotated building axis.
        size_t stepBytes=8;
        for(size_t i=0;i<stairs.size();++i) {
            const auto &u=live.stairs[i], &v=stairs[i];
            CHECK(u.tread==v.tread && std::abs(u.landing-v.landing)<.001f);
            CHECK(u.runs.size()==v.runs.size() && u.guards.size()==v.guards.size());
            if(v.runs.empty())continue; // freestanding stairs have no entry
            stepBytes+=16+28*v.runs.size()+17*v.guards.size();
            CHECK(dist(u.departure(),v.departure())<.01f);
            int branch=0;
            for(size_t j=0;j<v.runs.size();++j) {
                const auto &a=u.runs[j], &b=v.runs[j];
                CHECK(dist(a.a,b.a)<.001f && dist(a.b,b.b)<.001f);
                CHECK(std::abs(a.span-b.span)<.001f);
                CHECK(std::abs(a.lo-b.lo)<.001f && std::abs(a.hi-b.hi)<.001f);
                if(b.hi==1) {
                    CHECK(dist(u.arrival(branch),v.arrival(branch))<.01f);
                    ++branch;
                }
            }
            CHECK(branch>=1);
            for(size_t j=0;j<v.guards.size();++j) {
                const auto &a=u.guards[j], &b=v.guards[j];
                CHECK(dist(a.a,b.a)<.001f && dist(a.b,b.b)<.001f && a.gate==b.gate);
            }
        }
        CHECK(stepBytes>8 && at>=tail+stepBytes);
        const size_t step=at-tail-stepBytes;
        CHECK(std::equal(bytes.begin()+step,bytes.begin()+step+4,"STEP"));
        for(size_t i=0;i<floors.size();++i) {
            CHECK(live.interiors[i].columns==floors[i].first);
            CHECK(live.interiors[i].finishes==floors[i].second);
            CHECK(live.interiors[i].upper==upper[i]);
        }
        auto invalid=bytes;
        const auto beam=at-lenses;
        CHECK(std::equal(bytes.begin()+beam,bytes.begin()+beam+4,"BEAM"));
        invalid[beam+16]=2; // unknown fitting
        CHECK(!trial::loadLiveLayout(area,invalid));
        invalid=bytes;
        std::fill(invalid.begin()+beam+8,invalid.begin()+beam+16,0);
        CHECK(!trial::loadLiveLayout(area,invalid)); // zero direction
        invalid=bytes;
        invalid.erase(invalid.begin()+beam,invalid.begin()+at);
        CHECK(trial::loadLiveLayout(area,invalid)); // earlier plan with bare lamp indices
        CHECK(live.beams.empty() && live.streetlights==indices);
        CHECK(trial::loadLiveLayout(area,bytes));
        invalid=bytes;
        std::fill(invalid.begin()+step+16,invalid.begin()+step+20,0); // empty run table
        CHECK(!trial::loadLiveLayout(area,invalid));
        invalid.assign(bytes.begin(),bytes.begin()+step+stepBytes-1);
        CHECK(!trial::loadLiveLayout(area,invalid));
        invalid=bytes;
        std::fill(invalid.begin()+pane+16,invalid.begin()+pane+24,0); // first normal
        CHECK(!trial::loadLiveLayout(area,invalid));
        invalid=bytes;
        std::fill(invalid.begin()+pane+4,invalid.begin()+pane+8,255);
        CHECK(!trial::loadLiveLayout(area,invalid));
        invalid=bytes;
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
        CHECK(!trial::loadLiveLayout(area,invalid)); // v5 always carries a pane table
        invalid.resize(beam);
        // A pre-STEP layout still loads its lamps and takes the old stair path.
        invalid.erase(invalid.begin()+step,invalid.begin()+step+stepBytes);
        // Reconstruct v4 site rows. It had a single upstairs medical
        // flag, so an unmodified v5 site table is not a legacy fixture.
        auto legacy=[](vector<uint8_t> &data,const trial::Layout &l) {
            data[4]=4;
            auto word=[&](size_t at){uint32_t n;std::memcpy(&n,data.data()+at,4);return n;};
            for(size_t i=8;i+4+l.sites.size()*40<=data.size();i++) {
                if(word(i)!=l.sites.size())continue;
                const size_t first=i+4;
                bool ok=true;
                for(size_t j=0;j<l.sites.size();++j) {
                    const size_t row=first+40*j;
                    if(data[row+28]!=unsigned(l.sites[j].pool) || data[row+29]!=l.sites[j].level) {ok=false;break;}
                }
                if(!ok)continue;
                for(size_t j=0;j<l.sites.size();++j) {
                    auto &flag=data[first+40*j+29];
                    flag=uint8_t(flag && l.sites[j].pool==Pool::Medic);
                }
                return true;
            }
            return false;
        };
        CHECK(legacy(invalid,live));
        CHECK(trial::loadLiveLayout(area,invalid));
        CHECK(trial::layout(area).panes.empty());
        CHECK(trial::layout(area).interiors[0].finishes.empty());
        for(auto &s:trial::layout(area).stairs)CHECK(!s.tread && s.runs.empty() && s.guards.empty());
        std::fill(invalid.end()-4,invalid.end(),255);
        CHECK(!trial::loadLiveLayout(area,invalid));
        invalid.pop_back();
        CHECK(!trial::loadLiveLayout(area,invalid));
        CHECK(trial::layout(area).streetlights==indices);
        // Legacy v4 data ends after stairs. Never reuse the last index.
        // Remove the malformed lamp table while retaining the v4 sites.
        invalid.resize(step);
        CHECK(trial::loadLiveLayout(area,invalid));
        CHECK(trial::layout(area).streetlights.empty());
        CHECK(trial::layout(area).beams.empty());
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
