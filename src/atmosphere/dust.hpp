#pragma once
#include "scatter.hpp"

namespace dc::atmosphere {
struct YardDust {
    struct Lift {
        Vec at{},wind{};
        float age=-1,life=0,size=0,strength=0;
        unsigned seed=0;
        bool wood=false;
    };
    std::array<Lift,24> clouds{};
    unsigned next=0;
    Vec last{};
    float travel=0;
    bool grounded=false;
    std::array<int,Scatter::tiles> waves{};
    void lift(Vec p,Vec down,float size,float strength,bool wood,unsigned seed){
        auto &d=clouds[next++%clouds.size()];
        d={p,down,0,.75f+.91f*unit01(seed+8),size,strength,seed,wood};
    }
    static V3 tint(bool wood){
        return wood?V3{.817f,.589f,.308f}:V3{.664f,.559f,.432f};
    }
    void advance(Stream &pen,const Scatter &ground,const Camera &cam,Vec wind,float force,float dry,
                 float light,WorldState bits,float dt,bool onFoot,Scene &fx){
        const Vec here=mist::xz(cam.eye);
        float step=dist(here,last);
        const bool scuff=dt>0 && onFoot && grounded && step<.8f;
        travel=scuff?travel+step:0;
        last=here;
        grounded=onFoot;
        if(dry<.01f){
            for(auto &d:clouds)d.age=-1;
            return;
        }
        // Only the local player's own boots can loft dust. No hidden
        // actor can advertise its path across a doorway or through cover.
        if(travel>.97f){
            if(Scatter::apron(here,bits) && !sheltered(here,bits)){
                unsigned n=storm::mix(next+823);
                Vec p=here+right(unit01(n)*2*pi)*.14f;
                lift(p,wind*force,.4f,.29f,Scatter::mill(here,bits),n);
            }
            travel=0;
        }
        for(int i=0;i<Scatter::tiles;i++){
            const auto &s=ground.cells[i];
            if(!s.dry)continue;
            const unsigned n=s.seed;
            const float range=dist(here,s.stain);
            const float fade=1-storm::ease(10,15,range);
            if(fade<=0)continue;
            const float shade=unit01(n+5);
            const V3 c=tint(s.sawdust)*light;
            const V3 p=mist::point(s.stain,s.y+.012f);
            for(int j=0;j<2;j++){
                const float turn=unit01(n+9)*pi+j*.39f;
                const float size=.79f+unit01(n+j)*.92f;
                V3 x=mist::point(front(turn),0)*size;
                V3 z=mist::point(right(turn),0)*(size*(.24f+.28f*shade));
                pen.quad(p+x*(j*.43f),x,z,c,.30f*dry*fade,6,shade*82+j);
            }
            // Each patch has its own release time. A gust runs along a
            // street instead of moving an entire block on the same tick.
            float u=(fx.seconds+.67f*shade-.13f*(wind.x*s.stain.x+wind.z*s.stain.z))*.74f;
            const int wave=int(std::floor(u));
            if(dt<=0 || force<.42f || wave==waves[i] || fade<.39f)continue;
            waves[i]=wave;
            unsigned seed=storm::mix(n+wave);
            if(unit01(seed)<.14f)continue;
            lift(s.stain,wind*(.3f+force),1.07f+.58f*shade,force*.48f,s.sawdust,seed);
        }
        for(auto &d:clouds){
            if(d.age<0)continue;
            d.age+=dt;
            float u=d.age/d.life;
            if(u>=1){d.age=-1;continue;}
            Vec p=d.at+d.wind*(dt*(.74f+2.61f*u)*d.size);
            if(blocked(p,bits,.14f) || sheltered(p,bits) || !Scatter::apron(p,bits)){
                d.age=-1;
                continue;
            }
            d.at=p;
            const float y=elevation(p,bits)+.033f;
            const float a=storm::ease(0,.27f,u)*(1-storm::ease(.25f,1,u))*
                         (1-storm::ease(11,15,dist(p,here)))*d.strength*dry;
            if(a<.003f)continue;
            ++fx.dust;
            const float r=d.size*(.39f+.92f*u);
            V3 base=mist::point(p,y);
            // A shallow fan with a thin leading edge, then a separate
            // ragged wisp that shears downwind. Both settle at ankle height.
            const auto axis=mist::point(wind,0);
            const V3 c=tint(d.wood)*light;
            const float seed=unit01(d.seed)*96;
            for(int j=0;j<3;j++){
                const float spread=r*(.24f+.11f*j);
                V3 centre=base+axis*((j-1)*r*.74f)+V3{0,(.19f+.036f*j)*r,0};
                V3 dx=cam.x*(r*.61f)+axis*(r*.4f);
                V3 dy=cam.y*spread+axis*(r*.22f);
                pen.quad(centre,dx,dy,c,a*(.89f-.12f*j),7,seed+j*8+u*.61f);
            }
        }
    }
};
}
