// Exercise exported raid geometry, live sliding leaves and real actors.
// A sweep must never take a shortcut that the posed body cannot follow.
#include "navigation.hpp"
#include "district-activity.hpp"
#include "horror-contact.hpp"
#include "rooms.hpp"
#include "net.hpp"
#include <cstdio>
#include <stdexcept>
using namespace dc;
namespace {
using nav::Hull;
constexpr auto op=nav::body(Visitor::Operator);
constexpr auto collector=nav::body(Visitor::Collector);
constexpr auto rasp=nav::hollowBodies[Rasp];
int district;
#define CHECK(x) do {if(!(x))throw std::runtime_error(std::to_string(district)+" "+__func__+" line "+std::to_string(__LINE__)+" "+#x);}while(0)
float bearing(Vec v){return std::atan2(v.x,-v.z);}
Actor monster(int kind) {
    Actor v{};
    v.hp=255;v.faction=2;
    v.look=uint8_t(kind<4?kind<<4:((kind-4)<<4)|8);
    return v;
}
void checkLegs(Vec at,WorldState bits,Hull hull,const vector<Vec> &route) {
    for(auto n=route.rbegin();n!=route.rend();++n) {
        CHECK(nav::horrorWalk(at,*n,bits,hull));
        at=*n;
    }
}
bool alternate(WorldState bits,const trial::Interior &building) {
    const auto &doors=trial::layout(district).thresholds;
    for(int a=building.first;a<building.first+building.doors;++a) {
        const auto &d=doors[a];
        if(d.width>=2*collector.radius || !nav::fits(d.at,bits,op))continue;
        const Vec from=d.at+d.out*2.42f;
        if(!nav::fits(from,bits,collector))continue;
        for(int b=building.first;b<building.first+building.doors;++b) {
            const auto &wide=doors[b];
            const Vec to=wide.at-wide.out*1.28f;
            if(wide.width<2*collector.radius || !nav::fits(to,bits,collector) ||
               nav::horrorWalk(from,to,bits,collector))continue;
            vector<Vec> path;
            if(!nav::horrorPath(from,to,bits,collector,path))continue;
            CHECK(path.size()>1 && dist(path.front(),to)<.001f);
            checkLegs(from,bits,collector,path);
            CHECK(nav::approach(from,to,bits,collector,path) && dist(path.front(),to)<.001f);
            checkLegs(from,bits,collector,path);
            return true;
        }
    }
    return false;
}
void openings(WorldState bits) {
    const auto &layout=trial::layout(district);
    int tall=0,narrow=0,pass=0,turn=0;
    for(const auto &d:layout.thresholds) {
        Vec from=d.at+d.out*1.36f,to=d.at-d.out*1.36f;
        CHECK(nav::walkable(from,to,bits,.36f));
        const bool small=nav::horrorWalk(from,to,bits,op);
        if(small)++pass;
        // Fit in plan with the very same shoulders. The lintel alone
        // must stop the taller profile, even with every shutter raised.
        if(!small && nav::horrorWalk(from,to,bits,{op.radius,1.82f}))++tall;
        if(small && d.width<collector.radius*2) {
            ++narrow;
            CHECK(!nav::horrorWalk(from,to,bits,collector));
        }
        for(int k=0;k<4+visitorCount+2;k++){
            Hull h=k<4+visitorCount?nav::body(monster(k)):k==4+visitorCount?nav::choirBody:nav::tideBody;
            if(d.width+.005f>=2*h.radius)continue;
            const Vec tangent{-d.out.z,d.out.x};
            CHECK(!nav::horrorWalk(from,to,bits,h));
            CHECK(!nav::horrorWalk(from+tangent*.57f,to-tangent*.57f,bits,h));
        }
    }
    for(auto &house:layout.interiors)if(alternate(bits,house))++turn;
    std::printf("District %d / %zu doors / %d low / %d narrow / %d Operator / %d alternate routes\n",
        district,layout.thresholds.size(),tall,narrow,pass,turn);
    CHECK(tall>0 && narrow>0 && pass>0 && turn>0);
}
void shutters(Game &g,WorldState bits) {
    for(const auto &d:trial::layout(district).thresholds) {
        const int gate=d.gate;
        if(gate<0 || d.width<2*collector.radius)continue;
        auto from=d.at+d.out*1.25f,to=d.at-d.out*1.25f;
        if(!nav::horrorWalk(from,to,bits,collector))continue;
        // Same geometry. A runner, the Operator and the Collector can
        // cross in sequence, well before the motor has finished.
        bool personOnly=false,operatorOnly=false;
        for(int left=WorldState::travel;left>=0;--left){
            bits.position(gate,left);
            const bool slim=nav::horrorWalk(from,to,bits,op);
            const bool wide=nav::horrorWalk(from,to,bits,collector);
            if(nav::walkable(from,to,bits) && !slim)personOnly=true;
            if(slim && !wide)operatorOnly=true;
            CHECK(!wide || slim);
        }
        CHECK(personOnly && operatorOnly);
        g.bits=bits;
        auto &v=g.a[firstVisitor];
        v=monster(4+int(Visitor::Collector));
        v.pos=d.at;
        g.shiftDoor(gate);
        for(int i=0;i<WorldState::travel;i++){
            g.slideDoors();
            CHECK(nav::fits(v.pos,g.bits,collector));
        }
        CHECK(open(g.bits,gate));
        v.pos=from;
        g.shiftDoor(gate);
        for(int i=0;i<WorldState::travel;++i)g.slideDoors();
        CHECK(!open(g.bits,gate) && !nav::horrorWalk(from,to,g.bits,op));
        v={};
        return;
    }
    throw std::runtime_error("Missing roller door for shutter check");
}
void pursuit(Game &g,WorldState bits) {
    const int id=clients+1;
    auto &v=g.a[id];
    g.bits=bits;
    for(const auto &d:trial::layout(district).thresholds) {
        const auto from=d.at+d.out*4.f,to=d.at-d.out*1.f;
        if(!nav::walkable(from,to,bits) || !nav::fits(from,bits,rasp) ||
           !nav::horrorWalk(from,to,bits,op) ||
           !nav::horrorWalk(from,d.at+d.out*2.5f,bits,rasp))continue;
        auto &b=g.bots[id];b={};b.goal=to;b.alert=true;b.clashUntil=g.time+300;
        v=monster(Rasp);v.yaw=bearing(to-from);v.pos=from;
        g.a[0].pos=to;g.a[0].hp=100;
        vector<Vec> path;
        CHECK(!nav::horrorPath(from,to,bits,rasp,path));
        if(!nav::approach(from,to,bits,rasp,path))continue;
        CHECK(!path.empty() && acoustic::roomAt(path.front(),bits)<0);
        checkLegs(from,bits,rasp,path);
        // A rounded chest can project into an opening until the two
        // jambs touch its sides. The centre must stay outside this chord.
        CHECK(d.width<2*rasp.radius);
        const float limit=std::sqrt(rasp.radius*rasp.radius-.25f*d.width*d.width);
        auto outside=[&]{
            const Vec delta=v.pos-d.at;
            return delta.x*d.out.x+delta.z*d.out.z>=limit-.01f;
        };
        for(int i=0;i<125;i++){
            g.walkNpc(id,d.out*-.04f);
            CHECK(outside() && nav::fits(v.pos,bits,rasp));
        }
        std::printf("District %d / pursuit from %.2f %.2f / width %.2f / stopped %.2f from opening\n",
                    district,from.x,from.z,d.width,dist(v.pos,d.at));
        CHECK(dist(v.pos,from)>1.f);
        g.knock[id]=d.out*-7.f;
        for(int i=0;i<20;i++)g.displace();
        CHECK(outside() && nav::fits(v.pos,bits,rasp));
        v.pos=from;
        b.rushing=g.time+55;
        while(b.rushing>g.time) {
            CHECK(g.hunt(id));
            CHECK(outside() && nav::fits(v.pos,bits,rasp));
            ++g.time;
        }
        CHECK(!b.rushing && g.a[0].hp==100 && outside());
        g.a[0]={};v={};b={};
        // The exact same pursuit is a legal straight run for an Operator.
        auto &small=g.a[firstVisitor];
        small=monster(4+int(Visitor::Operator));small.pos=from;
        auto &patrol=g.bots[firstVisitor];
        patrol={};patrol.goal=to;patrol.clashUntil=g.time+200;
        for(int i=0;i<150 && dist(small.pos,to)>.02f;++i,++g.time){
            const Vec offset=nav::stalk(g,firstVisitor)-small.pos;
            CHECK(offset.len()>.001f);
            g.walkNpc(firstVisitor,offset*(std::min(.05f,offset.len())/offset.len()));
            CHECK(nav::fits(small.pos,bits,op));
        }
        CHECK(dist(small.pos,to)<.02f);
        small={};patrol={};
        return;
    }
    throw std::runtime_error("No residential approach to exercise");
}
void reservations() {
    int count=0,named=0;
    for(int seed=0;seed<16;seed++) {
        auto g=std::make_unique<Game>(731u+seed*97097u);
        CHECK(g->selectDistrict(district));
        int residentsNow=0,hollows=0;
        for(auto &v:g->a)if(v.hp>0 && v.faction==2){
            CHECK(nav::fits(v.pos,g->bits,nav::body(v).lifted(v.jump)));
            CHECK(nav::roamingStart(v.pos,g->bits,nav::body(v)));
            if(v.named()){++named;++residentsNow;}else ++hollows;
            ++count;
        }
        CHECK(residentsNow==residents && hollows==activity::plan(district).hollows());
    }
    std::printf("District %d / %d legal arrivals including %d named\n",district,count,named);
}
// Real starts where a Hollow had space to forage but its longer
// patrols across the block all ran into the backs of buildings.
void yardPatrol() {
    // The last two starts watch the civic crossing and the Blackpine log yard.
    constexpr int patrols[]={25,9,7,24,13};
    static_assert(districtCount<=std::size(patrols));
    const int id=patrols[district];
    const unsigned run=district==2?5u:0u;
    auto g=std::make_unique<Game>(144451u+run*0x9e3779b9u);
    CHECK(g->selectDistrict(district) && g->command(0,{Action::Deploy}));
    const auto &v=g->a[id];
    const Vec start=v.pos;
    CHECK(v.hp>0 && v.faction==2 && !v.named());
    for(int i=0;i<300;++i) {
        Vec before=v.pos;
        g->step();
        CHECK(nav::horrorWalk(before,v.pos,g->bits,nav::body(v)));
        if(dist(start,v.pos)>.5f)return;
    }
    throw std::runtime_error("Yard patrol never left its nest");
}
// The Porter in the west of Meridian used to choose patrol points
// outside a room whose entrances are too small for it. It needs a
// short route indoors even with no sound or target to investigate.
void indoorPatrol() {
    auto g=std::make_unique<Game>(144451u+2u*0x9e3779b9u);
    CHECK(g->selectDistrict(district) && g->command(0,{Action::Deploy}));
    for(int j=0;j<actors;++j)if(j!=firstVisitor)g->a[j]={};
    const auto &v=g->a[firstVisitor];
    const auto start=v.pos;
    const int room=acoustic::roomAt(start,g->bits);
    CHECK(v.visitor()==Visitor::Porter && room>=0);
    float travel=0;
    for(int i=0;i<480;++i,++g->time){
        const Vec before=v.pos;
        g->visitorTurn(firstVisitor);
        CHECK(nav::horrorWalk(before,v.pos,g->bits,nav::body(v)));
        CHECK(acoustic::roomAt(v.pos,g->bits)==room);
        travel=std::max(travel,dist(start,v.pos));
    }
    CHECK(travel>1.f);
}
void luggage(Game &g){
    int safe=0,declined=0;
    CHECK(g.command(0,{Action::Deploy}));
    g.bits.unlatched=7;
    for(int id=1;id<actors;id++)g.a[id]={};
    g.time=890;
    const auto &sites=world(g.bits).sites;
    for(int i=0;i<int(sites.size());i++)if(sites[i].luggage()){
        const Site &site=sites[i];
        g.a[0].pos=site;
        CHECK(g.reachable(0,i));
        while(!BagWake::triggers(g.raidSeed,district,i))++g.raidSeed;
        const auto original=g.loot[i];
        if(!g.snareBag(0,i)){
            CHECK(g.loot[i].bag==original.bag && !g.loot[i].searched && g.reachable(0,i));
            ++declined;
            continue;
        }
        const auto &v=g.a[BagWake::slot];
        CHECK(v.emerging() && nav::fits(v.pos,g.bits,nav::body(v)));
        CHECK(acoustic::roomAt(v.pos,g.bits)==acoustic::roomAt(site,g.bits));
        CHECK(dist(g.bags.center(site),v.pos)<.02f);
        Snapshot state{};
        CHECK(decodeSnapshot(encodeSnapshot(g,0),state));
        CHECK(dist(state.bags.center(site),v.pos)<.02f);
        ++safe;
        g.loot[i]=original;g.bait={};g.bags={};g.a[BagWake::slot]={};
    }
    std::printf("District %d / %d legal luggage encounters / %d searches kept intact\n",district,safe,declined);
    CHECK(safe && declined);
}
// Exercise the actual animated vertices at a closed door. Whole-body
// collision can be correct while the end of a strike crosses a thin leaf.
// Test the animated vertices on a narrow open door as well as the hull.
// Check the ends of both jambs and the lintel, even on sloping ground.
void jambs(Renderer &r,WorldState bits) {
    for(const auto &d:trial::layout(district).thresholds) {
        const Vec from=d.at+d.out*3.f,to=d.at-d.out*1.2f;
        if(d.width>=2*rasp.radius || !nav::fits(from,bits,rasp) ||
           !nav::horrorWalk(from,to,bits,op))continue;
        Actor big=monster(Rasp);
        big.pos=from;
        for(int i=0;i<100;i++)nav::moveHorror(big,d.out*-.04f,bits);
        if(dist(big.pos,d.at)>2.18f)continue;
        vector<Block> walls;
        const Vec reach{5,5};
        spatial(bits).visitSolids(d.at-reach,d.at+reach,[&](const Block &wall){
            if(inside(d.at,wall,4.f))walls.push_back(wall);
        });
        CHECK(!walls.empty());
        int count=0;
        for(int kind:{int(Rasp),4+int(Visitor::Operator)}) {
            Actor v=monster(kind);
            const bool rush=kind==Rasp;
            for(int i=0;i<=16;++i) {
                v.pos=rush ? big.pos : d.at+d.out*(1.2f-.15f*i);
                v.yaw=bearing(d.out*-1)+(rush?.61f:0.f)*(i-8)/8.f;
                v.speed=4.85f;
                v.stride=uint8_t(i*3);
                v.animate(rush?Gesture::Strike:Gesture::Rest,i/16.f);
                // Let the real ceiling limit the height of the spring.
                if(rush)v.jump=nav::safeRise(v,.64f*i*(16-i)/64,bits);
                const auto hull=nav::body(v).lifted(v.jump);
                CHECK(nav::fits(v.pos,bits,hull));
                r.data.clear();
                if(rush)r.hollow(v,3+i*tick,to,nullptr,&bits);
                else r.visitor(v,3+i*tick,to,nullptr,bits);
                CHECK(!r.data.empty());
                containReach(r.data,0,v.pos,bits,hull);
                for(const auto &wall:walls) {
                    const float low=elevation(wall,bits)+wall.y-elevation(v.pos,bits);
                    for(const auto &vertex:r.data) {
                        const V3 p=vertex.p;
                        if(p.y<=low || p.y>=low+wall.h)continue;
                        CHECK(!inside(Vec{p.x,p.z},wall));
                    }
                }
                ++count;
            }
        }
        std::printf("District %d / %d posed frames clear of open jambs and header\n",district,count);
        return;
    }
    throw std::runtime_error("Missing narrow door for animated test");
}
void poses(Renderer &r,WorldState bits) {
    bits.doors=0;
    int checked=0,contacts=0;
    for(int kind=0;kind<4+visitorCount;kind++) {
        Actor v=monster(kind);
        const auto h=nav::body(v);
        bool placed=false;
        for(const auto &door:world(bits).doors) {
            Vec normal=door.crosswise?Vec{1,0}:Vec{0,1};
            for(float sign:{-1.f,1.f}){
                Vec at=door+normal*(sign*(.137f+h.radius));
                // The facade and lintel can project beyond the gate.
                for(int n=0;n<24 && !nav::fits(at,bits,h);++n)
                    at=at+normal*(sign*.025f);
                if(!nav::fits(at,bits,h))continue;
                v.pos=at;v.yaw=bearing(door-at);
                auto leaf=door.shape();
                auto clipped=[&](const Vertex &vertex) {
                    const V3 p=vertex.p;
                    float y=p.y+elevation(at,bits)-elevation(door,bits);
                    return y>0 && y<leaf.h && inside(Vec{p.x,p.z},leaf);
                };
                for(int i=0;i<=12;i++) {
                    r.data.clear();v.stride=uint8_t(5*i);
                    v.speed=i?4.3f:0;
                    v.animate(i?Gesture::Strike:Gesture::Rest,i/12.f);
                    const float t=3+i*.081f;
                    if(v.named())r.visitor(v,t,door,nullptr,bits);
                    else r.hollow(v,t,door,nullptr,&bits);
                    CHECK(!r.data.empty());
                    bool contact=std::any_of(r.data.begin(),r.data.end(),clipped);
                    containReach(r.data,0,v.pos,bits,h);
                    CHECK(!std::any_of(r.data.begin(),r.data.end(),clipped));
                    contacts+=contact;
                }
                placed=true;
                break;
            }
            if(placed)break;
        }
        checked+=placed;
    }
    std::printf("District %d / posed %d builds at a door / %d extended poses stopped\n",district,checked,contacts);
    CHECK(checked==4+visitorCount && contacts>0);
}
}
int main(int argc,char **argv) {
    try {
        auto renderer=std::make_unique<Renderer>();
        CHECK(argc==2);renderer->anatomy.read(argv[1]);
        for(int area:mapSize::rotation){
            district=area;
            auto g=std::make_unique<Game>(7429);
            CHECK(g->selectDistrict(district));
            auto bits=g->bits;bits.doors=0x3fff;bits.unlatched=7;
            openings(bits);
            for(auto &v:g->a)v={};
            shutters(*g,bits);
            pursuit(*g,bits);
            jambs(*renderer,bits);
            poses(*renderer,bits);
            reservations();
            yardPatrol();
            if(district==2)indoorPatrol();
            g=std::make_unique<Game>(7429);
            CHECK(g->selectDistrict(district));
            luggage(*g);
        }
    } catch(const std::exception &ex) {
        std::fprintf(stderr,"%s\n",ex.what());return 1;
    }
}
