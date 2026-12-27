// Exercise the live district packs rather than the short-coordinate fixtures.
#include "navigation.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;

namespace {
void require(bool ok, int district, int seed, const char *what) {
    if (!ok) throw std::runtime_error(string(districts[district].name)+" / "+std::to_string(seed)+" / "+what);
}

// A railing that ends a metre short of the boundary defeats every
// checkpoint on the line. Walk a shoulder-wide sweep across both ends and
// the intervening banks, then check the six exits in both directions.
void railway(int district) {
    const auto &m=trial::layout(district);
    WorldState bits{};
    bits.district=district;
    nav::prepare(bits);
    const bool works=district==mapSize::blackpine;
    const Vec across=works?Vec{1,0}:Vec{0,1};
    auto along=[&](float t){return works?Vec{17,t}:Vec{t,10-.15f*t};};
    for (Vec centre:m.crossings) {
        const Vec a=centre-across*7,b=centre+across*7;
        require(nav::walkable(a,b,bits,.45f) && nav::walkable(b,a,bits,.45f),district,0,"blocked crossing");
    }
    int width=0;
    for (float t=-460;t<=460;t+=.25f) {
        Vec p=along(t);
        if (!nav::walkable(p-across,p+across,bits,.4f)) continue;
        require(std::any_of(m.crossings.begin(),m.crossings.end(),[&](Vec q){return dist(p,q)<9;}),
                district,int(t),"unmarked shortcut through railway");
        ++width;
    }
    require(width*.25f<70,district,0,"railway no longer channels traffic");
}

// Check line traversal against the complete collision set. Sight rays
// cross metres of diagonal glass and concrete. Counting a pane twice
// changes visibility even when the first impact is at the right place.
void traceAudit(int district,int rounds) {
    WorldState bits{}; bits.district=district;
    auto &m=trial::layout(district);
    const auto &index=spatial(bits);
    std::mt19937 rng(0x8925e1u+district);
    auto choose=[&](){return Vec{int(rng()%1824)*.5f-456,int(rng()%1824)*.5f-456};};
    auto check=[&](int sample,Vec a,Vec b){
        const Ray ray{a,b,elevation(a,bits)+1.55f,elevation(b,bits)+1.55f};
        float low,high;
        vector<const Block*> flat,walk;
        bool trees=sample%2;
        auto all=[&](const vector<Block> &blocks){
            for(const auto &r:blocks)
                if(ray.intersectWorld(r,bits,low,high))flat.push_back(&r);
        };
        all(m.blocks);
        if(trees)all(m.trunks);
        index.trace(a,b,trees,[&](const Block &r){
            if(ray.intersectWorld(r,bits,low,high))walk.push_back(&r);
            return false;
        });
        std::sort(flat.begin(),flat.end(),std::less<const Block*>());
        std::sort(walk.begin(),walk.end(),std::less<const Block*>());
        require(flat==walk,district,sample,"ray crossings differ from full trace");
    };
    for(int i=0;i<rounds;i++){
        Vec a=choose(),b=choose();
        switch(i%8){
        case 0:b.x=a.x;break;
        case 1:b.z=a.z;break;
        case 2:a.x=std::floor(a.x/8)*8;a.z=std::floor(a.z/8)*8;b=a*-1;break;
        case 3:a=m.spawns[i%m.spawns.size()];break;
        case 4:b=a+front(float(i))*6;break;
        }
        check(i,a,b);
    }
}

void entries(int district, int rounds) {
    traceAudit(district,96);
    const auto &m=trial::layout(district);
    railway(district);
    const auto count=m.spawns.size();
    require(count==24 && count==m.approaches.size(),district,0,"entrance count");
    require(m.nests.size()==15 && m.rivals.size()==count,district,0,"shared raider starts");
    for (size_t i=0;i<count;++i)
        require(dist(m.rivals[i],m.spawns[i])<.01f,district,0,"separate AI lane in district export");
    vector<int> deployed(count),rivals(count);
    for (int seed=0;seed<rounds;++seed) {
        auto game=std::make_unique<Game>(seed);
        auto &g=*game;
        auto check=[&](bool ok,const char *what){require(ok,district,seed,what);};
        check(g.selectDistrict(district),"select");
        for (int j=firstScav;j<actors;++j) {
            check(g.a[j].hp>0 && !(g.a[j].look&0xc0),"rival or starting pose missing");
            const int lane=g.scavs[j-firstScav].entrance;
            check(size_t(lane)<count && dist(g.a[j].pos,m.spawns[lane])<.01f,"wrong rival entrance");
            const Vec into=m.approaches[lane]-g.a[j].pos;
            check(into.len()>6 && dist(front(g.a[j].yaw),into*(1/into.len()))<.01f,"rival facing");
            for (int i=firstScav;i<j;++i) {
                check(dist(g.a[i].pos,g.a[j].pos)>=105,"rivals placed too close");
                check(Ray{g.a[i].view(),g.a[j].pos,g.a[i].eye(g.bits),g.a[j].eye(g.bits)}.loss(g.bits)>0,"rivals in sight");
            }
            ++rivals[lane];
        }
        for (int i=0;i<clients;++i) {
            // Late joins have to account for actors that have left their
            // assigned posts and for the staggered opening wave.
            if (i==1 && seed<2)
                for (int t=0;t<militiaStart+90;++t) g.step();
            check(g.command(i,{Action::Deploy}),"no usable player entry");
            const auto &a=g.a[i];
            const auto &p=g.p[i];
            check(size_t(p.spawn)<count && dist(a.pos,m.spawns[p.spawn])<.01f,"spawn index");
            check(p.exits==(a.pos.z<0?12:3),"extractions");
            Vec delta=m.approaches[p.spawn]-a.pos;
            check(delta.len()>6 && dist(front(a.yaw),delta*(1/delta.len()))<.01f,"entry facing");
            check(nav::walkable(a.pos,a.pos+delta,g.bits,.44f),"entry is walled off");
            for (int j=0;j<i;++j) {
                const auto &other=g.a[j];
                check(g.p[j].spawn!=p.spawn && dist(a.pos,other.pos)>=(g.time?40:105),"too close");
                check(Ray{other.view(),a.pos,other.eye(g.bits),a.eye(g.bits)}.loss(g.bits)>0,"initial sightline");
            }
            for (int j=clients;j<actors;++j) {
                const auto &other=g.a[j];
                if (other.hp<=0) continue;
                const float gap=dist(other.pos,a.pos);
                check(gap>=(j>=firstScav ? (g.time?40:105) : 25),"occupied by AI");
                if (g.time || gap<=96)
                    check(Ray{other.view(),a.pos,other.eye(g.bits),elevation(a.pos,g.bits)+1.55f}.loss(g.bits)>0,"AI sightline");
            }
            ++deployed[p.spawn];
        }
    }
    const auto range=std::minmax_element(deployed.begin(),deployed.end());
    std::cout<<districts[district].name<<" / "<<rounds*clients<<" joins across "<<count
             <<" starts / "<<*range.first<<" to "<<*range.second<<" uses per start\n";
    const auto ai=std::minmax_element(rivals.begin(),rivals.end());
    std::cout<<"AI raiders / "<<rounds*scavCount<<" joins / "<<*ai.first<<" to "<<*ai.second<<" uses per start\n";
    if (rounds>=64) {
        require(*range.first>0,district,rounds,"a player entrance was never used");
        require(*ai.first>0,district,rounds,"an AI raider entrance was never used");
    }
}
}

int main(int argc,char **argv) try {
    for (int district:mapSize::rotation) entries(district,argc>1?std::stoi(argv[1]):64);
} catch (const std::exception &e) { std::cerr<<e.what()<<"\n";return 1; }
