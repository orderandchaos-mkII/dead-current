#pragma once
#include "render.hpp"
#include "storm.hpp"

namespace dc::particle_fx {
constexpr Color violet{.55f,.065f,1.f};
inline float length3(V3 d) { return std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z); }
inline V3 project(V3 p,V3 eye) {
    // The cloud deck extends beyond the perspective far plane. Keep its
    // direction and ordinary depth testing against rooflines and trees.
    V3 d=p-eye;
    return eye+d*(218.f/std::max(length3(d),218.f));
}
inline float opening(int t) {
    return storm::ease(-3,31,t)*(1-storm::ease(78,136,t));
}
inline void quad(Renderer &r,Vertex a,Vertex b,Vertex c,Vertex d) {
    r.data.insert(r.data.end(),{a,b,c,c,d,a});
}
inline void drawFall(Renderer &r,const Game &g,V3 eye,V3 right,V3 up,const View &v) {
    const auto &fall=g.particle;
    if(!fall.active(g.time))return;
    const int age=fall.age(g.time), elapsed=age-ParticleFall::impact;
    const Vec path=front(fall.bearing*pi/128);
    const V3 ground{fall.site.x,elevation(fall.site,g.bits)+.04f,fall.site.z};
    const float distance=length3(eye-ground);
    const V3 entry{path.x*142,109,path.z*142};
    // A hot core runs ahead of the expanding ion trail. Both positions
    // are sampled from the same trajectory, even after a missed snapshot.
    auto flight=[&](float ticks) {
        float u=std::max(0.f,1-ticks/ParticleFall::impact);
        return ground+entry*(u*(.29f+.71f*u*u));
    };
    auto disc=[&](V3 at,float radius,Color tint) {
        auto p=[&](float u,float w){return Vertex{at+(right*u+up*w)*radius,tint,{u,w,0},80};};
        quad(r,p(-1,-1),p(1,-1),p(1,1),p(-1,1));
    };
    const float bright=v.lightning?1.f:.61f;
    if(elapsed<44){
        const float gain=storm::ease(0,6,age)*(1-storm::ease(0,44,elapsed));
        const V3 at=project(flight(age),eye);
        const float scale=clamp(length3(at-eye)*.021f,.18f,4.f);
        const int n=v.quality?22:10;
        Vertex left{},last{};
        for(int i=0;i<=n;i++){
            float u=float(i)/n;
            float born=std::min(age,ParticleFall::impact)-u*std::min(74,age);
            V3 p=project(flight(born),eye);
            V3 axis=V3::unit(V3::cross(entry,p-eye));
            float width=(.12f+.026f*length3(p-eye))*(1.f+.94f*u);
            float phase=gain*(1-u)*(1-.6f*u);
            Color hue=violet*phase;
            Vertex a{p-axis*width,hue,{-1,u,phase},105},b{p+axis*width,hue,{1,u,phase},105};
            if(i)quad(r,left,last,b,a);
            left=a;last=b;
        }
        const float heat=bright*gain*(1-storm::ease(0,11,elapsed));
        disc(at,scale*3.1f,violet*(heat*1.78f));
        disc(at,scale*.98f,Color{1,.81f,1}*(heat*1.81f));
        // Fragments drift out of the wake along short, repeatable arcs.
        for(int i=0;i<(v.quality?32:12);i++){
            const float drift=float((i*43+age)%31)/31;
            const float a=i*2.39996f;
            const V3 side{std::sin(a),.43f*std::cos(a),std::cos(a)};
            const float t=age-(3+i%8)*drift;
            if(t<0 || t>=ParticleFall::impact)continue;
            V3 p=project(flight(t)+side*(drift*drift*(1.3f+.19f*(i%9))),eye);
            float size=std::max(.022f,length3(p-eye)*.00118f);
            V3 tail=p+V3::unit(entry+side*48)*size*5.f;
            r.beam(p,tail,size*.45f,Color{.74f,.34f,1}*(gain*(1-drift)),1);
        }
    }
    if(elapsed<0 || distance>113)return;
    float fade=(1-storm::ease(60,113,distance))*bright*storm::ease(.6f,2.6f,distance);
    float burst=1-storm::ease(1,26,elapsed);
    const float gate=opening(elapsed);
    disc(ground+V3{0,.32f,0},2.45f,violet*(burst*1.79f*fade));
    disc(ground+V3{0,1.41f,0},3.17f,violet*(gate*.5f*fade));
    const int tier=std::min(r.detailTier,distance<18?3:distance<29?2:distance<42?1:0);
    for(int i=0;i<(v.quality?50:16);i++) {
        float time=(elapsed-i%9)*tick;
        if(time<0 || time>.83f)continue;
        const Vec d=front(i*2.39996f);
        const V3 launch{d.x*3.7f,1.45f+float(i%12)*.55f,d.z*3.7f};
        auto at=[&](float t){return ground+launch*t-V3{0,6.41f*t*t,0};};
        V3 p=at(time);
        if(p.y<ground.y)continue;
        if(tier && time>.008f) {
            // The charged tips carve tapered strokes through their own
            // parabolas. Give the cold end a violet fringe and a short
            // lilac head, within the original additive exposure.
            float intensity=fade*(1-time)*storm::ease(1.1f,2.2f,length3(eye-p));
            if(intensity<=0)continue;
            float span=std::min(time,.043f+.005f*(i%6));
            auto point=[&](float u,float x) {
                float t=time-span*u;
                V3 centre=at(t);
                V3 side=V3::unit(V3::cross(launch-V3{0,12.82f*t,0},eye-centre));
                float width=.016f*(1-.92f*u);
                Color dye=(Color{.81f,.54f,1}*(1-u)+violet*u)*(intensity*(1-.62f*u));
                return Vertex{centre+side*(x*width),dye,{x,u,.34f*(1-u)},101};
            };
            Vertex a=point(0,-1),b=point(0,1);
            for(int j=1;j<=tier+1;++j) {
                float u=float(j)/(tier+1);
                Vertex c=point(u,-1),d=point(u,1);
                quad(r,a,b,d,c);
                a=c;b=d;
            }
            continue;
        }
        V3 end=p+(launch-V3{0,12.82f*time,0})*.035f;
        r.beam(p,end,.012f,Color{.76f,.31f,1}*(fade*(1-time)),1);
    }
}
inline void drawTear(Renderer &r,const Game &g,V3 eye,V3 across) {
    const auto &fall=g.particle;
    if(!fall.active(g.time))return;
    const int t=fall.age(g.time)-ParticleFall::impact;
    const float level=opening(t);
    if(level<=0)return;
    V3 base{fall.site.x,elevation(fall.site,g.bits)+1.46f,fall.site.z};
    if(length3(base-eye)>113)return;
    V3 forward=V3::unit(V3{base.x-eye.x,0,base.z-eye.z});
    // Draw the tear just behind the emerging body, keeping its limbs
    // and any nearer cover in the depth buffer.
    base=base+forward*.54f;
    auto point=[&](float u,float w) {
        V3 pos=base+across*(u*1.16f)+V3{0,w*1.59f,0};
        return Vertex{pos,violet,{u,w,level},106,{t*tick,fall.bearing*.065f,0}};
    };
    quad(r,point(-1.48f,-1.18f),point(1.48f,-1.18f),point(1.48f,1.18f),point(-1.48f,1.18f));
}
} // namespace dc::particle_fx
