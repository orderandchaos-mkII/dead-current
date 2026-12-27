#pragma once
#include "particles.hpp"
#include "district-fog.hpp"

namespace dc::atmosphere {
// Short-lived folds of exhaust. A knot gets exactly one world-space
// origin as the gas leaves the barrel. The gun can move independently
// of every knot it has already released.
struct Plume {
    enum Kind { Jet, Port, Wisp };
    struct Sheet {
        static constexpr int count=27;
        std::array<V3,count> source{};
        V3 axis{},side{},air{},tint{};
        float width=0,opacity=0,age=-1,life=0,span=0,phase=0;
        float opening=0,veer=0,roll=0;
        Kind kind=Jet;
        int owner=0,born=0;
        bool feeding=false;
    };
    struct Barrel {
        Item frame=None;
        float heat=0,since=3;
        int vents=0;
        unsigned seed=0;
    };
    std::array<Sheet,32> sheets{};
    std::array<Barrel,actors> barrels{};
    unsigned serial=0;
    // Reserve half the pool for the local gun in a busy firefight.
    unsigned player=0,others=0;
    inline static constexpr V3 up{0,1,0};

    static float unit(unsigned k) {return (storm::mix(k)&65535u)*(1.f/65535);}
    // Outer lip in the device models' millimetres, including the two
    // threaded sockets. Keep the narrowest muzzle legible at hip height.
    static constexpr float mouth(Item frame,const Kit::Sockets &parts) {
        constexpr float lip[frameCount]={25,32,22,39,44,27,34,35};
        float radius=isFrame(frame)?lip[frameIndex(frame)]:30;
        if(parts[8]==Lance)radius=35;
        if(parts[2]==Hush || parts[2]==Surge)radius=53;
        if(parts[2]==Veil)radius=36;
        if(parts[2]==Choke)radius=43;
        return .96f+.011f*radius;
    }
    void start(Kind kind,bool local,int owner,V3 at,V3 axis,V3 side,V3 air,float power,
               float scale,float lean,unsigned seed,V3 tint={}) {
        if(power<.025f)return;
        auto &s=sheets[local?(player++%16):(16+others++%16)];
        s.kind=kind;
        s.owner=owner;
        s.age=0;
        s.source[0]=at;
        s.born=1;
        s.axis=axis;s.side=side;s.air=air;s.tint=tint;
        s.opening=lean;
        s.veer=unit(seed+89)*2-1;
        s.phase=unit(seed+137)*110;
        s.roll=(.55f+unit(seed+31)*.68f)*(unit(seed+3)<.5f?1:-1);
        s.feeding=kind==Wisp && local;
        const float rnd=unit(seed+17);
        if(kind==Jet) {
            s.width=scale*.076f;
            s.opacity=.46f*power;
            s.span=.034f+.028f*rnd;
            s.life=.193f+.092f*unit(seed+57);
        } else if(kind==Port) {
            s.width=.026f;
            s.opacity=.25f*power;
            s.span=.064f+.03f*rnd;
            s.life=.22f;
        } else {
            s.width=scale*(.026f+.016f*rnd);
            s.opacity=.68f*power;
            s.span=.33f+.164f*unit(seed+47);
            s.life=.59f+.204f*unit(seed+44);
        }
    }
    void emit(const Renderer &r,const Camera &cam,const Game &g,int id,const View &v,
              const Gunfire &gun,Vec air,float dt,int &emitted) {
        const float decay=std::exp(-dt*1.08f);
        for(auto &b:barrels){b.heat*=decay;b.since+=dt;}
        const V3 wind=sheltered(mist::xz(cam.eye),g.bits)?V3{}:mist::point(air,0);
        const auto &p=g.p[id];
        const float localSize=mouth(p.kit().frame,p.kit().parts);
        for(int i=0;i<gun.count;++i) {
            const auto &h=gun.flashes[i];
            if(!h.fresh || (!h.local && dist(mist::xz(h.at),mist::xz(cam.eye))>18))continue;
            ++emitted;
            // A new report disperses a remaining thread at this muzzle.
            for(auto &s:sheets)if(s.age>=0 && s.owner==h.owner && s.kind==Wisp){
                s.feeding=false;
                s.opacity*=.38f;
            }
            auto &b=barrels[h.owner];
            if(b.frame!=h.style.frame)b={h.style.frame};
            b.seed=storm::mix(h.seed+ ++serial*7151u);
            b.since=0;b.vents=0;
            const auto style=h.style.print();
            const float pressure=std::min(1.2f,h.style.energy());
            const float strength=pressure*(1-.84f*h.aim);
            const float size=h.local?localSize:mouth(h.style.frame,g.a[h.owner].weapon.parts);
            b.heat=std::min(1.f,b.heat+.12f+.163f*pressure);
            const auto flow=h.local?wind:sheltered(mist::xz(h.at),g.bits)?V3{}:mist::point(air,0);
            for(int j=0;j<2;j++){
                const float edge=(j?1:-1)*(.33f+.49f*unit(b.seed+7*j));
                start(Jet,h.local,h.owner,h.at,h.axis,h.side,flow,strength,
                      style.width*5.9f*(.38f+.62f*size),edge,b.seed+j*712,style.dye);
            }
            // A short, detached strand. Never read a remote muzzle after
            // it has left the visibility-tested set, or follow a hidden gun.
            if(!h.local){
                start(Wisp,false,h.owner,h.at,h.axis,h.side,flow,.18f+.78f*b.heat,1.46f*size,
                      .34f*unit(b.seed+87)-.17f,b.seed+689);
            }
        }
        auto &b=barrels[id];
        const bool held=v.showDevice() && isFrame(p.kit().frame) && !p.holstered && p.grip()!=Grip::Fists;
        if(!held || b.frame!=p.kit().frame)b={};
        if(held && v.ads<.86f){
            // Cases and vapour start at the same animated port, including
            // the break-action's delayed extraction during a reload.
            for(auto &shell:r.casings)if(shell.local && shell.frame==p.kit().frame &&
                                           shell.elapsed>=0 && shell.elapsed<dt) {
                V3 at=cam.unproject(casingPoint(p,v,g.a[id].swing,shell.hand));
                if(!traceLaser(r,g,id,cam.eye,at).contact)
                    start(Port,true,id,at,cam.z,cam.x,wind,1-v.ads,1,shell.hand,b.seed+99);
            }
        }
        bool cooling=held && !p.reload && b.heat>.065f && b.since<.93f;
        V3 tip{};
        if(cooling){
            tip=cam.unproject(weaponPoint(p,v,g.a[id].swing));
            if(traceLaser(r,g,id,cam.eye,tip).contact)cooling=false;
        }
        // Leave space between releases. A single discharge produces one
        // faint curl. A hot barrel releases several unequal fragments.
        static constexpr float release[]={.068f,.376f,.691f,.912f};
        if(cooling && b.vents<4 && b.since>=release[b.vents]){
            int n=b.vents++;
            if(n==0 || b.heat>.36f) {
                unsigned seed=b.seed+45+n*10271;
                float lean=(unit(seed)-.5f)*.28f;
                start(Wisp,true,id,tip,cam.z,cam.x,wind,(.40f+.68f*b.heat)*(1-.84f*v.ads),
                      localSize*(.71f+.49f*b.heat),lean,seed);
                if(n==0 && b.heat>.57f) {
                    start(Wisp,true,id,tip,cam.z,cam.x,wind,.44f*b.heat*(1-.89f*v.ads),
                          localSize*.81f,lean>.0f?-.17f:.17f,seed+347);
                }
            }
        }
        for(auto &s:sheets)if(s.age>=0 && s.born<Sheet::count){
            const int last=std::min(Sheet::count,1+int((Sheet::count-1)*s.age/s.span));
            const V3 previous=s.source[s.born-1];
            if(s.feeding && (!cooling || s.owner!=id || dist(mist::xz(previous),mist::xz(tip))>.115f ||
                            std::abs(previous.y-tip.y)>.115f))s.feeding=false;
            const float d=std::max(1,last-s.born);
            for(int n=s.born;n<last;n++){
                s.source[n]=s.feeding?previous+(tip-previous)*((n+1-s.born)/d):previous;
            }
            s.born=last;
        }
    }
    static V3 place(const Sheet &s,int i,float u,float t) {
        V3 p=s.source[i];
        float rise=0,push=0,cross=0;
        const float entrained=std::max(0.f,t-.084f*(1-std::exp(-11.9f*t)));
        if(s.kind==Jet) {
            float kick=1-std::exp(-16*t);
            push=kick*(.126f+.183f*(1-u));
            cross=kick*(.153f-.063f*u)*s.opening;
            rise=t*(.27f+.4f*s.veer+.32f*(1-u));
        } else if(s.kind==Port){
            float kick=1-std::exp(-16*t);
            push=-.02f*kick;
            cross=.085f*kick*s.opening;
            rise=t*.35f;
        } else {
            push=.024f*(1-std::exp(-19*t))+.064f*t;
            rise=.375f*t+.111f*entrained;
            cross=s.opening*entrained;
        }
        // Two bends with different scales, attached to the travelling
        // gas. Roll up the leading edge only. No rotation of the plume
        // as a whole, and no shared cone that grows with altitude.
        const float f=std::min(1.f,t*4.2f);
        const float q=u*3.14f+s.phase;
        const float hook=1-storm::ease(.03f,.59f,u);
        const float angle=hook*(1.09f+f*2.84f);
        // A wider nozzle opens the sheet without amplifying each bend.
        float span=std::min(s.width,s.kind==Wisp?.042f:.077f)*f;
        cross+=span*(s.roll*std::sin(angle)*.79f+.60f*std::sin(q*1.76f+1.61f*t)
                    +.21f*std::sin(q*3.13f-1.71f*t));
        rise+=span*((std::cos(angle)-1)*.24f+.19f*std::sin(q*1.28f+t));
        push+=span*(.55f*std::sin(q*1.71f+1.9f*t));
        return p+s.axis*push+s.side*cross+up*rise+s.air*(entrained*(.72f+.36f*s.veer+.32f*u));
    }
    void paint(Stream &pen,const Camera &cam,float dt) {
        constexpr float step=1.f/(Sheet::count-1);
        for(auto &s:sheets){
            if(s.age<0)continue;
            const float age=s.age;
            if(age>=s.life+s.span || s.opacity<.008f){s.age=-1;continue;}
            s.age+=dt;
            const int count=s.born;
            if(count<2)continue;
            std::array<V3,Sheet::count> strip;
            for(int i=0;i<count;i++){
                float u=i*step;
                strip[i]=place(s,i,u,std::max(0.f,age-u*s.span));
            }
            Stream::Vertex prev[2]{};
            V3 across=s.side;
            for(int i=0;i<count;i++){
                float u=i*step,t=std::max(0.f,age-u*s.span);
                float ageFraction=std::min(1.f,t/s.life);
                V3 along=strip[std::min(i+1,count-1)]-strip[std::max(i-1,0)];
                // A wide sheet must not turn inside-out at each tight
                // kink. Orient it along a wider run of the same curve.
                const int reach=s.kind==Wisp?4:2;
                const V3 tangent=strip[std::min(i+reach,count-1)]-strip[std::max(i-reach,0)];
                V3 x=V3::unit(V3::cross(tangent,strip[i]-cam.eye));
                if(x.x*across.x+x.y*across.y+x.z*across.z<0)x=x*-1;
                across=V3::unit(x+across*.84f);
                const float body=storm::ease(0,.19f,u)*(1-storm::ease(.87f,1.f,u));
                float loose=storm::ease(0,.84f,ageFraction);
                float width=s.width*(.40f+.71f*loose+.14f*std::sin(s.phase+8*u))*
                            (.25f+.75f*body);
                // Foreshortened knots can otherwise pile into a bright
                // pinprick when a curve points directly at the viewer.
                const V3 projected=V3::cross(along,V3::unit(strip[i]-cam.eye));
                const float stretch=storm::ease(.000001f,.000046f,
                    projected.x*projected.x+projected.y*projected.y+projected.z*projected.z);
                const float alpha=s.opacity*body*(.45f+.55f*stretch)*storm::ease(0,.049f,ageFraction)*
                                  (1-storm::ease(.145f,1,ageFraction));
                const V3 dye=V3{.719f,.79f,.845f}+s.tint*(.16f*(1-storm::ease(0,.085f,t)));
                const V3 dx=across*width;
                Stream::Vertex pair[2]={{strip[i]-dx,dye,-1,u,alpha,1,s.phase},
                                        {strip[i]+dx,dye, 1,u,alpha,1,s.phase}};
                if(i && (alpha>.001f || prev[0].alpha>.001f)){
                    for(auto &k:{prev[0],prev[1],pair[1],prev[0],pair[1],pair[0]})pen.points.push_back(k);
                }
                prev[0]=pair[0];prev[1]=pair[1];
            }
        }
    }
};
}
