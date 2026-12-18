#include "navigation.hpp"
#include <cstdio>
#include <stdexcept>
using namespace dc;
#define CHECK(x) do {if(!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #x);} while(false)
namespace {
// Independent reference. Clip against every expanded rectangle, ignoring
// both the spatial index and the separating-axis test used by the planner.
bool footprint(Vec a,Vec b,WorldState bits,double r) {
    auto hit=[&](const Block &wall) {
        if (wall.y) return false;
        double lo=0,hi=1;
        auto clip=[&](double x,double y,double centre,double half) {
            half+=r;
            if (x==y) return std::abs(x-centre)<half;
            double u=(centre-half-x)/(y-x),v=(centre+half-x)/(y-x);
            lo=std::max(lo,std::min(u,v));
            hi=std::min(hi,std::max(u,v));
            return lo<hi;
        };
        return clip(a.x,b.x,wall.x,.5*wall.w) && clip(a.z,b.z,wall.z,.5*wall.d);
    };
    auto &d=world(bits);
    for (auto &w:d.blocks) if(hit(w))return false;
    for (auto &w:d.trunks) if(hit(w))return false;
    for (int i=0;i<int(d.doors.size());++i) if(gateContact(bits,i,d.doors[i],hit))return false;
    return true;
}
void sweeps(WorldState bits) {
    std::mt19937 rng(463);
    const auto &d=world(bits);
    auto point=[&] {return Vec{int(rng()%16801)*.01f-84,int(rng()%16801)*.01f-84};};
    int good=0;
    for (int j=0;j<5000;++j) {
        int i=j%WorldState::gates;
        bits.doors=uint16_t(rng()&0x3fff);
        bits.position(i,int(rng()%32));
        Vec a=point(),b=point();
        if (j%2) b=a+(b-a)*.063f;
        if (j%3==0) {
            Vec l=d.doors[i];
            a=l+Vec{point().x*.021f,-.95f};
            b=l+Vec{point().x*.021f,.95f};
        }
        float radius=j%5==0?.45f:.36f;
        bool free=nav::walkable(a,b,bits,radius);
        good+=free;
        // Floating-point equality on a tangent can legitimately go either way.
        CHECK(footprint(a,b,bits,radius+(free?-.00003:.00003))==free);
    }
    CHECK(good>300 && good<4600);
    CHECK(!nav::walkable({86,1},{80,0},bits));
}
void heavyRoutes(WorldState bits) {
    vector<Vec> path;
    std::mt19937 random(5019);
    for(float width:{.37f,.38f,.4f,.46f,.56f,.59f,.71f,.88f}) {
        auto point=[&] {
            for(;;) {
                Vec p{(int(random()%16400)-8200)*.01f,(int(random()%16400)-8200)*.01f};
                if(!blocked(p,bits,width))return p;
            }
        };
        int finished=0;
        for(int sample=0;sample<64;++sample) {
            Vec at=point(),goal=point();
            if(!nav::broadPath(at,goal,bits,width,path))continue;
            CHECK(!path.empty());
            int count=0;
            while(!path.empty() && ++count<500) {
                // Stop just short of the corner. Dropping it early can
                // strand a body even if both planned legs were legal.
                Vec corner=nav::nextCorner(at,bits,width,path);
                CHECK(footprint(at,corner,bits,width-.00003));
                float d=dist(at,corner);
                if(d>.22f)at=at+(corner-at)*(1-.14f/d);
                else at=corner;
            }
            CHECK(path.empty() && dist(at,goal)<.01f);
            ++finished;
        }
        CHECK(finished>=62);
    }
    if(!bits.district) {
        // A one-metre pinch on Kestrel's west wall. A Hart fits with
        // four cm on each side. The Bell, Ox and Undertide do not.
        Vec nook{-14.56f,.71f},outside{-22.f,2.f};
        CHECK(nav::broadPath(nook,outside,bits,profile(Visitor::Hart).radius,path));
        for(float r:{profile(Visitor::Bell).radius,profile(Visitor::Kiln).radius,Haunting::body}) {
            CHECK(!blocked(nook,bits,r) && !blocked(outside,bits,r));
            CHECK(!nav::broadPath(nook,outside,bits,r,path) && path.empty());
        }
    }
}
void follow(Vec from,Vec goal,WorldState bits,float pace) {
    vector<Vec> route;
    if (!nav::path(from,goal,bits,route)) {
        std::fprintf(stderr,"route %.3f,%.3f to %.3f,%.3f, blocked=%d,%d\n",from.x,from.z,goal.x,goal.z,
                     blocked(from,bits),blocked(goal,bits));
        CHECK(false);
    }
    CHECK(route.size()>=1 && dist(route.front(),goal)<.001f);
    for (auto it=route.rbegin();it!=route.rend();++it) {
        CHECK(footprint(from,*it,bits,.3599f));
        int steps=int(dist(from,*it)/(pace*tick))+8;
        while (dist(from,*it)>.02f && --steps>0) {
            Vec delta=*it-from;
            move(from,delta*std::min(1.f,pace*tick/delta.len()),bits);
        }
        CHECK(dist(from,*it)<=.02f);
    }
}
void routes(WorldState bits) {
    const auto &d=world(bits);
    for (auto spawn:d.spawns) {
        for (auto out:d.exits) follow(spawn,out,bits,3.45f);
        for (auto cross:passages(bits)) follow(spawn,cross,bits,4.55f);
    }
    for (size_t k=0;k<d.sites.size();k++)
        follow(d.spawns[k%d.spawns.size()],d.sites[k],bits,2.91f);
    for (auto door:d.doors) {
        follow(door+Vec{0,1.16f},door-Vec{0,1.16f},bits,2.9f);
        follow(d.spawns.front(),door,bits,5.1f);
    }
    if (!bits.district) follow({-31.91367f,6.27410f},{-45.55f,2.56f},bits,2.9f);
    vector<Vec> route{{1,2}};
    CHECK(!nav::path({93,0},d.spawns.front(),bits,route) && route.empty());
    std::printf("%s ground routes checked across %zu starts, %zu exits, %zu sites and %zu thresholds\n",
                d.name,d.spawns.size(),d.exits.size(),d.sites.size(),d.doors.size());
}

Game empty(int area) {
    Game g;
    g.selectDistrict(area);
    g.bits=WorldState(0x3fff,uint8_t(area));
    g.a={};g.bots={};g.time=10;
    return g;
}
constexpr int one=clients,two=one+1;
void place(Game &g,int n,Vec at,Vec goal,bool sentry=false) {
    auto &v=g.a[n];auto &b=g.bots[n];
    v={};b={};
    v.faction=1;v.hp=100;v.pos=at;b.post=0;
    b.sentry=sentry;b.home=b.station=at;
    b.goal=b.patrol=goal;
}
void shutters(int area) {
    auto g=empty(area);
    const auto &d=world(g.bits);
    for(int i=0;i<int(d.doors.size());++i) {
        g.bits=WorldState(0x3fff,uint8_t(area));
        const Vec at=d.doors[i];
        const Vec off{0,(i&1)?-1.16f:1.16f};
        const Vec from=at-off,goal=at+off;
        place(g,one,from,goal);
        auto &b=g.bots[one];b.alert=true;b.searchUntil=g.time+600;
        CHECK(dist(nav::steer(g,one),goal)<.01f);
        g.bits.reverse(i^2);
        ++g.time;
        CHECK(!nav::interrupted(from,b.route.corners,g.bits,b.route.doors));
        g.bits.reverse(i);
        CHECK(g.bits.aperture(i)==1);
        ++g.time;
        nav::steer(g,one);
        // A closing threshold is abandoned before the leaves meet.
        g.bits.position(i,0);
        CHECK(b.route.corners.size()>1 && dist(b.route.corners.front(),goal)<.01f);
        Vec p=from;
        for (auto j=b.route.corners.rbegin();j!=b.route.corners.rend();++j) {
            CHECK(nav::walkable(p,*j,g.bits));p=*j;
        }
        g.bits.reverse(i^1);
        ++g.time;
        nav::steer(g,one);
        g.bits.position(i^1,0);
        vector<Vec> sealed;
        CHECK(!nav::path(from,goal,g.bits,sealed));
        CHECK(!b.route.corners.empty() && room(b.route.corners.front(),g.bits)==room(from,g.bits));
        g.bits.reverse(i);
        for (int left=WorldState::travel-1;left>=0;left--) {
            ++g.time;
            g.bits.position(i,left);
            Vec next=nav::steer(g,one);
            CHECK(nav::walkable(from,next,g.bits));
            if (!left) CHECK(dist(next,goal)<.01f);
        }
    }
}
void exclusion(int area) {
    auto g=empty(area);
    Vec a=world(g.bits).spawns[0];
    // The authored entrance has an open stretch to one side of the spawn.
    // Put two fixed hazards on a clear segment and check the entire path,
    // including any corners that the final line-of-sight pass removed.
    Vec b=a;
    for (int j=0;j<120;++j) {
        Vec next=a+front(2*pi*j/120)*36;
        if (nav::walkable(a,next,g.bits,.52f)) {b=next;break;}
    }
    CHECK(dist(a,b)>35);
    const Vec centre=(a+b)*.5f;
    g.a[two].hp=100;
    g.a[two].faction=2;g.bots[two].home=centre;
    vector<Vec> route;
    CHECK(nav::path(a,b,g.bits,route,nullptr) && route.size()==1);
    for(int danger=0;danger<2;++danger) {
        if (danger) {
            g.a[two].faction=1;
            g.bots[two].post=1;g.bots[two].station=centre;
        }
        CHECK(nav::path(a,b,g.bits,route,&g,12));
        CHECK(route.size()>1);
        Vec p=a;
        for(auto i=route.rbegin();i!=route.rend();++i) {
            for(int j=0;j<=128;++j)
                CHECK(dist(p+(*i-p)*(j/128.f),centre)>(danger?11.83f:10.96f));
            p=*i;
        }
        CHECK(!nav::path(a,centre,g.bits,route,&g,12));
        CHECK(nav::path(centre,b,g.bits,route,&g,12));
    }
    // An unstaffed watch post does not warrant a diversion.
    g.a[two].hp=0;
    CHECK(nav::path(a,b,g.bits,route,&g,12) && route.size()==1);
}
void crossing(int area) {
    auto g=empty(area);
    const auto &d=world(g.bits);
    int checked=0;
    for (auto door:d.doors) {
        const Vec a=door-Vec{0,1.79f},b=door+Vec{0,1.79f};
        if (!nav::walkable(a,b,g.bits,.5f)) continue;
        ++checked;
        for(bool stationary:{false,true}) {
            place(g,one,a,b);
            place(g,two,stationary ? Vec(door) : b,stationary ? Vec(door) : a,stationary);
            int frame=0;
            for(;frame<360;++frame) {
                ++g.time;
                g.think(one);g.think(two);
                CHECK(dist(g.a[one].pos,g.a[two].pos)>.64f);
                CHECK(!blocked(g.a[one].pos,g.bits) && !blocked(g.a[two].pos,g.bits));
                if(dist(g.a[one].pos,b)<.67f && (stationary || dist(g.a[two].pos,a)<.67f)) break;
            }
            if(frame==360) std::fprintf(stderr,"crossing %g, %g stationary %d\n",door.x,door.z,stationary);
            CHECK(frame<360);
        }
    }
    CHECK(checked>=10);
}
} // namespace

int main() try {
    for(int d=0;d<districtCount;++d) {
        WorldState bits(0x3fff,uint8_t(d));
        sweeps(bits);
        heavyRoutes(bits);
        routes(bits);
        shutters(d);
        exclusion(d);
        crossing(d);
    }
    return 0;
} catch (std::exception &e) {
    std::fprintf(stderr,"%s\n",e.what());return 1;
}
