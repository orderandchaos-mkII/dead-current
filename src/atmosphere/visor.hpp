#pragma once
#include "atmosphere.hpp"

namespace dc::atmosphere {
// A shallow height field on the inside of the view, kept in visor space.
// Most of the water pins in place. A bead that has gathered enough water
// breaks free and leaves a much finer, discontinuous trail behind it.
struct Lens {
    static constexpr int w=800,h=450;
    struct Drop {
        float x=0,y=0,r=0,tilt=0,pinch=0,phase=0;
        float pin=0,wait=0,speed=0,age=0,loss=0,nextTrace=0;
        bool active()const{return r>.36f && y>-5;}
    };
    struct Trace {
        float x=0,y=0,w=0,life=0;
    };
    std::array<Drop,320> drops{};
    std::array<Trace,1024> trails{};
    std::array<uint8_t,w*h> film{};
    unsigned seed=345,cursor=0,trace=0;
    float arrival=0;
    bool wet=false;
    float random(){return float(storm::mix(++seed)&65535u)/65535.f;}

    void clear(){
        wet=false;
        drops={};trails={};
        cursor=trace=0;
        arrival=0;
    }
    void hit(float x,float y,float r){
        // Reuse a dry patch first. A burst of spray mustn't blink out
        // a large drop just as it starts to run down the glass.
        auto *slot=&drops[cursor%drops.size()];
        for(size_t i=0;i<drops.size();i++){
            auto &candidate=drops[cursor++%drops.size()];
            if(!candidate.active()){slot=&candidate;break;}
            if(candidate.r<slot->r)slot=&candidate;
        }
        *slot={x,y,r,random()-.5f,.04f+.29f*random(),random()*2*pi,
               2.23f+.61f*random(),.15f+random()*1.64f,0,0,.078f+.14f*random()};
    }
    void rain(float amount,float dt){
        if(amount<.002f)return;
        arrival+=amount*dt*43.f;
        while(arrival>=1){
            arrival-=.43f+1.1f*random();
            float x=random()*w,y=random()*h;
            const float dx=x/w-.5f,dy=y/h-.5f;
            if(dx*dx+dy*dy<.026f)continue;
            float t=random();
            // Water collects at the upper seal. A few drops there start
            // heavy and run early, leaving most specks in place.
            const float lip=storm::ease(.69f,.94f,y/h);
            const float r=.60f+(2.46f+.64f*lip)*t*t*t;
            hit(x,y,r);
            // Tiny satellites break up the regular spacing, mostly
            // around the larger hits. They stay on the glass.
            if(t>.57f){
                const int n=1+int(3*random());
                for(int i=0;i<n;i++){
                    const float a=2*pi*random(),d=r+2+10*random();
                    hit(x+d*std::cos(a),y+d*std::sin(a),.56f+.48f*random());
                }
            }
        }
    }
    void merge(Drop &d){
        for(auto &b:drops){
            if(&d==&b || !b.active() || b.r>d.r)continue;
            float x=b.x-d.x,y=b.y-d.y;
            const float reach=.92f*(d.r+b.r);
            if(x*x+y*y>reach*reach)continue;
            float mass=b.r*b.r/(d.r*d.r+b.r*b.r);
            d.x+=x*mass;
            d.y+=y*mass;
            d.r=std::min(3.53f,std::sqrt(d.r*d.r+b.r*b.r));
            b={};
        }
    }
    void step(bool exposed,float amount,float dt,float cross){
        if(exposed)rain(amount,dt);
        for(auto &tr:trails)if(tr.life>0)tr.life-=dt;
        for(auto &d:drops){
            if(!d.active())continue;
            d.age+=dt;
            bool release=d.wait>0 && d.wait<=dt;
            d.wait-=dt;
            if(d.r>1.4f && (d.speed>1 || release))merge(d);
            // Contact hysteresis. A moving bead can keep going with
            // less water than was needed to start it. Small beads dry
            // where they land, even during a head turn.
            float surplus=d.r-(d.speed>1?d.pin*.69f:d.pin);
            const float drag=.71f+.29f*std::sin(d.phase+d.y*.102f);
            const float wanted=d.wait<=0 && surplus>0?std::min(112.f,11.f+72.f*surplus)*drag:0;
            d.speed+=(wanted-d.speed)*(dt*(wanted>d.speed?4.8f:9.2f));
            const float travel=dt*d.speed;
            d.r-=dt*d.loss+travel*.0043f;
            if(travel<.002f)continue;
            const float eddy=std::sin(d.phase+d.y*.059f)+.49f*std::sin(d.y*.17f-d.phase);
            const float lean=.184f*eddy+cross*.19f+d.tilt*.14f;
            // Deposit by distance, so a slow or stalling drop doesn't
            // exhaust the trail pool. Leave occasional dry breaks.
            for(;d.nextTrace<travel;d.nextTrace+=1.08f){
                const float y=d.y-d.nextTrace;
                const float width=.29f*d.r*(.96f+.38f*std::sin(y*.39f+d.phase)
                                               +.29f*std::sin(y*.17f-d.phase));
                if(width>.24f)trails[trace++%trails.size()]={d.x+lean*d.nextTrace,y,width,.42f+.77f*drag};
            }
            d.nextTrace-=travel;
            d.x+=lean*travel;
            d.y-=travel;
        }
    }
    // Rasterise a soft lopsided cap. The actual gradient, including the
    // places where two lobes meet, drives the optics in the film shader.
    void cap(float cx,float cy,float rx,float ry,float slant,float pinch,float strength){
        int x0=std::max(0,int(cx-1.55f*rx)),x1=std::min(w-1,int(cx+1.55f*rx));
        for(int j=std::max(0,int(cy-ry));j<=std::min(h-1,int(cy+ry));j++){
            const float y=(j+.5f-cy)/ry;
            for(int i=x0;i<=x1;i++){
                const float x=((i+.5f-cx)/rx+slant*y)*(1+pinch*y);
                const float q=1-x*x-y*y;
                if(q<=0)continue;
                auto &pixel=film[j*w+i];
                pixel=std::max(pixel,uint8_t(255.f*strength*q*(1.42f-.42f*q)));
            }
        }
    }
    bool draw(bool worn,bool exposed,float amount,float dt,float cross=0){
        if(!worn){
            const bool old=wet;
            if(wet || cursor || arrival!=0)clear();
            return old;
        }
        if(!wet && (!exposed || amount<.002f))return false;
        const bool old=wet;
        const int steps=std::max(1,int(std::ceil(dt/tick-.0001f)));
        for(int i=0;i<steps;i++)step(exposed,amount,dt/steps,cross);
        film.fill(0);
        wet=false;
        for(const auto &t:trails)if(t.life>0){
            wet=true;
            cap(t.x,t.y,t.w+.67f,1.92f,0,.06f,
                (.32f+.24f*t.w)*storm::ease(0,.89f,t.life));
        }
        for(const auto &d:drops)if(d.active()){
            wet=true;
            float size=d.r*(.60f+.4f*storm::ease(0,.09f,d.age));
            float weight=storm::ease(.36f,1.4f,d.r);
            const float k=.25f+.71f*std::sqrt(weight);
            const float stretch=.0041f*d.speed;
            const float rx=.83f+size*(.98f-.24f*d.pinch-.42f*stretch);
            const float ry=.74f+size*(1.07f+d.pinch+stretch);
            cap(d.x,d.y,rx,ry,.52f*d.tilt,d.pinch+stretch,k);
            if(d.r>1.08f){
                const float offset=rx*(d.tilt>0?.47f:-.47f);
                cap(d.x+offset,d.y+ry*(.19f+1.22f*d.pinch),rx*.64f,ry*.76f,
                    -.45f*d.tilt,d.pinch,k*.77f);
            }
        }
        return wet || old;
    }
};
}
