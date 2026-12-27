#pragma once
#include "atmosphere.hpp"
#include "mist.hpp"
#include "acoustic-space.hpp"

namespace dc::atmosphere {
// The field lives in ground coordinates. Keep the contents when the
// camera crosses a texel. A fresh strip queries the game floor and shelter.
struct Bank {
    static constexpr int side=128;
    static constexpr float cell=.25f, span=side*cell;
    struct Texel { float y=0, exposed=0, density=0, lift=0; };
    using Grid=std::array<Texel,side*side>;
    Grid grid{},scratch{};
    // The two negative tags are exterior (including overhangs) and
    // impermeable. A positive or zero tag indexes a real ground opening.
    static constexpr int outside=-1, solid=-2;
    std::array<int16_t,side*side> tags{},nextTags{};
    struct Inlet {
        int index,door;
        float depth,cross,phase;
    };
    vector<Inlet> inlets;
    std::array<float,WorldState::gates> travel{};
    Vec lower{};
    struct Track {Vec last;bool visible=false;};
    std::array<Track,actors> tracks{};
    bool ready=false;
    int stamps=0;
    WorldState state{};
    static bool valid(int x,int z) {return x>=0 && x<side && z>=0 && z<side;}
    static int index(int x,int z) {return x+z*side;}
    Vec centre(int x,int z) const {return lower+Vec{x+.5f,z+.5f}*cell;}
    // Precompute short, unobstructed paths from the actual apertures.
    // A roof excludes rain. Only walls, deep interiors and raised sills
    // exclude the ground layer. Door travel is applied separately below.
    static int opening(Vec p,float y,WorldState clear){
        if(blocked(p,clear,.064f))return solid;
        const int id=acoustic::roomAt(p,clear);
        if(id<0)return outside;
        const auto &map=acoustic::plan(clear);
        const auto &room=map.spaces[id];
        int best=solid;
        float shortest=3.05f;
        for(int i=room.first;i<room.first+room.count;i++){
            const auto &d=map.portals[i];
            Vec sideAxis{-d.outward.z,d.outward.x};
            const Vec delta=d.at-p;
            const float depth=mist::dot(delta,d.outward);
            const float u=mist::dot(delta,sideAxis);
            if(depth<-.12f || depth>2.66f || std::abs(u)>.5f*d.width+.34f*depth)continue;
            const float cost=depth+.36f*std::abs(u);
            if(cost>=shortest || d.outward.len()<.9f)continue;
            const auto entry=d.at+d.outward*.34f-sideAxis*clamp(u,-.41f*d.width,.41f*d.width);
            const float floor=elevation(entry,clear);
            if(std::abs(y-floor)>.25f || acoustic::roomAt(entry,clear)>=0 ||
               Ray{p,entry,y+.14f,floor+.14f}.loss(clear))continue;
            shortest=cost;best=i;
        }
        return best;
    }
    void locate(Vec at,WorldState bits){
        const Vec next{std::floor(at.x)-span*.5f,std::floor(at.z)-span*.5f};
        const int dx=int((next.x-lower.x)/cell),dz=int((next.z-lower.z)/cell);
        bool keep=ready && bits.district==state.district;
#ifdef DC_FULL_DISTRICTS
        keep&=(bits.liftTravel>=44)==(state.liftTravel>=44);
#endif
        state=bits;
        if(keep && !dx && !dz)return;
        if(!keep)for(int i=0;i<WorldState::gates;i++)
            travel[i]=bits.aperture(i)>.99f?3.f:0.f;
        WorldState clear=bits;
        clear.doors=(1u<<WorldState::gates)-1;
        clear.rails={};
        lower=next;
        inlets.clear();
        const auto &map=acoustic::plan(bits);
        for(int z=0;z<side;++z)for(int x=0;x<side;++x){
            const int k=index(x,z);
            auto &out=scratch[k];
            int16_t &door=nextTags[k];
            if(keep && valid(x+dx,z+dz)){
                const int old=index(x+dx,z+dz);
                out=grid[old];door=tags[old];
            }else{
                const Vec p=centre(x,z);
                const float y=elevation(p,bits);
                door=static_cast<int16_t>(opening(p,y,clear));
                out={y,float(door==outside),0,0};
            }
            if(door>=0){
                const auto &d=map.portals[door];
                const Vec delta=centre(x,z)-d.at;
                const float phase=(storm::mix(door+115u)&65535u)*(2*pi/65536.f);
                inlets.push_back({k,door,-mist::dot(delta,d.outward),
                    mist::dot(delta,{-d.outward.z,d.outward.x}),phase});
            }
        }
        grid=scratch;tags=nextTags;ready=true;
    }
    void feed(Vec wind,float seconds,float dt){
        // Open the feed progressively from the sill. On closure, the air
        // already across the threshold settles instead of disappearing.
        for(int i=0;i<WorldState::gates;i++){
            const float width=state.aperture(i);
            travel[i]=width<.015f?0.f:std::min(3.f,travel[i]+dt*(.46f+1.28f*width));
        }
        const auto &map=acoustic::plan(state);
        const float fill=1-std::exp(-dt*8.f),drain=1-std::exp(-dt*2.92f);
        for(const auto &a:inlets){
            const auto &d=map.portals[a.door];
            const float gate=d.opening(state);
            const float x=std::max(0.f,a.depth);
            float amount=0;
            if(gate>.015f){
                const float pressure=-mist::dot(wind,d.outward);
                const float along=mist::dot(wind,{-d.outward.z,d.outward.x});
                // The leading edge travels more slowly inside. A crosswind
                // peels it off one jamb while a headwind flattens it.
                const float t=seconds-x*.83f;
                const float curl=std::sin(t*2.15f+a.phase+2.6f*a.cross);
                const float wave=.29f*curl+.21f*std::sin(t*.89f-a.phase+4.3f*a.cross);
                const float reach=clamp(1.12f+pressure*(pressure>0?1.29f:.58f)+.79f*wave,.46f,2.64f);
                const float side=a.cross-x*(.26f*along+.14f*curl);
                const float edge=.5f*d.width*gate+x*.22f;
                const float shape=1-storm::ease(edge-.28f,edge+.04f,std::abs(side));
                const float supply=d.gate<0?1.f:storm::ease(.01f,.45f,gate)*
                    storm::ease(x-.16f,x+.14f,travel[d.gate]);
                amount=shape*supply*(.93f+.12f*wave)*(1-storm::ease(.01f,reach,x));
            }
            auto &s=grid[a.index];
            s.lift=0;
            s.exposed+=(amount-s.exposed)*(amount>s.exposed?fill:drain);
            if(s.exposed<.001f)s.exposed=s.density=s.lift=0;
        }
    }
    // Backtrace a signed concentration perturbation. The noise furnishing
    // the undisturbed bank is evaluated separately at the ray samples.
    void advect(Vec offset,float dt){
        const float dx=offset.x/cell,dz=offset.z/cell;
        const int x0=int(std::floor(-dx)),z0=int(std::floor(-dz));
        const float u=-dx-x0,v=-dz-z0;
        const float heal=std::exp(-dt*.92f),settle=std::exp(-dt*1.72f);
        for(int z=0;z<side;++z)for(int x=0;x<side;++x){
            int at=index(x,z);
            auto &out=scratch[at];
            out=grid[at];
            const int a=x+x0,b=z+z0;
            if(!out.exposed || !valid(a,b) || !valid(a+1,b+1)) {
                out.density=out.lift=0;
                continue;
            }
            auto read=[&](int i,int j) {
                const auto &s=grid[index(i,j)];
                if(std::abs(s.y-out.y)>.33f)return Vec{};
                return Vec{s.density,s.lift};
            };
            const Vec pair=(read(a,b)*(1-u)+read(a+1,b)*u)*(1-v)
                       +(read(a,b+1)*(1-u)+read(a+1,b+1)*u)*v;
            out.density=pair.x*heal;
            out.lift=pair.z*settle;
        }
        grid=scratch;
    }
    void stamp(Vec p,float radius,float amount,float h){
        const int range=int(radius*1.88f/cell)+1;
        int x0=int(std::floor((p.x-lower.x)/cell)),z0=int(std::floor((p.z-lower.z)/cell));
        for(int z=std::max(0,z0-range);z<=std::min(side-1,z0+range);z++)
            for(int x=std::max(0,x0-range);x<=std::min(side-1,x0+range);x++){
                Texel &s=grid[index(x,z)];
                if(!s.exposed || std::abs(h-s.y)>.44f)continue;
                const float d=dist(p,centre(x,z))/radius;
                const float core=1-storm::ease(.22f,1.14f,d);
                const float ridge=1-storm::ease(.04f,.58f,std::abs(d-1.19f));
                s.density=clamp(s.density+amount*(.65f*ridge-1.52f*core),-.98f,.83f);
                s.lift=clamp(s.lift+amount*(.39f*ridge-.55f*core),0.f,.68f);
            }
        ++stamps;
    }
    void disturb(const Game &g,V3 eye,int id,float dt) {
        const Vec viewer{eye.x,eye.z};
        for(int i=0;i<actors;i++){
            const auto &a=g.a[i];
            auto &track=tracks[i];
            const Vec p=a.pos;
            bool moving=a.hp>0 && a.deck<.22f && a.jump<.25f && dist(viewer,p)<14 &&
                        (i==id || mist::exposed(eye,{p.x,a.eye(g.bits),p.z},g.bits));
            if(moving && track.visible) {
                const float gap=dist(track.last,p);
                if(gap>dt*.24f && gap<dt*17.f){
                    const int steps=1+int(gap/.18f);
                    for(int n=1;n<=steps;++n){
                        const Vec q=track.last+(p-track.last)*(float(n)/steps);
                        stamp(q,a.faction==2?.77f:.41f,
                              std::min(.82f,2.65f*gap/steps),elevation(q,g.bits));
                    }
                }
            }
            track={p,moving};
        }
    }
};
}
