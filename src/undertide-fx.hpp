#pragma once
#include "tissue.hpp"

namespace dc::tide {
using namespace tissue;
using H=Haunting;
constexpr Color cold{.21f,1.2f,.96f}, ember{1.34f,.054f,.341f}, vein{.37f,.029f,.106f};
constexpr V3 up{0,1,0};

// Rings run towards the hole. Only the seam radiates light. Ribbons share
// sampled banks and collapse back under the water as the shell moves off.
inline void rift(Renderer &r,Vec at,float y,float age,bool near,const WorldState *world,bool returning=false) {
    Sculpt s{r};
    const float t=age, spin=t*2.63f;
    const float open=smooth((age-.13f)/2.38f)*(1-smooth((age-3.71f)/1.58f));
    if (age<0 || age>5.32f) return;
    const float erupt=returning?0:smooth((age-2.36f)/.63f)*(1-smooth((age-3.f)/.88f));
    constexpr int count=64;
    const int n=near?count:count/2;
    array<V3,count+1> rays;
    array<float,count+1> radii;
    const auto *cut=world ? &r.breachSurface(at,*world) : nullptr;
    if(cut)at=cut->centre;
    auto level=[&](V3 p){return cut ? cut->height({p.x,p.z}) : y;};
    auto constrain=[&](V3 p,float pad) {
        if(!cut)return p;
        const Vec q=cut->trim({p.x,p.z},pad);
        return V3{q.x,p.y,q.z};
    };
    V3 centre{at.x,(cut?cut->height(at):y)+.027f,at.z};
    for (int i=0;i<=n;++i) {
        const float a=(i%n)*2*pi/n;
        rays[i]={std::cos(a),0,std::sin(a)};
        float cap=2.61f;
        if(cut) {
            // Cover the whole sector. One ray through a doorway must not
            // pull the next two chords through the adjacent wall.
            int j=(i%n)*BreachSurface::directions/n;
            const int stride=BreachSurface::directions/n;
            for(int step=-stride;step<=stride;++step) {
                int k=(j+step+BreachSurface::directions)%BreachSurface::directions;
                cap=std::min(cap,std::max(0.f,cut->extent[k]-.075f));
            }
        }
        radii[i]=open*std::min(1.f,cap/2.71f)*
            (2.43f+.096f*std::sin(a*7-spin)+.063f*std::sin(a*17+spin*1.7f));
    }
    if (open>.02f) {
        auto point=[&](int i,float distance,float lift) {
            auto p=centre+rays[i]*(radii[i]*distance);
            p.y=level(p)+lift;
            return p;
        };
        for (int i=0;i<n;++i) {
            const float a=i*2*pi/n;
            if(std::min(radii[i],radii[i+1])<.006f)continue;
            V3 p=point(i,.92f,.034f),q=point(i+1,.92f,.034f);
            V3 b=point(i,1,.045f),c=point(i+1,1,.045f);
            // Local coordinates let the material turn at a different
            // rate from the foam without ticking the whole scene shader.
            // A single planar fan would cut through the grade on a slope.
            // Sample shared concentric courses and retain the radial UVs.
            int steps=near && cut ? 5 : 2;
            auto texel=[&](int j,float u) {
                return Vertex{u>0?point(j,u*.92f,.027f+u*.007f):centre,{},
                              {rays[j].x*u,rays[j].z*u,age},53};
            };
            auto v=texel(i,0.f),w=v;
            for(int row=1;row<=steps;row++) {
                auto o=texel(i,row/float(steps)),e=texel(i+1,row/float(steps));
                auto emit=[&](const Vertex &a,const Vertex &b,const Vertex &c) {
                    if(cut)cut->facet(r,a,b,c);
                    else {r.data.push_back(a);r.data.push_back(b);r.data.push_back(c);}
                };
                emit(v,o,e);
                if(row>1)emit(e,w,v);
                v=o;w=e;
            }
            s.strip(p,q,c,b,up,vein*(.46f+.34f*std::sin(5*a-spin)),1);
            s.strip(b,c,point(i+1,1.041f,.04f),point(i,1.041f,.04f),up,
                    (std::cos(11*a+spin)>.53f?cold:ember)*(.67f+.53f*erupt),1);
            if (!near && (i&1)) continue;
            float pulse=std::pow(.5f+.5f*std::sin(a*13+spin*2),3.f);
            float height=(.065f+(.41f+erupt*.82f)*pulse)*open;
            V3 tip=b+rays[(i+n/4)%n]*(height*.33f)+up*height-rays[i]*(height*.17f);
            tip=constrain(tip,.021f);
            V3 foot=b+(c-b)*.21f;
            V3 elbow=foot*.66f+tip*.34f-rays[i]*(.14f*height);
            V3 edge=(c-b)*.2f;
            s.strip(foot-edge,foot+edge,elbow+edge*.38f,elbow-edge*.38f,rays[i],vein,1);
            s.face(elbow-edge*.38f,elbow+edge*.38f,tip,rays[i],(i%3 ? ember : cold)*(.46f+erupt*.44f),1);
            if (pulse>.39f) {
                s.section(tip,tip+up*(.045f+height*.16f),.026f*open,.004f,1,cold,4,0,1);
                auto drop=tip+up*(height*.26f);
                s.section(drop,drop+up*.052f,.028f,.003f,1,ember,4,1,1);
            }
        }
    }
    if (near && open>.18f) {
        // Threaded arcs lift away from the rim, leaving suspended droplets.
        for (int j=0;j<9;++j) {
            float offset=j*2.39f, turn=spin*(.39f+.05f*(j%4));
            const float strength=.5f+.5f*std::sin(t*3.39f+j*1.75f);
            V3 prev{};
            for(int k=0;k<=16;k++) {
                const float u=k/16.f, w=std::sin(pi*u);
                const float a=offset+turn-u*(.86f+.33f*strength);
                V3 dir{std::cos(a),0,std::sin(a)};
                V3 p=centre+dir*(open*(2.24f+.52f*w+.078f*std::sin(6*a+spin)));
                p=constrain(p,.04f);
                p.y=level(p)+.062f+open*w*(.11f+.49f*strength+erupt*.77f);
                if (k) s.strip(prev,p,p+up*(.018f+.038f*w),prev+up*.022f,dir,
                                (j%3 ? cold : ember)*(.57f+.48f*strength),1);
                prev=p;
            }
        }
        for(int k=0;k<46;++k) {
            float u=std::fmod(t*(.63f+.11f*(k%5))+.618f*k,1.f);
            float a=k*2.4f+u*.83f+t*.36f;
            V3 d{std::cos(a),0,std::sin(a)};
            V3 p=centre+d*open*(1.67f+.96f*u)+up*(open*u*(1.21f+.88f*std::sin(k*3.f)+erupt));
            p=constrain(p,.055f);
            p.y+=level(p)-level(centre);
            float size=.032f*(1-u)*open;
            s.section(p,p+up*(size*4)+d*size,size,size*.18f,1,(k%2?cold:ember)*(.98f-u*.56f),4,1,1);
        }
    }
    if(returning)return;
    // Thin concentric breakers contract to the exact impact at three seconds.
    for (int k=0;k<3;++k) {
        float u=age/3.f+k/3.f;u-=std::floor(u);
        if (age>=3) u=1.f-(age-3)*.77f;
        const float rad=age<3 ? 4.8f*(1-u) : (age-3)*(3.6f+1.2f*k);
        if (u<=0 || rad<open*2.54f) continue;
        float width=.034f+.059f*(age>=3 ? u:u*u);
        for (int i=0;i<n;i++) {
            const float a=i*2*pi/n;
            if (std::sin(a*6+spin+k*1.7f)<-.69f) continue;
            float wobble=.06f*std::sin(7*a+spin);
            V3 p=centre+rays[i]*(rad+wobble),q=centre+rays[i+1]*(rad+wobble);
            if(cut && (rad+wobble+width>cut->limit({rays[i].x,rays[i].z}) ||
                       rad+wobble+width>cut->limit({rays[i+1].x,rays[i+1].z})))continue;
            p.y=level(p)+.036f;q.y=level(q)+.036f;
            s.strip(p,q,q+rays[i+1]*width,p+rays[i]*width,up,
                    (age<3?cold:ember)*(.2f+.84f*u),1);
        }
    }
}

// Ripple at the future lips. Its outer flecks follow the actual bite oval.
inline void warning(Renderer &r,const H &h,int age,WorldState bits) {
    if (!h.leapAt || h.stopped) return;
    const float u=float(h.phase(age))/H::warning;
    if (u<0 || u>1.3f) return;
    Sculpt s{r};
    for (int k=0;k<36;++k) {
        const float a=k*pi/18;
        auto at=[&](float b,float d,float lift) {
            const Vec p=h.rim(b,d);
            return V3{p.x,elevation(p,bits)+.053f+lift,p.z};
        };
        const float reach=1-.76f*smooth(u);
        const float flash=1-smooth((u-1.f)/.3f);
        if (k%4!=0) s.strip(at(a,reach,0),at(a+.175f,reach,0),
            at(a+.175f,reach+.068f,0),at(a,reach+.068f,0),up,ember*flash,1);
        if (k%2==0) {
            float height=.08f+.11f*std::cos(k*3.f+u*13.f)+.64f*smooth((u-.85f)*7)*flash;
            s.face(at(a,1,0),at(a+.089f,1,0),
                   at(a+.09f,.8f,height*.55f),up,cold*flash,1);
        }
    }
}

// Each annulus has its own rhythm and missing teeth. The crooked profile
// has a dark root, an enamel shoulder, and a pale curved tip. The world
// model and the victim's cutaway share this construction.
inline void teeth(Sculpt &s,V3 centre,V3 x,V3 y,V3 back,float radius,float bite,float time,int row,
                  float value,bool inside,int count) {
    const float roll=.214f*row+.074f*std::sin(3.7f*time-row*.8f);
    const float step=2*pi/count;
    const float material=inside ? 52 : 0;
    auto radial=[&](float a) {return x*std::cos(a)+y*std::sin(a);};
    for (int k=0;k<count;++k) {
        float seed=7.837f*k+row*11.34f;
        float a=step*k+roll;
        const V3 dir=radial(a),side=radial(a+pi*.5f);
        const float skew=std::sin(a*3+row+time*3);
        const float n=.5f+.5f*std::sin(seed*37.68f);
        const float width=radius*step*(.28f+.134f*n);
        const float r=radius*(.976f+.036f*skew+.024f*n);
        const float depth=radius*(.047f*skew+.016f*std::sin(seed));
        const V3 root=centre+dir*r+back*depth;
        const float rim=(.063f+.042f*std::sin(5*a+time*3.8f))*radius;
        const float edge=value*(.81f+.17f*std::sin(a*2+1.2f)+.15f*std::cos(a*7-2*time));
        const V3 baseL=root-side*(width*1.18f),baseR=root+side*(width*1.18f);
        const V3 cap=root-back*rim;
        const V3 outside=centre+dir*(radius*1.17f)-back*(.018f*radius);
        s.face(baseL,cap,baseR,back*(-1),Color{.88f,.094f,.239f}*edge,material);
        s.face(baseL,outside,cap,dir*(-1),Color{.592f,.048f,.17f}*edge,material);
        s.face(cap,outside,baseR,back*(-1),Color{.398f,.029f,.119f}*edge,material);
        const float length=radius*(.154f+.118f*n+.31f*bite+.113f*(k%5==2));
        const float hook=radius*(.065f+.069f*n+.21f*(1-bite));
        V3 middle=root-dir*(length*.59f)+back*(hook*.24f);
        V3 tip=root-dir*length+back*hook+side*(.49f*width*std::cos(seed));
        const V3 ridge=middle-back*(width*.61f);
        const V3 left=middle-side*(width*.51f),right=middle+side*(width*.51f);
        const Color bone=jaw*edge;
        if (inside) {
            // A gnarled gum collar and six cross sections. The back edge
            // hooks inward, and a few broken tips leave irregular gaps.
            const float lean=.54f*std::cos(seed*7.44f);
            const float size=(n<.09f?.36f:.74f+.41f*n)*length;
            const V3 base=root+dir*(width*.23f);
            array<V3,7> prior{};
            for(int j=0;j<=6;++j) {
                const float u=j/6.f;
                const float phase=std::sin(pi*u);
                const V3 centreLine=base-dir*(size*u)+side*(width*(lean*u*u+.16f*phase))
                    +back*(hook*(u*u*u-.18f*phase)-.04f*radius);
                const float breadth=width*(.74f+.16f*phase)*(1-u*u*.93f);
                const V3 enamel=bone*(.53f+.62f*u);
                array<V3,7> next;
                for(int m=0;m<7;++m) {
                    const float arc=(m-3)*pi/5.6f;
                    next[m]=centreLine+(side*std::sin(arc)-back*(.83f*std::cos(arc)))*breadth;
                    if (j && m) {
                        const auto norm=Sculpt::unit(side*std::sin(arc-.21f)-back*std::cos(arc-.21f)-dir*(u*.4f));
                        float tone=m==1?.43f:m==2?.76f:m==3?1.f:m==4?.94f:m==5?.71f:.52f;
                        const Color hue=m==1 ? Color{.46f,.817f,.84f}*edge : enamel;
                        s.strip(prior[m-1],prior[m],next[m],next[m-1],norm,hue*tone,52);
                    }
                }
                if (!j) {
                    for (int m=0;m<6;++m) {
                        const float a=(m-2.5f)*pi/5.6f;
                        const Color gum=(m==2?Color{.782f,.12f,.184f}:m==1?Color{.52f,.042f,.133f}:vein);
                        const V3 lip=centreLine+dir*(width*1.28f)-back*(width*(1.12f+.19f*n));
                        s.face(next[m],next[m+1],lip,side*std::sin(a)-back*std::cos(a),gum*edge,52);
                    }
                }
                prior=next;
            }
        } else {
            s.strip(baseL,cap,ridge,left,back*(-1),bone*.88f,material);
            s.strip(cap,baseR,right,ridge,dir*(-1),bone*.53f,material);
            s.face(left,ridge,tip,back*(-1),bone*1.33f,material);
            s.face(ridge,right,tip,dir*(-1),bone*.89f,material);
            s.face(baseL,left,tip,side*(-1),bone*.34f,material);
            s.face(baseR,right,tip,side,bone*.46f,material);
        }
    }
}

// A local perspective shot. The real camera never enters the opaque shell.
// The lip approaches the lens and falls away on the same tick as the spit.
inline void swallowed(Renderer &r,float ticks,float descent=-1) {
    Sculpt s{r};
    const float t=ticks/60.f;
    const float ingress=smooth((ticks-1)/H::draw);
    const bool fatal=descent>=0;
    const float egress=fatal ? 0 : smooth((ticks-H::spit+6)/20);
    // The two contractions match the external gag and final swallow.
    // Cross successive, individually modelled rows, then the last black fold.
    const float dive=fatal ? .76f*smooth((descent-15)/34)+1.92f*smooth((descent-39)/39)
                                +2.26f*smooth((descent-71)/28) : 0;
    const float dim=fatal?1-smooth((descent-58)/38):1;
    const float gulp=fatal ? std::exp(-.096f*std::abs(descent-41))+
                              std::exp(-.115f*std::abs(descent-73)) : 0;
    const float close=ingress*(1-egress);
    const float recoil=std::exp(-.136f*std::abs(ticks-H::draw))+.89f*std::exp(-.136f*std::abs(ticks-H::draw-41));
    const float pull=.103f*std::sin(t*7.31f)+.064f*std::sin(t*15.64f);
    const float roll=.19f*std::sin(t*3.92f)+.043f*std::sin(t*17.47f)+dive*.47f+.141f*gulp;
    const V3 x{std::cos(roll),std::sin(roll),0}, y{-x.y,x.x,0}, back{0,0,1};
    const float eye=.30f+1.38f*(1-close)+2.37f*egress+.045f*recoil-dive+.06f*gulp;
    auto ring=[&](int i) {
        const float d=i*.372f;
        const float ripple=.56f+.44f*std::sin(t*6.2f-i*.832f);
        return V3{.11f*std::sin(4.63f*t-.79f*i)+.08f*std::sin(d*2)+.026f*recoil,
                  .059f*std::sin(t*7.1f-i*.85f)+pull*.38f,
                  eye+d+.053f*ripple};
    };
    auto width=[&](int i) {
        const float clampDown=.5f+.5f*std::sin(t*7.f-i*.819f);
        return (.896f-.037f*i)*(.98f-.11f*clampDown-.142f*recoil-.164f*gulp);
    };
    auto normal=[&](float a){return x*std::cos(a)+y*std::sin(a);};
    constexpr int depth=12, folds=48;
    for (int row=0;row<depth;++row) {
        const float light=dim*std::exp(-std::max(0.f,row*.244f-.41f*dive))*(1.f-.65f*smooth((row-6)/5.f));
        const float tension=close*(.31f+.41f*recoil+.22f*std::sin(t*7.41f-row*.93f));
        const V3 p=ring(row),q=ring(row+1);
        auto wall=[&](int which,float a){
            const float fold=.054f*std::cos(a*12+which*.55f-t*2.74f);
            return ring(which)+normal(a)*(width(which)*(1.058f+fold));
        };
        for (int k=0;k<folds;++k) {
            float a=k*2*pi/folds, b=(k+1)*2*pi/folds;
            Color hue=k%9==1 ? Color{.174f,.066f,.138f} : k%4==1 ? vein : Color{.173f,.011f,.076f};
            const V3 start=wall(row,a),end=wall(row,b),next=wall(row+1,b),last=wall(row+1,a);
            s.strip(start,end,next,last,normal(a)*(-1),hue*(light*(.83f+.17f*std::sin(row+k*1.24f))),52);
            // An asymmetric, continuous lip between the rows of teeth.
            const float ridge=.117f+.028f*std::sin(k+t*4.86f);
            const auto lo=start*.71f+last*.29f-normal(a)*(ridge*width(row));
            const auto hi=end*.71f+next*.29f-normal(b)*(ridge*width(row));
            const auto low=lo+back*.073f, high=hi+back*.073f;
            s.strip(start,end,hi,lo,back*(-1),Color{.454f,.038f,.124f}*(light*(1+.26f*std::sin(k))),
                    52);
            s.strip(lo,hi,high,low,normal(a)*(-1),Color{.62f,.066f,.178f}*light,52);
            s.strip(low,high,next,last,normal(a)*(-1),Color{.27f,.013f,.068f}*light,52);
            if (!row) {
                const float swell=.06f*std::sin(7*a+t*6.f);
                const float swell2=.06f*std::sin(7*b+t*6.f);
                const V3 aa=p+normal(a)*(1.13f+swell),bb=p+normal(b)*(1.13f+swell2);
                s.strip(start,end,bb,aa,back*(-1),hue*.92f,52);
                s.strip(aa,bb,p+normal(b)*(1.48f+swell2)+back*.14f,
                    p+normal(a)*(1.48f+swell)+back*.14f,back*(-1),hue*.42f,52);
            }
        }
        teeth(s,p,x,y,back,width(row),tension,t,row,light,true,17+2*(row%4));
        if (row==depth-1) disk(s,q,x*.72f,y*.72f,back*(-1),{.002f,.001f,.007f},40,52);
    }
    // Elastic threads span only the foreground. Break them on the way out.
    if (egress<.7f && dive<1.54f) for (int i=0;i<8;++i) {
        float a=i*2.376f+.163f*std::sin(t*4+i);
        const V3 p=ring(2)+normal(a)*width(2)*.93f;
        const V3 q=ring(3)+normal(a+1.04f+.38f*std::sin(t*2.44f+i))*width(3)*.92f;
        V3 prev=p;
        for (int k=1;k<=6;++k) {
            float u=k/6.f;
            V3 pt=p*(1-u)+q*u-y*(u*(1-u)*(.29f+.24f*std::sin(2*t+i)));
            V3 across=x*(.0024f+.0015f*std::sin(t*8+i))+y*.0019f;
            s.strip(prev-across,prev+across,pt+across,pt-across,back*(-1),cold*.58f,52);
            prev=pt;
        }
    }
}
} // namespace dc::tide
