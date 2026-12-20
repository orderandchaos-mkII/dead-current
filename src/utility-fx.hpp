#pragma once
#include "render.hpp"
#include "utility-clock.hpp"

namespace dc::utility {
#ifdef DC_FULL_DISTRICTS
// Match the ballast to its authored light once. The two glass strips on
// that fitting already carry the same seed in the packed mesh (byte 13).
struct Wiring {
    const Light *first;
    vector<uint8_t> seeds;
    trial::Source wire{};
    explicit Wiring(const trial::Layout &layout)
        : first(layout.lamps.data()), seeds(layout.lamps.size()) {
        for(const auto &s:layout.sources) {
            if(s.kind==cable) wire=s;
            if(s.kind!=tube || !faulty(tube,s.seed))continue;
            for(size_t i=0;i<seeds.size();++i){
                const Light &l=first[i];
                if(std::abs(l.x-s.pos.x)<.01f && std::abs(l.z-s.pos.z)<.01f &&
                   std::abs(l.y-s.height)<.31f){
                    seeds[i]=s.seed;
                    break;
                }
            }
        }
    }
};
inline std::array<std::unique_ptr<Wiring>, districtCount> &wiringPool() {
    static std::array<std::unique_ptr<Wiring>, districtCount> pool{};
    return pool;
}
inline const Wiring &wiring(int area) {
    const int idx = area < districtCount ? area : 0;
    auto &slot = wiringPool()[idx];
    if (!slot) slot = std::make_unique<Wiring>(trial::layout(idx));
    return *slot;
}
inline void reset(int area) {
    if (area >= 0 && area < districtCount) wiringPool()[area].reset();
}
#endif
struct Supply {
    // 128 scalar phases packed into 32 fragment uniforms. Zero is a
    // permanently healthy fitting. Only material 77 needs a lookup.
    array<float,128> starters{};
    array<float,4> arc{};
    int elapsed=-1,seed=0;
    float fade=0;
#ifdef DC_FULL_DISTRICTS
    const Wiring *grid=nullptr;
#endif
    Supply(const Game &g,const View &v,Vec observer) {
        starters.fill(1);
#ifdef DC_FULL_DISTRICTS
        if(!v.lightning || v.menu)return;
        grid=&wiring(g.bits.district);
        for(int i=1;i<128;++i)starters[i]=level(g.time,tube,128+i);
        const auto &s=grid->wire;
        seed=s.seed;
        if(!seed)return;
        const int t=age(g.time,cable,seed);
        if(t<0 || g.outage(s.pos))return;
        const float distance=dist(s.pos,observer);
        if(distance>=35)return;
        elapsed=t;
        fade=std::min(1.f,(35-distance)*.083f);
        arc={s.pos.x,s.height,s.pos.z,fade*level(g.time,cable,seed)};
#else
        (void)g;(void)v;(void)observer;
#endif
    }
    float gain(const Light &l) const {
#ifdef DC_FULL_DISTRICTS
        return grid ? starters[grid->seeds[&l-grid->first]&127] : 1.f;
#else
        (void)l;
        return 1.f;
#endif
    }
    template<class Haze> void sparks(Renderer &r,V3 eye,int quality,Haze haze) const {
        if(elapsed<0)return;
        const V3 at{arc[0],arc[1],arc[2]};
        const Color ice{.53f,.82f,1};
        if(arc[3]>0){
            haze(at.x,at.y,at.z,.135f,ice*(arc[3]*1.5f));
            haze(at.x,at.y,at.z,.61f,ice*(arc[3]*.28f));
        }
        // Derive the same short-lived ballistic paths even after a skipped
        // frame. One exposure streak and a hot tip per incandescent fleck.
        for(int spit=1;spit<=3;spit++){
            int t=elapsed-onset(cable,seed,spit);
            if(t<0 || t>=32)continue;
            unsigned bits=(seed+spit*71u)*0x9e3779b9u;
            auto unit=[&](){bits=bits*1664525u+1013904223u;return float(bits>>16)/65536.f;};
            for(int i=0;i<(quality>1?9:quality?6:4);i++){
                const float angle=unit()*(2*pi),speed=.76f+unit()*2.53f;
                const V3 velocity{std::cos(angle)*speed,unit()*2.73f-1.55f,std::sin(angle)*speed};
                const float life=12+unit()*20,radius=.006f+.0065f*unit();
                if(t>=life)continue;
                auto position=[&](float sec){
                    return at+velocity*sec+V3{0,-4.9f*sec*sec,0};
                };
                const float fraction=t/life;
                const V3 p=position(t*tick),tail=position(std::max(0.f,t*tick-.037f));
                const V3 edge=V3::unit(V3::cross(p-tail,p-eye))*radius;
                const Color hot=ice*(1-fraction)+gold*(1.25f*fraction);
                const Color colour=hot*((1-fraction*fraction)*fade);
                if(t>0){
                    auto vertex=[&](V3 point,float side,float end){
                        r.data.push_back({point+edge*side,colour,{side,end,0},7});
                    };
                    vertex(tail,-1,-1);vertex(tail,1,-1);vertex(p,1,1);
                    vertex(p,1,1);vertex(p,-1,1);vertex(tail,-1,-1);
                }
                haze(p.x,p.y,p.z,radius*2.65f,colour);
            }
        }
    }
};
}
