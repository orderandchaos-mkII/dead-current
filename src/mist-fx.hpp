#pragma once
#include "render.hpp"
#include "storm.hpp"
#include "district-fog.hpp"
#include "mist.hpp"

namespace dc::mist {
inline void init(GLuint program,GLuint &texture) {
    glUniform1i(glGetUniformLocation(program,"silhouettes"),9);
    glActiveTexture(GL_TEXTURE0+9);
    glGenTextures(1,&texture);
    glBindTexture(GL_TEXTURE_2D,texture);
    glTexImage2D(GL_TEXTURE_2D,0,GL_R8,Mask::width,Mask::height*Mask::capacity,0,GL_RED,GL_UNSIGNED_BYTE,nullptr);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glActiveTexture(GL_TEXTURE0);
}
struct Pass {
    Renderer &r;
    const Game &g;
    const View &v;
    V3 eye;
    storm::StormStrike strike;
    struct Span {size_t start,end;};
    array<Span,actors> spans{};
    struct Light {V3 pos,tint;float gain;};
    array<Light,16> sources{};
    int count=0,tiles=0;
    void record(int id,size_t start){spans[id]={start,r.data.size()};}
    void collect(float *lights,float farthest) {
#ifdef DC_FULL_DISTRICTS
        // A nearby work lamp shares the four existing surface light slots.
        float closest=std::min(farthest,22.f);
        for(const auto &s:trial::layout(g.bits.district).sources)if(s.kind==6) {
            float d=dist(xz(eye),s.pos);
            if(d>48 || g.outage(s.pos))continue;
            V3 p=point(s.pos,s.height);
            if(d<closest && exposed(eye,p,g.bits)){
                closest=d;
                lights[12]=p.x;lights[13]=p.y;lights[14]=p.z;
                lights[15]=4+fog::smooth((22-d)*.16f);
            }
            if(d<39 && count<int(sources.size()))sources[count++]={p,{1,.54f,.19f},1};
        }
#else
        (void)lights;(void)farthest;
#endif
        for(auto &s:g.beacons)if(s.until>g.time && (s.kind==Flare || s.kind==Glowstick) &&
                                 dist(xz(eye),s.pos)<39 && count<int(sources.size())) {
            bool red=s.kind==Flare;
            float h=elevation(s.pos,g.bits)+(red?.52f:.27f);
            sources[count++]={point(s.pos,h),red?pink:mint,(red?1.12f:.71f)*std::min(1.f,(s.until-g.time)/180.f)};
        }
    }
    int limit() const {return v.quality>=2?4:v.quality?3:1;}
    // Clip in light space as well as using the normal scene depth test.
    // This keeps light on its own side of a wall, even when looking down
    // at the plume from a balcony or through a second open doorway.
    bool veil(const Projector &p,const Light &lamp,float depth,float gain,float blur,const Block *object) {
        constexpr int cols=6,rows=6;
        array<Vertex,(cols+1)*(rows+1)> grid;
        for(int j=0;j<=rows;j++)for(int i=0;i<=cols;i++) {
            float x=2.f*i/cols-1,y=2.f*j/rows-1;
            V3 pt=p.at(x,y,depth);
            V3 check=pt;
            check.y=std::max(check.y,elevation(xz(check),g.bits)+.035f);
            float ok=exposed(p.source,check,g.bits,object)?1.f:0.f;
            grid[j*(cols+1)+i]={pt,lamp.tint,{x,y,ok},78,{float(tiles),gain,blur}};
        }
        size_t begin=r.veils.size();
        for(int j=0;j<rows;j++)for(int i=0;i<cols;i++) {
            int a=j*(cols+1)+i,b=a+cols+1;
            if(grid[a].n.z+grid[a+1].n.z+grid[b].n.z+grid[b+1].n.z<2)continue;
            for(int k:{a,a+1,b+1,b+1,b,a})r.veils.push_back(grid[k]);
        }
        return r.veils.size()>begin;
    }
    bool sheets(const Projector &p,const Light &lamp,const Block *object=nullptr) {
        float depth=std::min(7.6f,p.reach*2.46f);
        if(object) {
            // When a wall backs directly onto a machine it can leave only
            // the top of the plume hanging in space. Keep the body in air.
            if(!exposed(p.source,p.at(0,0,depth),g.bits,object))depth*=.52f;
            if(!exposed(p.source,p.at(0,0,depth),g.bits,object))return false;
        }
        V3 centre=p.at(0,0,depth);
        Vec delta=xz(centre)-xz(eye);
        float d=delta.len();
        if(d<1.9f || d>41 || dot(delta,front(v.yaw))<-2)return false;
        // Looking edge-on should reveal a pool of light, never a flat card.
        float alignment=fog::smooth((std::abs(dot(delta,p.axis))/d-.28f)*1.83f);
        float strength=lamp.gain*alignment*fog::smooth((41-d)/18)*fog::smooth((d-1.9f)/3);
        if(strength<.025f)return false;
        // One dense layer and one wisp behind it. Their common vanishing
        // point gives the rays a little depth without marching the screen.
        const size_t start=r.veils.size();
        if(v.quality && alignment>.72f)
            veil(p,lamp,depth*1.19f,strength*.27f,1.72f,object);
        if(veil(p,lamp,depth,strength,.84f,object))return true;
        r.veils.resize(start);
        return veil(p,lamp,depth*.47f,strength*.66f,.55f,object);
    }
    bool choose(const Actor &a,V3 chest,Light &light) const {
        float best=.016f;
        for(int i=0;i<count;i++) {
            Light l=sources[i];
            float d=dist(a.pos,xz(l.pos));
            float gain=l.gain*fog::smooth((9-d)/5)*fog::smooth((d-1.08f)/.88f);
            if(gain<=best || !exposed(l.pos,chest,g.bits))continue;
            best=gain;
            light={l.pos,l.tint,gain};
        }
        if(best>.016f)return true;
        if(v.flash<=.02f || strike.frame<0 || sheltered(a.pos,g.bits))return false;
        // A bank of rain scatters the flash low over the wet street on the
        // bearing of the strike. Check both the sky and that secondary path.
        Vec d=strike.origin-a.pos;
        d=d*(1/std::max(1.f,d.len()));
        V3 sky=point(a.pos+d*25,chest.y+15);
        V3 scatter=point(a.pos+d*5.2f,elevation(a.pos,g.bits)+.84f);
        if(!exposed(chest,sky,g.bits) || !exposed(chest,scatter,g.bits))return false;
        light={scatter,{.49f,.83f,1},v.flash};
        return true;
    }
    void upload(const Mask &m) {
        glActiveTexture(GL_TEXTURE0+9);
        glBindTexture(GL_TEXTURE_2D,r.mistMap);
        glTexSubImage2D(GL_TEXTURE_2D,0,0,tiles*Mask::height,Mask::width,Mask::height,GL_RED,GL_UNSIGNED_BYTE,m.pixels.data());
        glActiveTexture(GL_TEXTURE0);
        ++tiles;
    }
    // Reuse the same four-metre cells of quantized opaque triangles as
    // the loot cover test. A box selects the prop but never draws it.
    bool furniture(const Block &b,const Light &lamp) {
        const float base=elevation(b,g.bits);
        Projector p{lamp.pos,b,base+.58f*b.h,.43f+.86f*std::hypot(b.w,b.d),.51f+.83f*b.h};
        const size_t start=r.veils.size();
        if(!sheets(p,lamp,&b))return false;
        constexpr int side=mapSize::half/2;
        auto cell=[](float x){return clamp(int((x+mapSize::half)*.25f),0,side-1);};
        Mask m;
        m.clear();
        for(int z=cell(b.z-.5f*b.d);z<=cell(b.z+.5f*b.d);z++)
            for(int x=cell(b.x-.5f*b.w);x<=cell(b.x+.5f*b.w);x++){
                auto bin=r.cover[z*side+x];
                for(unsigned j=0;j<bin.count;j++){
                    const auto &v=r.coverData[bin.begin+j].p;
                    auto at=[&](int k){return V3{float(v[k]),float(v[k+1]),float(v[k+2])}*(1.f/mapSize::units);};
                    const V3 l=at(0),m2=at(3),t=at(6),mid=(l+m2+t)*(1.f/3);
                    if(!inside(xz(mid),b,.16f) || mid.y<base+.05f || mid.y>base+b.h+.22f)continue;
                    if(!inside(xz(l),b,.48f) || !inside(xz(m2),b,.48f) || !inside(xz(t),b,.48f))continue;
                    p.cast(m,l,m2,t);
                }
            }
        if(std::count(m.pixels.begin(),m.pixels.end(),255)<144) {
            r.veils.resize(start);
            return false;
        }
        upload(m);
        return true;
    }
    void scenery() {
        if(r.cover.empty() || !v.quality || tiles>=limit())return;
        for(int i=0;i<count;i++) {
            Light lamp=sources[i];
            Vec origin=xz(lamp.pos);
            if(dist(origin,xz(eye))>22)continue;
            const Block *pick=nullptr;
            float best=0;
            spatial(g.bits).visitSolids(origin-Vec{7,7},origin+Vec{7,7},[&](const Block &b){
                if(b.y || b.h<.74f || b.h>3.54f || std::max(b.w,b.d)>2.48f || std::min(b.w,b.d)<.21f)return;
                Vec d=Vec(b)-origin;
                float len=d.len();
                if(len<1.6f || len>7 || len<.73f*std::max(b.w,b.d)+1)return;
                Vec through=Vec(b)+d*(std::min(7.6f/len,2.46f))-xz(eye);
                float score=dot(d,through)/std::max(.01f,len*through.len())*fog::smooth((8-len)*.37f);
                if(score<.5f || score<=best || dot(through,front(v.yaw))<.33f*through.len())return;
                V3 centre=point(b,elevation(b,g.bits)+b.h*.56f);
                if(!exposed(lamp.pos,centre,g.bits,&b) || !exposed(eye,centre,g.bits,&b))return;
                pick=&b;
                best=score;
            },false);
            lamp.gain*=.61f*best;
            if(pick && furniture(*pick,lamp))return;
        }
    }
    void project(int id,bool held) {
        r.veils.clear();
        if(!count && !v.flash)return;
        // Player first, then the closest visible subjects. Reuse their
        // posed triangle ranges before flushing the opaque actor batch.
        array<std::pair<float,int>,actors> order;
        int n=0;
        for(int j=0;j<actors;j++) {
            const auto &a=g.a[j];
            if(a.hp<=0 || a.fall.active() || (j==id ? held : spans[j].end==spans[j].start))continue;
            float d=dist(xz(eye),a.pos);
            if(d<34)order[n++]={j==id?-1:d,j};
        }
        std::sort(order.begin(),order.begin()+n);
        for(int k=0;k<n && tiles<limit();k++) {
            int j=order[k].second;
            const auto &a=g.a[j];
            const bool creature=a.faction==2;
            float base=elevation(a.pos,g.bits)+a.jump;
            float tall=creature?(a.named()?profile(a.visitor()).height:1.44f):a.eye()-a.jump+.18f;
            V3 chest=point(a.pos,base+tall*.57f);
            Light lamp{};
            if(!choose(a,chest,lamp) || (j!=id && !exposed(eye,chest,g.bits)))continue;
            float half=creature?std::max(1.8f,tall):a.pose==2?1.56f:1.13f;
            Projector p{lamp.pos,a.pos,base+.59f*tall,half,std::max(.94f*half,.86f*tall)};
            if(!sheets(p,lamp))continue;
            const size_t before=r.data.size();
            if(j==id) {
                // First person hides the owner, but the world still needs
                // the body, held gun and pack for the shadow.
                r.human(a,g.time*tick,a.pos+Vec{11,0},0,{},1,-1,&r.handling[id]);
                for(size_t i=before;i<r.data.size();++i)r.data[i].p.y+=base-a.jump;
                record(j,before);
            }
            Mask mask;
            mask.clear();
            for(size_t i=spans[j].start;i+2<spans[j].end;i+=3)
                p.cast(mask,r.data[i].p,r.data[i+1].p,r.data[i+2].p);
            r.data.resize(before);
            upload(mask);
        }
        scenery();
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
    void draw(){
        r.data.insert(r.data.end(),r.veils.begin(),r.veils.end());
    }
};
}
