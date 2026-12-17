#pragma once
#include "sculpt.hpp"

namespace dc::tissue {
constexpr Color voidInk{.023f, .011f, .034f}, oil{.091f, .061f, .124f}, coat{.24f, .241f, .46f},
    jaw{1.f, .855f, .745f}, brass{.71f, .466f, .31f}, green{.131f, .365f, .293f};
inline float smooth(float t) { t=clamp(t,0.f,1.f); return t*t*(3-2*t); }
// Swept muscles, cords and soft throats. Transport a cross section along
// the centreline so that a bending joint cannot open a triangular seam.
template<int Sides=6>
inline void vessel(Sculpt &s,V3 a,V3 b,V3 c,V3 d,float base,float tip,Color skin,int steps,float pulse=0.f) {
    static_assert(Sides>=3);
    V3 hint{0,0,1};
    array<V3,Sides> prev{}, normal{};
    for (int i=0;i<=steps;++i) {
        const float u=float(i)/steps, v=1-u;
        const V3 p=a*(v*v*v)+b*(3*u*v*v)+c*(3*u*u*v)+d*(u*u*u);
        const V3 dir=Sculpt::unit((b-a)*(v*v)+(c-b)*(2*v*u)+(d-c)*(u*u));
        V3 across=Sculpt::cross(dir,hint);
        if (std::abs(across.x)+std::abs(across.y)+std::abs(across.z)<.001f)
            across=Sculpt::cross(dir,{1,0,0});
        across=Sculpt::unit(across);
        hint=Sculpt::unit(Sculpt::cross(across,dir));
        const float width=(base*v+tip*u)*(1+.098f*std::sin(u*18)+pulse*std::sin(u*pi));
        array<V3,Sides> ring{};
        for (int j=0;j<Sides;j++) {
            normal[j]=hint*std::cos(j*pi/(.5f*Sides))+across*std::sin(j*pi/(.5f*Sides));
            ring[j]=p+normal[j]*width;
        }
        if (i) for (int j=0;j<Sides;j++) {
            int k=(j+1)%Sides;
            s.strip(prev[j],prev[k],ring[k],ring[j],Sculpt::unit(normal[j]+normal[k]),
                    skin*(j==1?1.19f:j==std::max(2,Sides-2)?.71f:1.f),14);
        }
        prev=ring;
    }
}

inline void disk(Sculpt &s,V3 centre,V3 w,V3 h,V3 normal,Color col,int sides,float light=0) {
    const V3 first=centre+w;
    V3 previous=first;
    for (int i=1;i<sides;++i) {
        float a=i*2*pi/sides;
        V3 next=centre+w*std::cos(a)+h*std::sin(a);
        if(i>1)s.face(first,previous,next,normal,col,light);
        previous=next;
    }
}

// A convex eye between a pair of sliding, fleshy lids. A small eye can
// keep the catchlight even when it doesn't need the raised lid trim.
inline void eye(Sculpt &s,V3 c,V3 right,V3 up,V3 front,float width,float high,Vec look,
         float aperture,Color signal,Color skin,bool close,bool living=true,bool catchlight=false) {
    const float open=clamp(aperture,0.f,1.f);
    auto p=[&](float x,float y,float z) {
        return c+right*(x*width)+up*(high*y)+front*(z*width);
    };
    const int n=close?6:4;
    auto rim=[&](float x,float sign,bool outer) {
        float span=1.f-x*x;
        return outer ? p(1.18f*x,sign*1.59f*span,-.266f)
                     : p(x,sign*span*open,.225f*span);
    };
    const V3 centre=p(0,0,.256f);
    for (float sign:{-1.f,1.f}) {
        V3 a=rim(-1,sign,false), b=rim(-1,sign,true);
        for (int i=1;i<=n;++i) {
            const float x=2.f*i/n-1;
            V3 d=rim(x,sign,false), e=rim(x,sign,true);
            V3 normal=Sculpt::unit(front+up*(.84f*sign)+right*(x*.5f));
            if (open>.013f)
                s.face(centre,a,d,front,signal,living?1:0);
            s.strip(a,d,e,b,normal,sign>0 ? skin:skin*.65f,14);
            if (close) {
                auto edge=up*(sign*.144f*high)+front*(.012f*width);
                s.strip(a,d,d+edge,a+edge,front,voidInk);
            }
            a=d; b=e;
        }
    }
    if (open<.045f) return;
    const float x=.574f*look.x, y=.36f*look.z*open*(1-x*x);
    const float z=.31f-.18f*x*x;
    const float pupil=open*(.91f-x*x-.4f*std::abs(look.z));
    const V3 left=p(x-.155f,y,z), rightEdge=p(x+.155f,y,z);
    s.face(p(x,y+pupil,z),left,rightEdge,front,voidInk);
    s.face(p(x,y-pupil,z),left,rightEdge,front,voidInk);
    if (living && (close || catchlight))
        s.face(p(x-.174f,y+.17f*open,z+.041f),p(x+.017f,y+.24f*open,z+.041f),
               p(x-.135f,y+.44f*open,z+.041f),front,jaw,1);
}
} // namespace dc::tissue
