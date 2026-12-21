#pragma once
#include "render.hpp"
#include "storm.hpp"
#include "district-fog.hpp"
#include "mist.hpp"

namespace dc::mist {
struct Lights {
    Renderer &r;
    const Game &g;
    const View &v;
    V3 eye;
    storm::StormStrike strike;
    void collect(float *lights,float farthest) {
#ifdef DC_FULL_DISTRICTS
        // A nearby work lamp shares the four existing surface light slots.
        float closest=std::min(farthest,22.f);
        for(const auto &s:trial::layout(g.bits.district).sources)if(s.kind==6) {
            float d=dist(xz(eye),s.pos);
            if(d>=closest || g.outage(s.pos))continue;
            V3 p=point(s.pos,s.height);
            if(exposed(eye,p,g.bits)){
                closest=d;
                lights[12]=p.x;lights[13]=p.y;lights[14]=p.z;
                lights[15]=4+fog::smooth((22-d)*.16f);
            }
        }
#else
        (void)lights;(void)farthest;
#endif
    }
    void billboard(V3 p,float radius,V3 tint,float material) {
        V3 delta=V3::unit(p-eye);
        V3 across=V3::unit(V3::cross(delta,{0,1,0}))*radius;
        V3 up=V3::cross(across,delta);
        for(Vec uv:{Vec{-1,-1},Vec{1,-1},Vec{1,1},Vec{1,1},Vec{-1,1},Vec{-1,-1}})
            r.data.push_back({p+across*uv.x+up*uv.z,tint,{uv.x,uv.z,0},material});
    }
    void fork() {
        if(strike.frame<0 || v.flash<.012f)return;
        Vec toward=strike.origin-xz(eye);
        float distance=toward.len();
        toward=toward*(1/std::max(1.f,distance));
        if(dot(toward,front(v.yaw))<.24f)return;
        // Perspective-compress a distant cloud-to-ground discharge into
        // the camera far plane. Its angular size still follows distance.
        const float scale=clamp(194.f/std::max(distance,1.f),.31f,.48f);
        const V3 base=point(xz(eye)+toward*std::min(163.f,distance),eye.y+4);
        const V3 side={-toward.z,0,toward.x};
        const V3 colour=V3{.72f,.84f,1}*v.flash;
        uint32_t seed=strike.seed;
        auto roll=[&]() {seed=storm::mix(seed+33);return (seed&65535u)/32767.5f-1;};
        auto trace=[&](V3 a,V3 b,float width,float intensity) {
            V3 across=V3::unit(V3::cross(b-a,a-eye))*(width*scale);
            for(Vec uv:{Vec{-1,0},Vec{1,0},Vec{1,1},Vec{1,1},Vec{-1,1},Vec{-1,0}})
                r.data.push_back({(uv.z?b:a)+across*uv.x,colour*intensity,{uv.x,uv.z,0},81});
        };
        V3 last=base;
        const float lean=roll();
        const float drift=std::copysign(2.6f+1.8f*std::abs(lean),lean);
        float bend=drift;
        for(int i=1;i<=54;i++) {
            if(i%6==0)bend=drift+roll()*7;
            const float dx=bend+roll()*9;
            V3 p=last+(side*dx+V3{0,8+roll()*4.2f,0})*scale;
            trace(last,p,8.3f,1.18f);
            if(i==43 || i==54)billboard(p,180*scale,colour*.26f,79);
            if(i%9==5) {
                V3 branch=p;
                float angle=roll();
                float across=std::copysign(5.3f+std::abs(angle)*4,angle);
                for(int j=0;j<12;j++) {
                    float step=across+roll()*7.8f;
                    V3 tip=branch+(side*step+V3{0,-6.8f+roll()*4,0})*scale;
                    trace(branch,tip,5.3f,.604f-.05f*j);
                    branch=tip;
                }
            }
            last=p;
        }
    }
    void glow() {
        fork();
#ifdef DC_FULL_DISTRICTS
        Vec view=front(v.yaw);
        for(const auto &s:trial::layout(g.bits.district).sources) if(s.kind==6 || s.kind==7) {
            const bool high=s.kind==7;
            Vec delta=s.pos-xz(eye);
            const float d=delta.len();
            if(d>(high?186:46) || dot(view,delta)<-2 || g.outage(s.pos))continue;
            V3 p=point(s.pos,s.height);
            // Towers can remain visible well past the normal fog cutoff.
            // A nearer roof still blocks their centre, even after its
            // detailed render batch has been culled.
            if(!exposed(p,eye,g.bits))continue;
            float energy=high?fog::smooth((186-d)*.014f):fog::smooth((46-d)*.048f);
            float radius=high?1.13f+d*.028f:2.13f;
            V3 tint=high?V3{1,.114f,.23f}:V3{1,.49f,.126f};
            float nearFace=high?.26f+std::min(.75f,d*.006f):.13f;
            billboard(p-V3::unit(p-eye)*nearFace,radius,tint*energy,high?80:79);
        }
#endif
    }
};
}
