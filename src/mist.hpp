#pragma once
#include "game.hpp"
#include "vec3.hpp"

namespace dc::mist {
// A small light-space mask, one byte per texel. Rasterising the union of
// faces once avoids repeatedly darkening the folds of a coat or a wing.
struct Mask {
    static constexpr int width=80,height=112,capacity=4;
    array<uint8_t,width*height> pixels;
    void clear(){pixels.fill(0);}
    void triangle(Vec a,Vec b,Vec c) {
        if(a.z>b.z)std::swap(a,b);
        if(b.z>c.z)std::swap(b,c);
        if(a.z>b.z)std::swap(a,b);
        int first=std::max(0,int(std::ceil(a.z-.5f)));
        int last=std::min(height,int(std::ceil(c.z-.5f)));
        if(first>=last)return;
        float ac=(c.x-a.x)/(c.z-a.z);
        float ab=b.z>a.z?(b.x-a.x)/(b.z-a.z):0;
        float bc=c.z>b.z?(c.x-b.x)/(c.z-b.z):0;
        for(int y=first;y<last;y++) {
            float t=y+.5f;
            float l=a.x+ac*(t-a.z),r=t<b.z?a.x+ab*(t-a.z):b.x+bc*(t-b.z);
            if(l>r)std::swap(l,r);
            int start=std::max(0,int(std::ceil(l-.5f)));
            int end=std::min(width,int(std::ceil(r-.5f)));
            if(start<end)std::memset(pixels.data()+width*y+start,255,end-start);
        }
    }
};
inline float dot(Vec a,Vec b){return a.x*b.x+a.z*b.z;}
inline Vec xz(V3 p){return {p.x,p.z};}
inline V3 point(Vec p,float y){return {p.x,y,p.z};}
struct Projector {
    V3 source;
    Vec axis,side;
    float reach,centre,w,h;
    Projector(V3 lamp,Vec target,float y,float halfWidth,float halfHeight):
        source(lamp),reach(std::max(.001f,dist(target,xz(lamp)))),centre(y),w(halfWidth),h(halfHeight) {
        axis=(target-xz(lamp))*(1/reach);
        side={-axis.z,axis.x};
    }
    // Project onto a vertical plane at the caster. Every further plane
    // lies on these same rays, so the penumbra widens with distance.
    Vec project(V3 p) const {
        Vec from=xz(p)-xz(source);
        float scale=reach/std::max(.14f,dot(from,axis));
        return {(.5f+.5f*dot(from,side)*scale/w)*Mask::width,
                (.5f+.5f*(source.y+(p.y-source.y)*scale-centre)/h)*Mask::height};
    }
    V3 at(float x,float y,float beyond) const {
        float k=1+beyond/reach;
        return point(xz(source)+axis*(reach+beyond)+side*(x*w*k),
                     source.y+(centre+y*h-source.y)*k);
    }
    void cast(Mask &m,V3 a,V3 b,V3 c) const {
        m.triangle(project(a),project(b),project(c));
    }
};
inline bool exposed(V3 from,V3 to,WorldState bits,const Block *caster=nullptr) {
    Ray beam{xz(from),xz(to),from.y,to.y};
    float enter,leave;
    if(!caster || !beam.intersectWorld(*caster,bits,enter,leave))return beam.loss(bits)==0;
    // A crate's collision bounds must not extinguish its own projected
    // mesh. Trace either side of the box, including walls behind it.
    if(enter>.001f && !exposed(from,from+(to-from)*(enter-.001f),bits))return false;
    return leave>=.999f || exposed(from+(to-from)*(leave+.001f),to,bits);
}
}
