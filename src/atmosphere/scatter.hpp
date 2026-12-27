#pragma once
#include "particles.hpp"

namespace dc::atmosphere {
inline float unit01(unsigned n){return float(storm::mix(n)&65535u)/65535.f;}

// A tile owns one slice of the fixed pool. Moving or turning the camera
// never rerolls a street. A loose piece can drift beyond its source tile.
// The heavier neighbours and the print they came from stay at the source.
struct Scatter {
    static constexpr int side=5, tiles=side*side, limit=512;
    static constexpr float extent=8;
    // A source can be retired when its nearest edge is two tiles away.
    // Loose neighbours can start another metre outside the source tile.
    static float sourceFade(float distance){
        constexpr float end=(side/2)*extent-1.05f;
        return 1-storm::ease(end-2.4f,end,distance);
    }
    enum Kind : uint8_t { Leaf, Needles, Seed, Bark, Slip, Ticket, Wrap, Flyer, Strap, Sack };
    struct Piece {
        Vec at{},origin{},vel{};
        float y=0,h=0,vy=0,flip=0,weight=0;
        unsigned seed=0,bed=0,sheet=0;
        float size=1;
        Kind kind=Leaf;
        bool live=false,stuck=false;
        bool organic() const {return kind<=Bark;}
        unsigned neighbour(int j) const {return storm::mix(seed+137*j+1);}
        Vec around(unsigned m) const {
            // Scatter in narrow uneven strips on the ground.
            float reach=organic()?.91f:.43f;
            Vec offset=front(unit01(m)*2*pi)*(.085f+reach*unit01(m+1));
            return origin+Vec{offset.x,offset.z*(.48f+.31f*unit01(seed))};
        }
    };
    struct Tile {
        int x=0,z=0;
        unsigned seed=0;
        Vec stain{};
        float y=0;
        bool ready=false,dry=false,sawdust=false,canTaken=false;
    };
    std::array<Tile,tiles> cells{};
    std::array<Piece,limit> pieces{};
    // Up to one genuinely loose neighbour per cluster. Its seed, print
    // and final resting place survive the gust just like the main scrap.
    std::array<Piece,limit> neighbours{};
    int district=-1,budget=-1;
    static int cell(float x){return int(std::floor(x/extent));}
    static int slot(int x,int z){return (x%side+side)%side+side*((z%side+side)%side);}
    static bool legal(Vec p,WorldState bits,float r=.13f){
        return !blocked(p,bits,r) && !sheltered(p,bits) && ground(p,bits)!=Waterway;
    }
    static bool apron(Vec p,WorldState bits){
#ifdef DC_BLACKPINE
        return bits.district==mapSize::blackpine && worksSurface(p)==Road && pathSurface(p,bits)==Earth;
#else
        return false;
#endif
    }
    static bool mill(Vec p,WorldState bits){
#ifdef DC_BLACKPINE
        if(bits.district==mapSize::blackpine)
            for(Vec step:{Vec{12,0},Vec{-12,0},Vec{0,12},Vec{0,-12}})
                if(worksSurface(p+step)==Timber)return true;
#endif
        return false;
    }
    // Only the last part of each collision cell contains tree trunks.
    // Look across cell boundaries so crowns don't end on a grid line.
    struct Grove {
        std::array<const Block*,24> trees{};
        int size=0;
        Grove(const Index &index,int x,int z){
            for(int j=z-1;j<=z+1;j++)for(int i=x-1;i<=x+1;i++){
                const auto &c=index.get({(i+.5f)*extent,(j+.5f)*extent});
                for(size_t k=c.structures;k<c.solid.size();k++){
                    auto b=c.solid[k];
                    if(cell(b->x)==i && cell(b->z)==j)trees[size++]=b;
                    if(size==int(trees.size()))return;
                }
            }
        }
        const Block *nearest(Vec p) const {
            float best=1000;
            const Block *near=nullptr;
            for(int j=0;j<size;j++){
                const Block &b=*trees[j];
                Vec d=p-b;
                float r=clamp(.26f*b.h+1.8f,3.3f,7.75f);
                float dd=d.x*d.x+d.z*d.z;
                if(dd<r*r && dd<best){best=dd;near=&b;}
            }
            return near;
        }
    };
    // Settle at the foot of low obstacles or along a road margin.
    // Do not project all the way across a carriageway to reach a kerb.
    static Vec catchPoint(Vec q,const Index::Cell &c,float gap){
        Vec goal=q;
        float best=2.4f;
        for(size_t i=0;i<c.structures;i++){
            const auto &b=*c.solid[i];
            if(b.y>.11f || b.h<.12f || b.stair() || b.deck())continue;
            Vec corner{clamp(q.x,b.x-b.w*.5f,b.x+b.w*.5f),
                       clamp(q.z,b.z-b.d*.5f,b.z+b.d*.5f)};
            Vec d=q-corner;
            float r=d.len();
            if(r<.001f || r>best)continue;
            goal=corner+d*(gap/r);
            best=r;
        }
        if(best<2.4f)return goal;
        for(auto s:c.paths){
            if(s->kind!=1 && s->kind!=4)continue;
            Vec v=Vec{s->endX,s->endZ}-*s,off=q-*s;
            float f=clamp((v.x*off.x+v.z*off.z)/std::max(.01f,v.x*v.x+v.z*v.z),0.f,1.f);
            Vec d=off-v*f;
            float r=d.len();
            if(r>.5f && std::abs(r-s->r)<best){
                goal=q+d*((s->r-gap-r)/r);
                best=std::abs(r-s->r);
            }
        }
        return goal;
    }
    static Kind pick(unsigned roll,bool tree,bool wood,bool industrial,bool wild){
        if(tree || wild){
            if(roll<47)return Leaf;
            if(roll<77)return Needles;
            return roll<90?Seed:Bark;
        }
        if(wood && roll<55)return roll<34?Bark:Needles;
        if(industrial){
            if(roll<30)return Strap;
            if(roll<51)return Sack;
            if(roll<74)return Slip;
            return roll<89?Wrap:Ticket;
        }
        if(roll<25)return Ticket;
        if(roll<51)return Slip;
        if(roll<75)return Wrap;
        return roll<94?Flyer:Sack;
    }
    void populate(int x,int z,WorldState bits) {
        const int first=slot(x,z);
        Tile &tile=cells[first];
        if(tile.ready && x==tile.x && z==tile.z)return;
        tile={};
        tile.ready=true;tile.x=x;tile.z=z;
        tile.seed=storm::mix(unsigned(x)*0xd21f456bu^unsigned(z)*0x82a9d923u^unsigned(bits.district+1)*44141u);
        const auto &index=spatial(bits);
        const Grove grove(index,x,z);
        const Vec lower{x*extent,z*extent};
        const bool timber=mill(lower+Vec{4,4},bits);
        auto insideTile=[&](Vec q){return cell(q.x)==x && cell(q.z)==z;};
        for(int i=first;i<budget;i+=tiles){
            auto &s=pieces[i];
            s={};neighbours[i]={};
            unsigned n=storm::mix(tile.seed+unsigned(i/tiles)*0x9e3779b9u);
            Vec p=lower+Vec{unit01(n+1),unit01(n+2)}*(extent-.04f)+Vec{.02f,.02f};
            const Block *tree=grove.nearest(p);
            if(tree && unit01(n+13)<.72f){
                // Gather denser islands from a common trunk and leave
                // occasional seed wings near the outer edge of the crown.
                Vec q=*tree+(p-*tree)*(.24f+.52f*unit01(n+26));
                if(insideTile(q) && legal(q,bits))p=q;
            } else if(!tree && unit01(n+5)<.72f){
                Vec q=catchPoint(p,index.get(p),.18f+unit01(n+6)*.29f);
                if(insideTile(q) && legal(q,bits))p=q;
            }
            if(!legal(p,bits))continue;
            const bool yard=apron(p,bits);
            const bool wild=ground(p,bits)==Earth;
            if(yard && !tree && !tile.dry && !blocked(p,bits,.91f)){
                tile.dry=true;tile.stain=p;tile.y=elevation(p,bits);tile.sawdust=timber;
            }
            if(!tree && !yard && !wild && pathSurface(p,bits)==Road && unit01(n+39)<.49f)continue;
            if(!tree && wild && unit01(n+11)<.67f)continue;
            s.seed=s.sheet=n;
            s.kind=pick(storm::mix(n+7)%100,tree!=nullptr,timber,yard,wild);
            s.origin=s.at=p;
            s.y=elevation(p,bits);
            s.flip=unit01(n+9)*2*pi;
            s.live=true;
            constexpr float mass[]={.14f,.35f,.13f,.77f,.19f,.3f,.2f,.31f,.43f,.57f};
            s.weight=mass[s.kind]+unit01(n+14)*.3f;
            s.stuck=unit01(n+3)<(tree?.63f:.44f) || s.kind==Bark;
            if(unit01(n+21)<(tree?.86f:wild?.58f:.43f)){
                const int total=s.organic()?10+int(n%13):1+int(n%4);
                for(int j=0;j<total;j++){
                    unsigned m=s.neighbour(j);
                    Vec q=s.around(m);
                    if(!legal(q,bits,.052f))continue;
                    if(j!=1 || unit01(m+58)<.18f || !legal(q,bits,.095f)){
                        s.bed|=1u<<j;
                        continue;
                    }
                    auto &loose=neighbours[i];
                    loose.seed=m;loose.sheet=n;
                    loose.kind=s.organic()?Leaf:s.kind;
                    loose.origin=loose.at=q;
                    loose.y=elevation(q,bits);
                    loose.flip=unit01(m+4)*2*pi;
                    loose.live=true;
                    loose.size=(s.organic()?.65f:.36f)+.45f*unit01(m+7);
                    loose.weight=mass[loose.kind]*.82f+unit01(m+63)*.35f;
                }
            }
        }
    }
    void locate(Vec viewer,WorldState bits,int count){
        if(bits.district!=district || count!=budget){
            district=bits.district;budget=clamp(count,0,limit);
            cells={};
        }
        const int x=cell(viewer.x),z=cell(viewer.z);
        for(int j=z-2;j<=z+2;j++)for(int i=x-2;i<=x+2;i++)populate(i,j,bits);
    }
};
}
