// Included in EncounterFx. The atmospheric layer writes to the existing
// depth-tested additive batch. No render targets or persistent particle list.
    struct Pulse {
        V3 source;
        float weight=0;
        int tint=1;
    };
    static float rise(float x) {x=clamp(x,0.f,1.f);return x*x*(3-2*x);}
    static float hash(int seed) {
        unsigned h=uint32_t(seed)*0x9e3779b9u+0xd5735847u;
        h=(h^(h>>16))*0x7feb352du;h=(h^(h>>15))*0x846ca68bu;
        return float((h^(h>>16))>>8)/16777216.f;
    }
    float seconds()const{return g.time*tick;}
    static float powerOf(const Actor &a) {
        switch(a.action()) {
        case Gesture::Coil:return .18f+.73f*a.progress();
        case Gesture::Strike:return .99f-.39f*a.progress();
        case Gesture::Land:return .6f*(1-rise(a.progress()*2.1f));
        default:return 0;
        }
    }
    void power(float *lamps) {
        float x=0,z=0,field=0;
        Pulse best{};
        float rank=0;
        auto request=[&](V3 p,float intensity,int hue) {
            if(intensity<.035f)return;
            Vec loc{p.x,p.z};
            float d=dist(eye,loc);
            float priority=intensity/(1+d*.218f);
            if(priority<=rank || d>=24 || !visitorPath(loc,eye,g.bits))return;
            rank=priority;
            best={p,intensity,hue};
        };
        if(!view.menu) {
            if(g.bags.active() && g.time<g.bags.began+108) {
                float t=(g.time-g.bags.began)*tick;
                Vec origin=g.bags.center(world(g.bits).sites[g.bags.site]);
                Vec center=r.breachSurface(origin,g.bits,g.bags.site).centre;
                const float seal=g.bags.seal(g.time);
                const float pulse=.54f*rise(t*4)*(1-rise((t-.29f)*3.7f));
                if(pulse>0)request(floor(center,.19f),pulse,3);
                if(seal>0 && seal<1)request(floor(center,.12f),.78f*seal*(1-seal),2);
            }
            for(int i=firstVisitor;i<firstScav;++i) {
                const auto &a=g.a[i];
                if(!a.named() || a.hp<=0)continue;
                auto kind=a.visitor();
                float intensity=powerOf(a);
                Vec p=a.pos;
                float y=a.jump+1.64f;
                int hue=1;
                if(kind==Visitor::Moth) {
                    if(a.action()==Gesture::Strike || a.action()==Gesture::Land) {
                        x=p.x;z=p.z;
                        field=1;
                    }
                    intensity=std::max(intensity,.103f);
                    p=p+front(a.yaw)*.48f;
                } else if(kind==Visitor::Negative && !(a.look&1) && a.action()==Gesture::Strike) {
                    if(!g.exposureClear(a))continue;
                    p=a.exposureMark();
                    y=.73f;
                } else if(kind==Visitor::Kiln) {
                    V3 lamp;
                    kilnLamp(a,lamp,intensity,hue);
                    request(lamp,intensity,hue);
                    continue;
                } else if(kind==Visitor::Operator || kind==Visitor::Collector)hue=2;
                else if(kind==Visitor::Listener || kind==Visitor::Hart)hue=0;
                request(at(p,elevation(p,g.bits)+y),intensity,hue);
            }
            for(const auto &b:g.bolts)if(b.live(g.time)) {
                const auto p=b.impact?b.end:b.pos(g.time);
                float level=b.impact?1-rise((g.time-b.impact)/22.f):.83f;
                request(at(p,b.impact?b.h:b.height(g.time)),level,b.kind==Halo?1:b.kind==Venin?2:3);
            }
        }
        r.sceneUniforms([&](const auto &inputs){
            glUniform4f(inputs.blackoutField,x,z,threat::blackout*threat::blackout,field);
        });
        if(!rank)return;
        // Borrow the last available lamp. Never replace the Choir or the
        // aperture and never raise the four practical light budget.
        int lamp=8;
        for(int i:{12,8,4})if(lamps[i+3]==0){lamp=i;break;}
        float gain=best.weight*(view.lightning?1.f:.437f);
        lamps[lamp]=best.source.x;lamps[lamp+1]=best.source.y;lamps[lamp+2]=best.source.z;
        lamps[lamp+3]=best.tint==0?-gain:2.f*(best.tint-1)+gain;
    }
    V3 acrossView()const{return {std::cos(view.yaw),0,std::sin(view.yaw)};}
    V3 upView()const{return {-std::sin(view.yaw)*std::sin(view.pitch),
                             std::cos(view.pitch),std::cos(view.yaw)*std::sin(view.pitch)};}
    void sprite(V3 c,V3 x,V3 y,Color dye,float alpha,float mat=62,V3 drift={}) {
        if(alpha<=.002f)return;
        auto vertex=[&](float a,float b){return Vertex{c+x*a+y*b,dye,{a,b,alpha},mat,drift};};
        auto p=vertex(-1,-1),q=vertex(1,-1),e=vertex(1,1),f=vertex(-1,1);
        r.data.insert(r.data.end(),{p,q,e,e,f,p});
    }
    void cinder(V3 p,V3 trail,float size,Color dye,float alpha) {
        V3 side=Sculpt::cross(trail,Sculpt::cross(acrossView(),upView()));
        float length2=side.x*side.x+side.y*side.y+side.z*side.z;
        if(length2<.000005f) {side=acrossView();trail=upView()*size;}
        sprite(p,Sculpt::unit(side)*size,trail,dye,alpha);
    }
    void raylet(V3 a,V3 b,V3 u,V3 v,Color dye,float alpha,float phase,float bend=.4f) {
        V3 drift={.88f*phase,4.67f+phase*.27f,bend};
        auto vertex=[&](V3 p,float advance,float side){return Vertex{p,dye,{advance,side,alpha},61,drift};};
        auto x=vertex(a-u,0,-1),y=vertex(a+u,0,1),z=vertex(b+v,1,1),w=vertex(b-v,1,-1);
        r.data.insert(r.data.end(),{x,y,z,z,w,x});
    }
    void slash(V3 a,V3 b,float width,float tip,Color dye,float alpha,float phase,float bend=.42f) {
        V3 d=b-a,n=Sculpt::cross(d,Sculpt::cross(acrossView(),upView()));
        float nn=n.x*n.x+n.y*n.y+n.z*n.z;
        if(nn<.000001f)n=acrossView();
        else n=n*(1/std::sqrt(nn));
        raylet(a,b,n*width,n*tip,dye,alpha,phase,bend);
    }
    // A thick corona around a separate ivory core. Stable anchors, a more
    // restless middle, and fine leaders that fork only on the near LOD.
    void discharge(V3 a,V3 b,float width,Color dye,float strength,int seed) {
        if(strength<.01f)return;
        bool fine=view.quality && dist({a.x,a.z},eye)<19;
        int count=fine?11:6;
        int salt=seed*43+g.time/(view.lightning?3:7);
        V3 p=a;
        for(int i=1;i<=count;i++) {
            float h=float(i)/count;
            V3 shift{hash(salt+i)-.5f,hash(salt+3*i)-.5f,hash(salt-i)-.5f};
            V3 q=a+(b-a)*h+shift*(4*h*(1-h)*width*3.19f);
            float w=width*(1-.42f*h);
            slash(p,q,w,w,dye,strength*.84f,salt+i,.38f);
            slash(p,q,w*.218f,w*.17f,white,strength*.97f,i,.065f);
            if(fine && i%4==2)slash(q,q+shift*(w*6.17f),w*.62f,.003f,dye,.57f*strength,i);
            p=q;
        }
    }
    // Match the server's sight lines, including a moving door. A segment
    // is emitted only if both ends of the front are on the near side.
    bool fine(Vec p)const{return view.quality && dist(p,eye)<19;}
    static Vec flat(V3 p){return {p.x,p.z};}
    void crest(Vec origin,float radius,Color hue,float weight,float height,
               float start=0,float arc=pi,bool pool=false) {
        if(radius<.037f || weight<.007f)return;
        const bool near=fine(origin);
        int n=std::max(12,int((near?56:29)*arc/pi+radius*(near?4.72f:2.79f)*arc/pi));
        V3 previous{},wing{},top{},lastDrop{};
        float t=seconds(),phase=t*3.41f;
        const float width=std::min(radius*.174f,.18f+.36f*height);
        bool seen=false;
        for(int i=0;i<=n;i++) {
            float theta=start+arc*(2.f*i/n-1);
            V3 radial=at(front(theta),0);
            Vec point=origin+flat(radial)*radius;
            bool open=pool?clear(origin,point,g.bits):visitorPath(origin,point,g.bits);
            if(!open){seen=false;continue;}
            float caustic=.39f*std::sin(19*theta+t*9.57f)+.27f*std::sin(29*theta-phase);
            V3 root=floor(point,.044f);
            V3 out=radial*width;
            V3 frill=up*(height*(.73f+.312f*caustic));
            if(seen) {
                raylet(previous,root,wing,out,hue,weight,phase+i,.381f);
                if(height>.006f) {
                    // An upright lip makes a shock visible even when
                    // the ground is viewed nearly edge on.
                    raylet(previous+lastDrop,root+frill,lastDrop,frill,hue,weight*.84f,phase+i,.748f);
                    if(near && i%5)
                        slash(top,root+frill,.027f,.021f,hue*.57f+white*.42f,weight*.58f,phase,.047f);
                }
                if(near && i%3==1 && height>.08f) {
                    float a=hash(i*401),h=hash(i*17);
                    V3 broken=root+frill*(1.44f+.86f*h)-radial*(.24f*a);
                    cinder(broken,up*(.065f*a+.035f)+radial*.027f,.032f,hue,.773f*weight);
                }
            }
            previous=root;wing=out;lastDrop=frill;top=root+frill;seen=true;
        }
    }
    void aureole(V3 c,V3 a,V3 b,float radius,float width,Color tint,float power,
                 float phase,int n=21,float wobble=.036f) {
        if(power<.005f || radius<=.012f)return;
        V3 prev{},last{};
        for(int i=0;i<=n;i++) {
            float theta=i*(2*pi/n);
            V3 d=a*std::cos(theta)+b*std::sin(theta);
            V3 p=c+d*(radius*(1+wobble*std::sin(theta*7+phase)));
            V3 band=d*width;
            if(i)raylet(prev,p,last,band,tint,power,phase+i,.326f);
            prev=p;last=band;
        }
    }
    void debris(V3 c,float age,float reach,float riseY,Color tint,int seed,int n=26) {
        if(age>=1 || age<0)return;
        Vec root=flat(c);
        int drops=fine(root)?n:(n+1)/2;
        for(int i=0;i<drops;i++) {
            int h=seed+i*41;
            V3 dir=radial(i*2.399963f+hash(h)*.143f);
            float t=clamp(age*(1+hash(h+1)*.738f),0.f,1.f);
            float r=reach*(.31f+.69f*hash(h+9)),launch=riseY*(.26f+hash(h+13)*.74f);
            V3 current=c+dir*(r*t)+up*(launch*t*(1-t));
            V3 tangent=dir*r+up*(launch*(1-2*t));
            if(current.y<=elevation(flat(current),g.bits) || !visitorPath(root,flat(current),g.bits))continue;
            float size=.015f+.035f*hash(h+81);
            cinder(current,tangent*(.031f*(1-t)),size,i%3?tint:pearl,1-rise(t));
        }
    }
    void toll(const Actor &a) {
        const bool near=fine(a.pos);
        const bool wind=a.action()==Gesture::Coil;
        float u=a.progress(),t=seconds();
        float hot=wind?u:1;
        VisitorPose p(14,t);
        p.sample(a);
        auto j=p.bellJoints();
        auto transform=[&](V3 q) {
            V3 v=p.posture(q);
            return at(a.pos,elevation(a.pos,g.bits))+at(right(a.yaw)*-1,0)*v.x+up*v.y+at(front(a.yaw),0)*v.z;
        };
        V3 face=transform(j.clapper.c);
        light(face,.44f,mint*(.109f+.18f*hot));
        if(wind) {
            for(int i=0;i<(near?20:9);i++) {
                float h=cycle(u*1.92f+hash(i*101));
                V3 d=radial(i*2.39996f);
                V3 pin=face+d*((1.7f-.91f*h)*(.44f+.54f*hash(i+34)));
                Vec proj=flat(pin);
                if(!visitorPath(a.pos,proj,g.bits))continue;
                V3 v=floor(proj,.041f+h*h*(face.y-elevation(proj,g.bits)));
                cinder(v,up*(.069f+.137f*h),.024f,i%3?pearl:pink,u*(1-h*h));
            }
            crest(a.pos,1.83f-.772f*u,pink,.263f+.41f*u,.05f+.045f*u);
        }
        if(a.action()==Gesture::Land) {
            // At the last contact tick the host is already in recovery.
            // Hold the rim briefly so a 30 Hz client can see that contact.
            if(a.focusHeight==2*threat::bellPeriod && u<.08f)
                crest(a.pos,threat::ring,{1,.49f,.21f},.65f*(1-rise(13*u)),.121f);
            return;
        }
        if(a.action()!=Gesture::Strike)return;
        const int age=clamp(int(a.focusHeight),0,2*threat::bellPeriod);
        float d=threat::toll(age);
        float h=age?((age-1)%threat::bellPeriod+1)/float(threat::bellPeriod):0;
        Color hue=age<=threat::bellPeriod?Color{1,.19f,.337f}:Color{1,.49f,.21f};
        light(face,1.167f,hue*(.37f*(1-rise(h*2.65f))));
        crest(a.pos,d,hue,1-.35f*h,.225f-.104f*h);
        if(near)crest(a.pos,d-.517f,pearl,.455f*(1-.46f*h),.052f);
        debris(floor(a.pos,.161f),h,3.1f,3.8f,hue,483);
    }
    void howl(const Actor &a) {
        bool near=fine(a.pos);
        const float u=a.progress(),t=seconds();
        auto f=at(front(a.yaw),0),x=at(right(a.yaw),0);
        const Color pulse{.317f,.827f,1};
        VisitorPose vp(11,t);
        vp.sample(a);
        auto j=vp.listenerJoints();
        V3 p=vp.posture(j.neck.at(0,0,.513f));
        V3 horn=at(a.pos,elevation(a.pos,g.bits))+up*p.y+f*p.z-x*p.x;
        if(a.action()==Gesture::Coil) {
            light(horn,.43f+.55f*u,pulse*(.28f+.29f*u));
            for(int i=0;i<3;i++) {
                float s=cycle(u*2.11f+i/3.f);
                aureole(horn+f*(1.12f*(1-s)),x,up,.537f-.38f*s,.056f,pulse,s*u,t*5+i);
            }
            return;
        }
        if(a.action()!=Gesture::Strike)return;
        float distance=threat::song*std::round(u*profile(Visitor::Listener).rush)/profile(Visitor::Listener).rush;
        if(distance<.15f)return;
        const float arc=std::atan(.19f)+std::asin(std::min(.96f,.45f/(distance*1.018f)));
        crest(a.pos,distance,pulse,.731f,.211f,a.yaw,arc);
        // A travelling pressure disk clipped per spoke. The projected
        // horizontal half-angle is the same as the host's damaged wedge.
        int n=near?40:22;
        for(int row=0;row<(near?3:1);row++) {
            float z=distance-.719f*row;
            if(z<0)continue;
            float radius=threat::songWidth(z);
            bool open=false;
            V3 prev{},last{};
            for(int i=0;i<=n;i++) {
                float theta=2*pi*i/n;
                float along=std::cos(theta)*std::min(radius,z*.87f);
                float depth=std::sqrt(std::max(0.f,z*z-along*along));
                Vec atPoint=a.pos+flat(f)*depth+flat(x)*along;
                if(!visitorPath(a.pos,atPoint,g.bits)){open=false;continue;}
                V3 dir=x*std::cos(theta)+up*std::sin(theta);
                V3 v=floor(atPoint,1.51f+.393f*(1-u)+std::min(1.394f,radius)*std::sin(theta)
                            +.084f*std::sin(7*theta+t*19));
                V3 w=dir*(.142f+.037f*row);
                if(open) {
                    raylet(prev,v,last,w,row?pink:pulse,.819f-.237f*row,t*8+i,.861f);
                    if(!row)slash(prev,v,.036f,.036f,mint,.873f,t);
                }
                prev=v;last=w;open=true;
            }
        }
    }
    void develop(const Actor &a) {
        const float t=seconds(),u=a.progress();
        const bool near=fine(a.pos);
        const bool charging=a.action()==Gesture::Coil;
        const bool printing=a.action()==Gesture::Strike;
        const auto forward=front(a.yaw),side=right(a.yaw);
        const Vec mark=a.exposureMark();
        VisitorPose p(19,t);p.sample(a);
        auto j=p.negativeJoints();
        auto joint=[&](V3 q) {
            V3 v=p.posture(q);
            return at(a.pos,elevation(a.pos,g.bits))+up*v.y-at(side,0)*v.x+at(forward,0)*v.z;
        };
        V3 glass=joint(j.lens.at(0,0,.218f));
        if(a.look&1) {
            if(printing)for(float s:{-1.f,1.f}) {
                auto blade=p.sickle(j,s);
                for(int h=0;h<4;h++)
                    slash(joint(blade.at(h*.25f)),joint(blade.at((h+1)*.25f)),
                          .061f,.048f,pink,.837f*std::sin(pi*u),t*8+h);
            }
            return;
        }
        if((!charging && !printing) || !g.exposureClear(a))return;
        V3 centre=floor(mark,.04f);
        const Color latent{1,.088f,.273f}, film{.194f,.971f,.834f};
        if(charging) {
            light(glass,1.32f,latent*(.114f+.391f*u));
            light(centre,.51f+u*.41f,film*(.121f+.142f*u));
            // The same nine blades as the inner flower. A closing shutter
            // marks the outer edge of the area that will be exposed.
            for(int i=0;i<9;i++) {
                float alpha=2*pi*i/9+.62f*u;
                float length=threat::negative*(.76f-.57f*u);
                V3 cursor=radial(alpha)*threat::negative;
                V3 stop=radial(alpha+.31f*(1-u))*length;
                auto far=mark+flat(cursor),mid=mark+flat(stop);
                if(!visitorPath(a.pos,far,g.bits) || !visitorPath(a.pos,mid,g.bits))continue;
                V3 edge=floor(far,.062f),p=floor(mid,.059f);
                raylet(edge,p,radial(alpha+pi*.5f)*.14f,radial(alpha+pi*.42f)*.021f,
                       i%3?latent:film,.69f+.27f*u,i+.73f*t,.063f);
                if(near)slash(p,p+up*(.164f*u),.069f,.009f,film,.656f*u,t);
            }
            crest(mark,threat::negative,latent,.53f+.367f*u,.062f);
            if(u>.64f)slash(glass,centre,.018f,.058f,film,.238f*rise((u-.64f)*2.78f),t);
        } else {
            float width=.57f*(1-rise((u-.14f)*1.51f));
            float heat=1-rise((u-.083f)*1.26f);
            if(width>.001f) {
                slash(glass,centre,width*.47f,width,latent,heat,t,.176f);
                slash(glass,centre,width*.17f,width*.391f,white,heat,t,.043f);
                discharge(glass,centre,.113f,film,heat,941);
            }
            float lift=std::sin(pi*u);
            light(centre+up*.39f,2.071f,latent*(heat*(view.lightning?.59f:.24f)));
            crest(mark,threat::negative,film,.78f*lift,.344f*lift);
            for(int j=0;j<(near?12:6);j++) {
                V3 d=radial(j*2.4f);
                Vec p=mark+flat(d)*(threat::negative*hash(200+j)*lift);
                if(!visitorPath(a.pos,p,g.bits) || !visitorPath(mark,p,g.bits))continue;
                V3 v=floor(p,.16f);
                V3 tip=v+up*((1.34f+hash(91+j)*2.33f)*lift);
                slash(v,tip,.169f,.014f,j%3?latent:film,.841f*lift,t*9+j);
            }
            debris(centre,u,2.64f,5.71f,film,9161);
        }
    }
    void returnSignal(const Actor &a) {
        const float t=seconds(),u=a.progress();
        auto dir=at(front(a.yaw),0),across=at(right(a.yaw),0);
        auto origin=at(a.pos,elevation(a.pos,g.bits));
        auto to=[&](V3 v){return origin-across*v.x+up*v.y+dir*v.z;};
        VisitorPose p(18,t);p.sample(a);
        const auto joints=p.operatorJoints();
        const auto &tv=joints.tv;
        V3 c=to(p.posture(tv.at(0,.021f,.311f)));
        float d=std::max(.46f,p.distance);
        V3 end=floor(a.pos+flat(dir)*d,1.44f);
        bool clear=visitorPath(a.pos,flat(end),g.bits) && !g.smoke(a.pos,flat(end));
        if(a.action()==Gesture::Coil) {
            light(c,.81f,mint*(.08f+.29f*u));
            // Interlaced lines slide out of registration before the
            // returned picture snaps onto the original bearing.
            for(int i=-3;i<=3;i++) {
                float j=hash(i+int(t*19)*73)-.5f;
                V3 axis=across*(.287f+.34f*u*(.71f+j));
                V3 mid=c+up*(.039f*i)+across*(j*.253f*u)+dir*(.07f+.13f*u);
                slash(mid-axis,mid+axis,.019f,.009f,i%2?mint:pink,u*.812f,t+i,.117f);
            }
            return;
        }
        if(a.action()!=Gesture::Strike)return;
        float h=1-rise((u-.087f)*2.83f);
        if(h>.017f && clear) {
            for(int row=-3;row<=3;row++) {
                V3 sweep=up*(.049f*row);
                V3 delta=across*((hash(g.time*93+row)-.5f)*.42f);
                V3 p=c+sweep;
                V3 b=end+sweep*1.22f+delta;
                slash(p,b,.063f,.052f,row%2?mint:pink,.73f*h,t*4+row,.341f);
                if(!row)discharge(p,b,.123f,mint,h,118);
            }
            light(end,.83f,mint*(.519f*h));
        }
        if(u>.24f && u<.842f && p.operatorReach()>.1f) {
            Vec ankle=a.pos+flat(dir)*p.operatorReach();
            if(!visitorPath(a.pos,ankle,g.bits))return;
            V3 hit=floor(ankle,.264f);
            auto receiver=p.operatorReceiver(p.operatorArm(joints.body,-1).end);
            discharge(mounted(a,p,receiver.mouth),hit,.048f,pink,.69f,159);
            debris(hit,(u-.37f)*2.13f,.814f,2.327f,mint,571,15);
        }
    }
#include "kiln-fx.inc"
    V3 mounted(const Actor &a,const VisitorPose &pose,V3 p)const {
        V3 v=pose.posture(p);
        return at(a.pos,elevation(a.pos,g.bits)+a.jump+v.y)+at(front(a.yaw),0)*v.z-at(right(a.yaw),0)*v.x;
    }
    void relay(const Actor &a) {
        VisitorPose pose(profile(Visitor::Hart).folio,seconds());pose.sample(a);
        auto head=pose.hartJoints().face;
        float u=a.progress();
        if(a.action()==Gesture::Land) {
            debris(floor(a.pos,.037f),u*2.57f,2.18f,2.88f,pearl,781);
            return;
        }
        float voltage=pose.wind+pose.attack*.61f;
        const Color blue{.261f,.572f,1};
        V3 tips[2];
        for(int side=0;side<2;side++) {
            const float sign=side?1:-1;
            V3 last=mounted(a,pose,pose.hartRoot(head,sign));
            for(int i=1;i<=5;i+=2) {
                V3 tap=mounted(a,pose,pose.hartTine(head,sign,i));
                float volts=voltage*rise((voltage-.057f*i)*2.2f);
                discharge(last,tap,.045f,blue,volts,side*17+i);
                if(i==5)light(tap,.427f,blue*(.34f*volts));
                last=tap;
            }
            tips[side]=last;
            if(a.action()==Gesture::Strike) {
                V3 trail=last-at(front(a.yaw),0)*std::min(2.3f,8.37f*u);
                if(visitorPath(a.pos,flat(trail),g.bits))
                    slash(last,trail,.084f,.017f,mint,.638f*std::sin(pi*u),seconds()*3+side,.88f);
            }
        }
        if(voltage>.75f)discharge(tips[0],tips[1],.062f,mint,.75f*rise((voltage-.75f)*4),97);
    }
    void punch(const Actor &a) {
        VisitorPose pose(profile(Visitor::Collector).folio,seconds());pose.sample(a);
        auto rack=pose.collectorJoints().trunk;
        V3 stamp=mounted(a,pose,pose.collectorArm(rack,-1).end+V3{0,.01f,.22f});
        V3 lamp=mounted(a,pose,pose.collectorArm(rack,1).end);
        auto x=at(right(a.yaw),0),z=at(front(a.yaw),0);
        float u=a.progress();
        if(a.action()==Gesture::Coil) {
            light(lamp,.77f,mint*(.21f+.34f*u));
            for(int i=0;i<3;++i) {
                float s=cycle(u*1.137f+i/3.f);
                aureole(stamp+z*(.36f*(1-s)),x,up,.219f-.107f*s,.036f,pearl,s*u,i*2+u,13,0);
            }
            return;
        }
        if(a.action()!=Gesture::Strike)return;
        // The punch throws out two showers of punched paper on separate beats.
        light(stamp,.566f,pink*(.38f*pose.attack));
        for(int row=0;row<2;++row) {
            float t=(u-(row?.708f:.284f))*3.19f;
            if(t<=0 || t>=1)continue;
            Color dye=row?pink:mint;
            aureole(stamp+z*(.034f+.34f*t),x,up,.09f+.531f*t,.066f,dye,.89f*(1-t),t*3,6,.017f);
            for(int i=0;i<14;i++) {
                auto drift=radial(i*2.39f)*(.63f+hash(i*23)*.58f);
                auto c=stamp+drift*t+up*(t*(.33f+hash(i+2))-1.41f*t*t);
                float flip=std::cos(i+t*9.54f);
                raylet(c,c+x*.043f+drift*(flip*.034f),up*.044f,up*.039f,i%2?dye:pearl,.78f*(1-t),i,.1f);
            }
        }
    }
    void porterBlows(const Actor &a) {
        namespace beat=threat::porter;
        const Color sulphur{.764f,.956f,.347f},dust{.618f,.441f,.302f};
        if(a.action()==Gesture::Coil) {
            VisitorPose pose(profile(Visitor::Porter).folio,seconds());pose.sample(a);
            auto j=pose.porterJoints();
            for(float sign:{-1.f,1.f}) {
                V3 hook=mounted(a,pose,pose.porterArm(j.load,sign).end);
                float u=a.progress()*(sign>0?1.f:.573f);
                light(hook,.41f,pearl*(.21f*u));
                sprite(hook,acrossView()*.317f,upView()*.051f,pearl,u*.71f);
            }
            return;
        }
        int since=porterAftershock(a);
        if(since>=0) {
            if(since>49)return;
            Vec pt=porterImpact(a,g.bits);
            V3 c=floor(pt,.063f);
            float age=since/49.f;
            float haze=1-rise(age);
            if(since<beat::impactLength+4) {
                float edge=beat::wave(since);
                float force=1-rise((since-9)/11.f);
                crest(pt,edge,pearl*.637f+sulphur*.36f,.683f*force,.181f*force);
                if(view.quality)crest(pt,edge*.753f,dust,.431f*force,.112f*force);
                light(c+up*.214f,1.87f,sulphur*(.506f*force));
            }
            debris(c,age,2.637f,3.51f,pearl,179,52);
            int count=fine(pt)?17:8;
            for(int i=0;i<count;i++) {
                float u=age*(.794f+.477f*hash(i*21));
                V3 dir=radial(i*2.4f+hash(21+i));
                Vec p=pt+flat(dir)*((1.177f+hash(i*19)*1.886f)*rise(1.821f*u));
                if(!visitorPath(pt,p,g.bits))continue;
                auto here=floor(p,.098f+.712f*u*hash(i+93));
                sprite(here,acrossView()*(.229f+.783f*u),upView()*(.247f+.53f*u),
                       dust,.281f*haze,63,{i*5.193f,-u*1.61f,0});
            }
            return;
        }
        if(a.action()!=Gesture::Strike)return;
        const int t=beat::beat(a.focusHeight,a.look&1);
        bool down=t>beat::launch;
        if(down && t<88)return;
        // Sweep short traces through the same wrist samples as collision.
        // Fade out at the reversal so the next arm has a clean silhouette.
        for(float side:{1.f,-1.f}) {
            int at=t-(side>0?0:beat::cross);
            if(!down && (at<5 || at>26 || !(a.look&1)))continue;
            float hot=down?rise((t-88)/10.f):rise((at-4)/6.f)*(1-rise((at-18)/8.f));
            int frames=fine(a.pos)?7:4;
            V3 last{};
            for(int i=0;i<=frames && i<=a.focusHeight;i++) {
                auto old=a;
                old.focusHeight-=i;
                if(down)old.jump=std::min(a.jump+.43f,beat::rise(t-i));
                VisitorPose pose(profile(Visitor::Porter).folio,seconds()-i*tick);
                pose.sample(old);
                auto arm=pose.porterArm(pose.porterJoints().load,side);
                V3 fist=mounted(old,pose,arm.end+V3::unit(arm.end-arm.bend)*.15f);
                if(!visitorPath(a.pos,flat(fist),g.bits))break;
                float f=1-i/float(frames+1);
                if(i) {
                    slash(last,fist,.057f*f,.044f*f,pearl,.637f*hot*f,i,.107f);
                    if(fine(a.pos))slash(last+up*.062f,fist+up*(.064f+.007f*i),
                                         .023f*f,.012f*f,sulphur,.526f*hot*f,i,.31f);
                } else light(fist,.417f,sulphur*(.323f*hot));
                last=fist;
            }
        }
    }
    void sweep(const Actor &a) {
        if(a.action()!=Gesture::Strike)return;
        auto x=at(right(a.yaw),0),z=at(front(a.yaw),0);
        float u=a.progress(),s=rise((u-.13f)*1.71f);
        float force=std::sin(pi*s);
        if(force<.02f)return;
        V3 base=floor(a.pos,1.18f+a.jump),p{},band{};
        bool seen=false;
        for(int i=0;i<=14;i++) {
            float f=i/14.f,angle=clamp(2.71f*s-.84f*(1-f)-1.01f,-1.12f,1.12f);
            V3 n=x*std::sin(angle)+z*std::cos(angle);
            V3 q=base+n*1.637f-up*(angle*.349f);
            V3 w=n*(.184f*f*force);
            if(!visitorPath(a.pos,flat(q),g.bits)){seen=false;continue;}
            if(seen)raylet(p,q,band,w,pearl,.604f*force*f,seconds()*5,.286f);
            p=q;band=w;seen=true;
        }
    }
    void mothArc(const Actor &a) {
        VisitorPose p(16,seconds());
        p.sample(a);
        p.shelter(a,g.bits);
        auto j=p.mothJoints();
        const V3 left=at(right(a.yaw)*-1,0),f=at(front(a.yaw),0);
        auto lift=[&](V3 pos) {
            V3 v=p.posture(pos);
            return at(a.pos,elevation(a.pos,g.bits)+a.jump)+left*v.x+up*v.y+f*v.z;
        };
        auto bulb=lift(j.light);
        const bool close=dist(eye,a.pos)<16 && view.quality;
        float strength=powerOf(a);
        const float wind=a.action()==Gesture::Coil?a.progress():0;
        const bool firing=a.action()==Gesture::Strike;
        const float h=a.progress(),t=seconds();
        const Color plasma{1,.079f,.406f};
        light(bulb,.391f+.46f*strength,plasma*(.153f+.367f*strength));
        light(lift(j.hood.c+j.hood.z*.16f),.247f,mint*.141f);
        for(float sign:{-1.f,1.f})for(bool fore:{true,false}) {
            auto wing=p.panel(j.thorax,sign,fore,j.beat);
            V3 orb=lift(wing.eye());
            int index=(sign>0?2:0)+int(fore);
            float spark=clamp((wind-.089f*index)*2.89f,0.f,1.f);
            if(firing)spark=1-rise((h-.16f)*3.24f);
            light(orb,.586f+.359f*spark,plasma*(.183f+.211f*spark));
            if(spark>.04f) {
                V3 rib=lift(wing.point(.28f,.079f));
                float bright=spark*(view.lightning?.74f:.46f);
                discharge(orb,rib,.081f,plasma,bright,index+2);
                discharge(rib,bulb,.067f,mint,bright,index+11);
            }
            for(int i=0;i<(close?13:5);++i) {
                int seed=index*73+i*147;
                float u=cycle(t*.779f+hash(seed)),s=hash(seed+31);
                V3 origin=lift(wing.point(.257f+.735f*s,-1.f));
                V3 drift=left*(sign*(.24f+.53f*u))+f*(.71f*std::cos(i*4.18f)-.32f-.94f*j.flight);
                V3 flake=origin+drift*u-up*(.79f*u*u);
                float radius=.014f+.019f*s;
                cinder(flake,drift*(-.044f-.088f*j.flight)+up*.025f,radius,
                        i%3?plasma:pearl,.67f*(1-u)*(.34f+strength));
            }
        }
        if(!firing)return;
        // An electrical afterimage. No extra hit test or homing.
        for(int j=0;j<3;++j) {
            float trail=std::min(2.81f,h*8.f);
            V3 tail=bulb-f*trail+up*(.4f*std::sin(t*17+j*2.18f))+left*(.49f*std::cos(j*4+t*13));
            if(visitorPath(a.pos,{tail.x,tail.z},g.bits))
                slash(bulb,tail,.153f,.012f,j==0?mint:plasma,.51f*(1-h),t*3+j);
        }
    }
    // The tip and the trailing wake use the original parabolic trajectory.
    // Sampling a past tick never draws behind the creature at release.
    void ordnance(const Bolt &b) {
        const int age=g.time-b.impact;
        const Vec loc=b.impact?b.end:b.pos(g.time);
        if(dist(loc,eye)>48)return;
        const bool halo=b.kind==Halo,goo=b.kind==Canker,near=fine(loc);
        const V3 c=at(loc,b.impact?b.h:b.height(g.time));
        const Color dye=halo?electric:goo?pearl:acid;
        const Vec axis=b.end-b.start;
        const float t=seconds();
        const V3 x=axis.len()>.02f?at({-axis.z,axis.x},0)*(1/axis.len()):acrossView();
        if(!b.impact) {
            auto past=[&](float ago){return at(b.pos(g.time-ago),b.height(g.time-ago));};
            float life=std::min(float(g.time-b.fired),halo?10.f:goo?12.f:8.f);
            V3 y=life>.01f?Sculpt::unit(Sculpt::cross(x,c-past(1))):up;
            auto tip=[&](float theta){return x*std::cos(theta)+y*std::sin(theta);};
            light(c,goo?.81f:halo?1.05f:.69f,dye*(halo?.53f:.389f));
            if(halo) {
                // A fast rotating double helix, flickering at the seams.
                // The annular nose stays legible even on a direct shot.
                aureole(c,x,y,.224f,.063f,electric,.931f,t*11,near?26:14,.114f);
                aureole(past(1.28f),x,y,.322f,.043f,pink,.725f,t*13,near?23:12,.127f);
                if(life>.1f)discharge(c,past(life),.129f,pink,.84f,200+b.owner);
                int steps=near?23:12;
                for(float side:{0.f,pi}) {
                    V3 prior=c;
                    for(int j=1;j<=steps;j++) {
                        float a=float(j)/steps;
                        V3 d=tip(side+t*13-life*a*1.181f);
                        V3 p=past(life*a)+d*(.098f+.374f*std::sin(a*pi));
                        float width=.139f-.123f*a;
                        slash(prior,p,width,width*.816f,side?electric:pink,.94f*(1-a*a),t*6+a,.2f);
                        if(near && j%3==1)cinder(p+d*.125f,d*.093f,.031f,mint,1-a);
                        prior=p;
                    }
                }
            } else {
                // Viscous strands sag away from the lob. Venin leaves
                // narrower fins that rotate around the barbed core.
                float roll=t*(goo?5.7f:13.7f);
                int n=near?(goo?21:14):8;
                if(!goo)for(int j=0;j<3;j++) {
                    V3 barb=tip(roll+j*2*pi/3);
                    V3 tail=past(std::min(life,2.1f))+barb*.22f;
                    slash(c,tail,.086f,.02f,acid,.923f,roll+j);
                    slash(tail,past(life),.054f,.011f,mint,.571f,j+t,.67f);
                }
                for(int i=0;i<n;i++) {
                    float alpha=cycle(hash(i+913)+t*1.91f);
                    V3 d=tip(roll+i*2.4f-alpha*4);
                    V3 stem=past(life*alpha);
                    V3 drop=stem+d*((.059f+alpha*hash(i+317))*(goo?.58f:.36f))-up*(alpha*alpha*(goo?.73f:.29f));
                    float radius=(goo?.082f:.046f)*(1-alpha*.73f);
                    V3 stretch=drop-past(life*std::max(0.f,alpha-.084f));
                    cinder(drop,stretch*.54f,radius,dye,.81f*(1-alpha));
                    if(i%3==0)slash(stem,drop,radius*.82f,.009f,dye,.59f*(1-alpha),i+t,.233f);
                }
                slash(c,past(life),goo?.192f:.096f,.021f,dye,.841f,t*3,.731f);
            }
            return;
        }
        if(goo) {
            float fade=1-rise((age-275)/25.f);
            float pulse=cycle(age/15.f);
            V3 surface=floor(loc,.018f);
            // The rim swells just before a burn. The smaller ripple
            // still breaks over the surface on every slick tick.
            float burn=rise((cycle(float(age)/bilePulse)-.72f)/.28f);
            crest(loc,poolRadius,pearl,(.41f+.29f*burn)*fade,.076f+.032f*burn,0,pi,true);
            if(near || age<23)
                crest(loc,poolRadius*(.22f+.78f*pulse),acid,.36f*fade*(1-pulse),.109f,0,pi,true);
            light(surface,.897f+.54f*burn,pearl*((.131f+.24f*burn)*fade));
            for(int i=0;i<(near?15:6);i++) {
                float a=cycle(t*1.14f+hash(377+i));
                Vec p=loc+flat(radial(i*2.4f))*(.35f+1.99f*hash(i*51));
                if(!clear(loc,p,g.bits))continue;
                float scale=.131f+a*.25f;
                sprite(floor(p,.167f+.639f*a),acrossView()*scale,upView()*(scale*1.59f),
                       pearl,fade*.288f*(1-a),63,{float(i),-t*1.254f,0});
            }
        }
        if(age>=32)return;
        float u=age/32.f,heat=1-rise(u),flash=1-rise(u*3.91f);
        light(c,.961f+u*1.69f,dye*(.67f*heat));
        debris(c,u,goo?poolRadius:halo?1.98f:1.29f,goo?6.72f:4.45f,dye,73*b.owner,near?52:25);
        if(goo)return;
        if(flash>.01f) {
            sprite(c,acrossView()*(halo?1.78f:.94f),upView()*.104f,white,flash*(view.lightning?.77f:.24f));
            sprite(c,acrossView()*.149f,upView()*(halo?1.312f:.77f),dye,flash);
        }
        if(halo) {
            aureole(c,x,up,.154f+1.341f*(1-heat),.116f*heat,electric,.79f*heat,t*19,near?31:15,.12f);
            for(int i=0;i<(near?8:4);i++) {
                float angle=i*2.4f;
                V3 p=c+radial(angle)*(.14f+u*1.34f)+up*(std::sin(angle*8)*u*1.62f);
                if(p.y>elevation(flat(p),g.bits) && visitorPath(loc,flat(p),g.bits))
                    discharge(c,p,.073f*heat,i%2?pink:electric,.64f*heat,131+i);
            }
        } else for(int i=0;i<(near?14:7);i++) {
            V3 d=radial(i*2.4f)+up*(2*hash(i+31)-1);
            V3 p=c+d*(.269f+u*1.44f)-up*(1.17f*u*u);
            if(p.y>elevation(flat(p),g.bits) && visitorPath(loc,flat(p),g.bits))
                slash(c+(p-c)*u,p,.041f*heat,.022f,acid,heat,t+i,.75f);
        }
    }
#include "porter-fx.inc"
    void radiance() {
        if(g.bags.active())luggageDebris(true);
        for(const auto &b:g.bolts)if(b.live(g.time))ordnance(b);
        for(int i=firstVisitor;i<firstScav;++i) {
            const auto &a=g.a[i];
            if(a.hp<=0 || !a.named() || dist(a.pos,eye)>44)continue;
            const auto kind=a.visitor();
            if(kind==Visitor::Moth){mothArc(a);continue;}
            if(kind==Visitor::Kiln){furnace(a);continue;}
            if(kind==Visitor::Porter){porterBlows(a);continue;}
            if(a.action()!=Gesture::Coil && a.action()!=Gesture::Strike &&
               !(a.action()==Gesture::Land && (kind==Visitor::Hart || (kind==Visitor::Bell && a.progress()<.08f))))continue;
            if((a.look&1) && kind!=Visitor::Negative){sweep(a);continue;}
            switch(kind) {
            case Visitor::Operator:returnSignal(a);break;
            case Visitor::Listener:howl(a);break;
            case Visitor::Hart:relay(a);break;
            case Visitor::Bell:toll(a);break;
            case Visitor::Collector:punch(a);break;
            case Visitor::Negative:develop(a);break;
            default:break;
            }
        }
    }
