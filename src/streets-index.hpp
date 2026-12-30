#pragma once
#include "game.hpp"
#include "vec3.hpp"

namespace dc {
// Facade fittings use the opaque, near district layer. The packed vertices
// disappear at the end of each upload, including on non-paged builds.
struct StreetIndex {
    struct Wall {
        V3 at;
        Vec normal;
        float width, height;
        int clearance=0;
    };
    int district=-1;
    vector<Wall> walls;
    static uint32_t seed(V3 p) {
        const auto x=uint32_t(int(p.x*512)),z=uint32_t(int(p.z*512));
        uint32_t a=x*73856093u ^ z*19349663u ^ uint32_t(int(p.y*512))*83492791u;
        a=(a^(a>>16))*0x7feb352du;
        return a^(a>>15);
    }
    void reset(int area) {
        district=area;
        walls.clear();
    }
    bool active() const {
        return district>=0 && (district==mapSize::highcross || district==mapSize::blackpine);
    }
    void scan(const uint8_t *v,int count,V3 origin) {
#ifdef DC_FULL_DISTRICTS
        if(!active())return;
        WorldState bits{0,uint8_t(district)};
        auto vertex=[&](int i) {
            int16_t p[3];
            std::memcpy(p,v+i*16,sizeof p);
            return origin+V3{p[0]/512.f,p[1]/512.f,p[2]/512.f};
        };
        for(int j=0;j+3<=count;j+=3,v+=48) {
            int m=v[12];
            if(((m>=113 && m<=115) || (m>=136 && m<=138) || m==140) && !v[10]) {
                // Studio places the outside of a storey on a three-metre
                // grid. Keep only complete masonry faces and doorway piers.
                V3 a=vertex(0),b=vertex(1),c=vertex(2);
                if(a.y!=b.y || c.y-a.y<2.85f || b.x!=c.x || b.z!=c.z)continue;
                V3 mid=(a+b)*.5f;
                Vec at{mid.x,mid.z},line{b.x-a.x,b.z-a.z};
                float w=line.len();
                if((std::abs(w-3.f)>.005f && (w<.48f || w>.85f)) ||
                   std::abs(mid.y-elevation(at,bits))>.42f)continue;
                const Vec n{-line.z/w,line.x/w};
                for(const auto &house:trial::layout(district).interiors) {
                    // Interior bounds include a 35 cm weather margin. The
                    // recessed back of a panel must never receive services.
                    Vec u=at-house.centre;
                    if(std::abs(c.y-a.y-house.story)>.01f || !house.contains(at))continue;
                    const float x=u.x*house.s-u.z*house.c,z=u.z*house.s+u.x*house.c;
                    const float nx=n.x*house.s-n.z*house.c,nz=n.z*house.s+n.x*house.c;
                    if((std::abs(nx)>.999f && std::abs(nx*x-house.w+.35f)<.02f) ||
                       (std::abs(nz)>.999f && std::abs(nz*z-house.d+.35f)<.02f)) {
                        walls.push_back({mid,n,w,c.y-a.y});
                        break;
                    }
                }
            }
        }
#else
        (void)v;(void)count;(void)origin;
#endif
    }
};
} // namespace dc
