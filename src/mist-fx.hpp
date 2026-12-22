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
        const float flash=storm::flash(strike,g.time);
        if(flash<.008f)return;
        Vec to=strike.origin-xz(eye);
        if(dot(to,front(v.yaw))<-.84f*to.len() && v.pitch<.66f)return;
        const bool crawler=strike.shape==storm::Bolt::Crawler;
        const float age=float(g.time-strike.frame);
        const float scale=strike.origin.len();
        const V3 axis=point(strike.origin,0);
        const V3 side={-axis.z,0,axis.x};
        // Build a stable branching channel in world space, then compress
        // it radially into the sky pass. A nearby rooftop, power line or
        // tree still hides it through the normal depth buffer.
        auto project=[&](V3 p){
            V3 at=axis*(1+p.z)+side*p.x+V3{0,p.y*scale,0};
            return V3::unit(at-eye)*219.f+eye;
        };
        uint32_t seed=strike.seed;
        auto roll=[&](){
            seed=storm::mix(seed+33);
            return (seed&65535u)/32767.5f-1.f;
        };
        // Midpoint displacement keeps the coarse bends in a fork when the
        // taper breaks into fine filaments. The draw order, shape and seed
        // are independent of time. Only the leader and the envelope move.
        using Path=array<V3,129>;
        auto arc=[&](Path &path,int n,V3 a,V3 b,float bend){
            path[0]=a;path[n]=b;
            for(int step=n;step>1;step/=2) {
                for(int i=step/2;i<n;i+=step){
                    auto lo=path[i-step/2],hi=path[i+step/2];
                    path[i]=(lo+hi)*.5f+V3{roll(),roll()*.74f,roll()*.67f}*bend;
                }
                bend*=.555f;
            }
        };
        auto ribbon=[&](const Path &path,int n,float width,float strength,float start,float travel,bool root){
            if(age<=start)return;
            V3 p=project(path[0]),q=project(path[1]),last=p;
            Vertex pair[2]{};
            for(int i=0;i<=n;++i) {
                float t=float(i)/n;
                float leader=storm::ease(-1.f,1.f,age-start-travel*t);
                float fade=root?1.f-.24f*t:1.f-t*t;
                V3 across=V3::unit(V3::cross(q-last,p-eye))*(width*(.42f+.58f*fade));
                V3 c=V3{1,1,1}*(strength*flash*fade*leader);
                Vertex a{p-across,c,{-1,t,0},81},b{p+across,c,{1,t,0},81};
                if(i)r.data.insert(r.data.end(),{pair[0],pair[1],b,b,a,pair[0]});
                if(leader==0 || i==n)break;
                pair[0]=a;pair[1]=b;
                last=p;p=q;
                if(i+1<n)q=project(path[i+2]);
            }
        };
        Path trunk,branch,filament;
        const float handed=roll()<0?-1.f:1.f;
        const V3 root{.19f*roll(),crawler?.39f:.798f,.04f*roll()};
        const V3 end=crawler?V3{1.45f*handed,.31f+.08f*roll(),.22f}:V3{0,-.036f,0};
        const float duration=crawler?16:6;
        arc(trunk,128,root,end,crawler?.174f:.143f);
        ribbon(trunk,128,5.42f,1.32f,0,duration,true);
        for(int i=0;i<11;++i){
            int pick=3+10*i+int((roll()+1)*3.9f);
            V3 from=trunk[pick];
            float sign=(i&1)?-handed:handed;
            float span=.107f+.144f*(roll()+1);
            V3 tip=from+V3{sign*span,-(.18f+.53f*(1+roll()))*span,.114f*roll()};
            // One long lateral channel under the shelf, splitting again
            // as it advances. The second half of a crawler runs upwind.
            if(i==1)tip=V3{-handed*(crawler?1.35f:.91f),.34f+.08f*roll(),.122f};
            float start=duration*pick/128.f;
            float travel=i==1?13.f:3.5f+roll();
            arc(branch,32,from,tip,i==1?.142f:span*.179f);
            ribbon(branch,32,i==1?4.2f:2.43f,i==1?1.09f:.83f,start,travel,false);
            for(int j=0;j<3;++j) {
                int k=4+j*8+int(2.f*(roll()+1));
                V3 a=branch[k];
                V3 b=a+V3{sign*(.08f+.128f*roll()),-.088f+.096f*roll(),.055f*roll()};
                arc(filament,16,a,b,.027f);
                ribbon(filament,16,1.55f,.49f,start+travel*k/32.f,3,false);
            }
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
