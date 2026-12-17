#include "archive.hpp"
#include "visitor-pose.hpp"
#include "tissue.hpp"
#include "handpiece.hpp"

namespace dc {
namespace {
using namespace tissue;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr Color crimson{.512f,.057f,.135f}, canvas{.356f,.319f,.25f}, patina{.2f,.369f,.326f},
                ochre{.768f,.518f,.295f}, vellum{.856f,.75f,.593f};
float wave(float t) { return .5f-.5f*std::cos(t); }
float loop(float u) { return u-std::floor(u); }
struct Study : VisitorPose {
    Renderer &r;
    Sculpt s;
    bool detail=true;
    Renderer::Luggage *bags=nullptr;
#include "visitor-skin.inc"
    Study(Renderer &out,int subject,int mode,float sec):VisitorPose(subject,sec,mode),r(out),s{out} {
        walk=clip==1;
        constexpr float frequency[]{.717f,.804f,.586f,.593f,0,1.27f,.731f,.842f,.593f,.498f};
        if(id==20 && clip==0)sampleKiln(Actor{});
        phase=t*frequency[id-11];
        investigate=clip==2 ? smooth(wave(2.73f*t)*1.32f):0;
        shift=walk*std::sin(phase*2*pi);
    }
    void pose(const Actor &a,bool near,bool fallen) {
        detail=near;sample(a,fallen);
    }
    void part(Anatomy::Part piece,const Axes &p,V3 size,Color c=canvas) {
        r.anatomy.fit(r.data,piece,detail,p.c,p.x*size.x,p.y*size.y,p.z*size.z,c);
    }
    void bone(V3 a,V3 b,float width,bool muscle=false,V3 pole=Z) {
        r.anatomy.limb(r.data,muscle?Anatomy::Thigh:Anatomy::Tibia,detail,a,b,pole,width,width);
    }
    void wrist(V3 origin,V3 end,float w,float side,float curl) {
        V3 axis=Sculpt::unit(end-origin);
        const V3 palm=end+axis*(.133f*w);
        r.anatomy.limb(r.data,Anatomy::Palm,detail,end,palm,Z,w*.093f,w*.109f);
        for (int i=0;i<4;i++) {
            const float spread=(i-1.5f)*.039f*w;
            V3 base=palm+X*spread;
            V3 joint=base+axis*((.108f-.013f*std::abs(i-1.5f))*w)+X*(spread*.54f)+Z*(.038f*w);
            V3 tip=joint+axis*(.071f*w)-X*(.039f*side*w)+Z*((curl-.4f)*.155f*w);
            s.section(base,joint,.02f*w,.013f*w,1,brass,detail?4:3,2);
            s.section(joint,tip,.019f*w,.004f*w,1,jaw*.82f,detail?4:3,2);
        }
    }
    // Delayed ragged hems follow the ribcage. Cut each panel to a different
    // length and give the loose corner a separate wind phase.
    void rags(const Axes &origin,float x,float z,float length,Color colour,int count=17,bool open=false) {
        for (int j=0;j<count;j++) {
            float a=2*pi*j/count,b=2*pi*(j+1)/count;
            if (open && std::sin((a+b)*.5f)>.06f) continue;
            auto vertex=[&](float h,float u) {
                float q=h+.126f*u*std::cos(t*2.44f-u*2.14f+h*3);
                float flare=1+.16f*u+.065f*std::sin(q*7)*u;
                V3 tip=origin.at(x*flare*std::cos(q),-length*u,z*flare*std::sin(q)-u*u*(walk*.113f+.066f*breath));
                if(!drape.pull || !u)return tip;
                V3 edge=origin.at(x*std::cos(h),0,z*std::sin(h));
                return drape.hang(edge,tip,Sculpt::unit(edge-origin.c));
            };
            V3 n=origin.x*std::cos(a)+origin.z*std::sin(a);
            float u=.772f+.164f*std::sin(j*5.18f)+.037f*std::sin(t*2.84f+a);
            V3 p=vertex(a,u), q=vertex(b,u*.941f);
            const Color c=colour*(.792f+.231f*std::cos(j*3.473f));
            if(!dead) {
                s.strip(vertex(a,0),vertex(b,0),q,p,n,c);
                s.face(p,q,vertex(a*.487f+b*.513f,u+.24f),n,c*.85f);
                if(!(j%3))r.beam(vertex(a,0),p,.014f,oil);
                continue;
            }
            V3 l=vertex(a,0),h=vertex(b,0);
            const int bands=length>.8f?3:1;
            for(int k=1;k<=bands;k++) {
                V3 v=k==bands?p:vertex(a,u*k/bands),w=k==bands?q:vertex(b,u*.941f*k/bands);
                if(drape.pull)n=Sculpt::unit(Sculpt::cross(h-l,v-l));
                s.strip(l,h,w,v,n,c);
                if(!(j%3))r.beam(l,v,.014f,oil);
                l=v;h=w;
            }
            s.face(p,q,vertex(a*.487f+b*.513f,u+.24f),n,c*.85f);
        }
    }
    void legs(const Axes &hips,float stance,float stride,bool shoe,float high,float bend) {
        for (float sign:{-1.f,1.f}) {
            const auto [base,knee,ankle,foot]=walkingLeg(hips,sign,stance,stride,shoe,high,bend);
            const size_t leg=r.data.size();
            bone(base,knee,.81f,false);
            bone(knee,ankle,.76f);
            if (shoe) part(Anatomy::Boot,Axes(foot,sign*.157f),{.147f,.241f,.184f},canvas*.74f);
            else for(int i=-1;i<=1;i++) {
                V3 end=foot+V3{.132f*i,.013f,.25f-.078f*std::abs(i)};
                r.anatomy.limb(r.data,Anatomy::Claw,detail,ankle,end,Y,.782f,.814f);
            }
            limb(leg,sign>0,base,knee,ankle,.13f);
        }
    }
    void ribbon(V3 a,float length,float time,Color c,float width=.037f) {
        V3 p=a,edge=X*width;
        const int steps=detail?10:6;
        for (int i=1;i<=steps;i++) {
            const float u=float(i)/steps, x=time-u*6.42f;
            V3 q=a+V3{.19f*std::sin(x)*u,-length*u,.081f*u*std::sin(x*2.06f)-.17f*u*walk};
            V3 next=(X*std::cos(x)+Z*std::sin(x))*width;
            s.strip(p-edge,p+edge,q+next,q-next,{std::sin(x),.082f,std::cos(x)},c*(i%3?.77f:1));
            p=q;edge=next;
        }
    }
#include "visitor-models.inc"
    void listener() {
        const auto joints=listenerJoints();
        const auto &hips=joints.hips,&spine=joints.spine,&neck=joints.neck;
        const float aim=joints.aim;
        legs(hips,.207f,.776f,false,.174f,1);
        part(Anatomy::Coat,spine,{.46f,.731f,.314f},{.278f,.333f,.223f});
        rags(Axes(spine.at(0,.51f,-.036f),0,-.086f,.101f),.418f,.284f,.613f,{.291f,.299f,.178f});
        // Third point of support. The far-reaching hand holds through the
        // short leg's recovery before it plants for the next limp.
        const auto [root,elbow,palm]=listenerReach(spine);
        const size_t prop=r.data.size();
        s.section(root,elbow,.182f,.109f,1,green*.61f,7);
        bone(elbow,palm,.91f);
        for (int j=-1;j<=1;j++)
            s.section(palm,palm+V3{j*.096f,-.143f,.115f},.028f,.008f,1,jaw,detail?5:3,2);
        limb(prop,2,root,elbow,palm,.148f);
        const size_t handle=r.data.size();
        V3 shoulder=spine.at(.338f,.602f,0), hand=spine.at(.114f,.363f,.39f);
        V3 arm=spine.at(.45f,.19f,.311f);
        s.section(shoulder,arm,.156f,.089f,1,green*.72f,7);
        bone(arm,hand,.67f);
        part(Anatomy::Luggage,Axes(hand,-.19f,.074f,.296f),{.14f,.238f,.109f},patina);
        for (int j=-2;j<=2;j++) {
            float y=.08f+.018f*std::sin(t*6+j);
            s.section(hand+V3{.037f*j,0,.084f},hand+V3{.037f*j,y,.084f},.009f,.006f,1,mint,4,0,1);
        }
        limb(handle,3,shoulder,arm,hand,.155f);
        brace(neck.at(0,0,.166f),spine.at(-.126f,.31f,0),.344f);
        vessel<5>(s,spine.at(.02f,.593f,0),neck.at(-.127f,-.2f,-.202f),neck.at(.09f,.13f,-.28f),neck.c,
               .183f,.16f,crimson,detail?6:4);
        for (int j=-1;j<=1;j++) {
            float sign=float(j), w=j?.119f:.287f;
            V3 end=neck.at(sign*.367f,j?.214f+.132f*sign:.012f,j?-.161f:.319f);
            V3 direction=j?Sculpt::unit(neck.x*sign+neck.y*.572f-neck.z*.46f):neck.z;
            // Side horns have a 12 cm radius. Keep the deep lip on the
            // main eye and the plain flared shell on either side.
            r.anatomy.limb(r.data,Anatomy::Bell,detail && !j,end,neck.c,direction+neck.y,w,w,patina);
            disk(s,end-direction*.014f,j?neck.z*w:neck.x*w,neck.y*w,direction,voidInk,j?9:14);
            if (!j) {
                eye(s,end,neck.x,neck.y,direction,.163f,.089f,{-.58f*aim,-.219f},
                    std::max(act,eyeOpen(t,0,1,2.1f)),pink,crimson,true);
                if (act>.02f)
                    for(int n=0;n<9;n++) {
                        auto p=[&](int k){float a=2*pi*k/9;return end+direction*(.072f+.165f*act)+
                            (neck.x*std::cos(a)+neck.y*std::sin(a))*(.171f+.156f*act);};
                        r.beam(p(n),p(n+1),.013f,pink,1);
                    }
            }
        }
        ribbon(hips.at(.234f,.036f,.107f),.371f,3*t,pink);
    }

    // A four-beat walk. Hind hooves arrive under the rump before the
    // forelegs leave the ground. The shoulder blades slide over the ribs.
    void hart() {
        const auto [body,face,dip]=hartJoints();
        V3 poll=face.c;
        V3 rump=body.at(0,.092f,-.563f),chest=body.at(0,.051f,.515f);
        bone(rump,chest,1.72f,true,Y);
        for (int i=0;i<9;i++) {
            float z=i*.144f-.57f, size=.262f+.115f*std::sin((i+1)*.31f);
            V3 origin=body.at(0,.16f,z);
            s.section(origin,origin+body.y*(.156f+.06f*std::sin(i*2.43f)),.071f,.019f,.7f,jaw,detail?4:3,2);
            for (float sign:{-1.f,1.f}) {
                float w=size*sign*(1+.057f*breath);
                // Keep every rib and its breathing phase at distance.
                V3 b=body.at(w*1.36f,.23f,z-.063f),c=body.at(w*1.15f,-size,z-.058f);
                V3 d=body.at(.037f*sign,-size*.946f,z+.078f);
                vessel<4>(s,origin,b,c,d,.041f,.022f,jaw,detail?6:5);
            }
        }
        vessel<4>(s,body.at(0,-.22f,-.47f),body.at(0,-.3f,.11f),body.at(0,-.456f,.365f),
               chest,.08f,.138f,crimson,detail?7:4);
        for (float fore:{-1.f,1.f}) for (float sign:{-1.f,1.f}) {
            const auto [socket,knee,fetlock,ankle,hoof]=hartLeg(body,sign,fore);
            const size_t leg=r.data.size();
            bone(socket,knee,1.02f,true);
            bone(knee,fetlock,.936f);
            bone(fetlock,ankle,.706f);
            for (float split:{-1.f,1.f})
                s.section(ankle,hoof+X*(split*.04f),.046f,.064f,1.26f,oil,detail?5:4,3);
            limb(leg,(fore>0?2:0)+(sign>0),socket,knee,ankle,.125f);
        }
        rags(Axes(body.at(0,.172f,-.467f),0,-.157f),.394f,.446f,.877f,green*.752f,21);
        vessel<6>(s,chest,body.at(0,.386f,.553f),poll+V3{0,.165f,-.302f},poll,.223f,.094f,crimson,detail?7:5);
        for (int i=0;i<6;i++) {
            float u=i/6.f;
            V3 a=chest*(1-u)+poll*u+Y*(.076f+.134f*std::sin(pi*u));
            s.section(a,a+Y*(.103f-.064f*u)-Z*.074f,.084f-.037f*u,.02f,1,jaw,detail?5:3,2);
        }
        brace(poll,rump,.33f);
        part(Anatomy::Hart,face,{.36f,.423f,.368f});
        for (float sign:{-1.f,1.f}) {
            V3 normal=face.x*(sign*.741f)+face.z*.67f, side=face.x*.67f-face.z*(sign*.741f);
            V3 centre=face.at(.146f*sign,.178f,.091f);
            disk(s,centre,side*.109f,face.y*.112f,normal,voidInk,11);
            eye(s,centre+normal*.012f,side,face.y,normal,.081f,.077f,{-.28f*sign,.52f*investigate},
                eyeOpen(t,sign>0,2,2.86f),mint,brass,true);
            // The crossbars hang behind the skull. Free ends shake after
            // the main beam has stopped, especially when the hart bows.
            const size_t beam=r.data.size();
            V3 root=face.at(sign*.104f,.283f,-.092f),last=root;
            for (int i=1;i<=5;i++) {
                V3 tip=hartBeam(face,sign,i);
                // A broken aerial tapers like a long bone. The very
                // narrow tips don't need a skinned tibia at every joint.
                if(i<3)bone(last,tip,.864f-i*.091f);
                else {
                    const float w=.864f-i*.091f;
                    const V3 dir=Sculpt::unit(tip-last);
                    s.section(last-dir*.018f,tip+dir*.018f,.055f*w,.044f*w,1,jaw*.81f,detail?5:4,3);
                }
                if (i%2) {
                    V3 p=hartTine(face,sign,i);
                    s.section(tip,p,.031f,.004f,1,jaw,detail?5:3);
                    for (int k=0;k<4;k++) {
                        V3 q=tip+(p-tip)*(.23f*k+.24f);
                        r.beam(q-face.x*.132f,q+face.x*.132f,.014f,oil);
                    }
                    ribbon(tip,.291f+.097f*i,2.72f*t+.8f*i+sign,crimson,.023f);
                }
                last=tip;
            }
            vessel<3>(s,last,last-Y*.307f,root+V3{0,-.286f,.066f*breath},root,.008f,.012f,oil,8);
            spur(beam,root);
        }
        ribbon(face.at(.028f,-.398f,.102f),.994f-.578f*act-1.04f*dip,3.876f*t,pink,.022f);
    }

#include "porter-model.inc"
#include "bell-model.inc"
#include "moth-model.inc"
    void collector() {
        const auto joints=collectorJoints();
        const auto &trunk=joints.trunk,&head=joints.head;
        const float click=joints.click;
        legs(trunk,.178f,.869f,true,.141f,1);
        part(Anatomy::Coat,trunk,{.378f,.812f,.265f},crimson*.827f);
        rags(Axes(trunk.at(0,.14f,0),0,-.062f),.339f,.241f,.865f,crimson*.795f,21);
        part(Anatomy::Cap,Axes(head.at(0,.192f,-.038f),-.187f-.51f*investigate,-.407f*investigate,.17f),
             {.231f,.181f,.227f});
        s.section(trunk.at(0,.811f,0),head.at(0,.139f,-.026f),.083f,.096f,1,voidInk,8);
        // A spool of torn tickets occupies the face. A slack section
        // flares away from the eye slit when the punch comes down.
        const int cuts=detail?13:9;
        for (int j=0;j<6;j++) {
            const float phase=j*2.48f+.328f*std::sin(t*2.19f+j*.66f);
            auto point=[&](int i) {
                float u=float(i)/cuts, a=2*pi*u+phase;
                float r=.141f+.026f*std::cos(a*2.176f)+u*u*u*(.069f+.116f*click);
                return head.at(std::sin(a)*r,.139f-.079f*j+.044f*u+.029f*std::cos(a*2),std::cos(a)*r);
            };
            V3 p=point(0);
            for (int k=0;k<cuts;k++) {
                V3 q=point(k+1),n=Sculpt::unit(Sculpt::cross(q-p,head.y));
                s.strip(p,q,q+head.y*.071f,p+head.y*.071f,n,k%3?jaw*.802f:vellum*.666f);
                if(k%3==1)r.beam(p+head.y*.029f,q+head.y*.03f,.014f,crimson);
                p=q;
            }
        }
        brace(head.c,trunk.at(-.158f,.061f,.277f),.198f);
        part(Anatomy::Luggage,Axes(trunk.at(-.158f,.061f,.277f),-.218f,0,.193f),{.146f,.209f,.179f},brass);
        r.beam(trunk.at(.281f,.741f,.169f),trunk.at(-.164f,.121f,.321f),.092f,oil);
        V3 light{},punch{};
        for (float sign:{-1.f,1.f}) {
            const auto [shoulder,elbow,hand]=collectorArm(trunk,sign);
            if(sign>0)light=hand;
            else punch=hand;
            const size_t arm=r.data.size();
            s.section(shoulder,elbow,.162f,.121f,1,crimson*.727f,detail?7:5,3);
            s.section(elbow,hand,.129f,.093f,1,crimson*.907f,detail?7:5,3);
            wrist(elbow,hand,.786f,sign,.937f);
            limb(arm,2+(sign>0),shoulder,elbow,hand,sign>0?.31f:.134f);
        }
        const size_t slip=r.data.size();
        Axes ticket(punch+V3{0,.009f,.133f},.21f*shift,.39f+.697f*click,.31f*investigate);
        s.strip(ticket.at(-.078f,0,0),ticket.at(.078f,0,0),ticket.at(.078f,-.247f,0),
                ticket.at(-.078f,-.247f,0),ticket.z,vellum);
        r.beam(ticket.at(0,.059f,-.042f),ticket.at(0,-.059f,.029f),.073f,oil);
        if (click>.513f)
            disk(s,ticket.at(.026f,-.176f,.003f),ticket.x*.019f,ticket.y*.019f,ticket.z,voidInk,7);
        attach(slip,2);
        const size_t cage=r.data.size();
        Axes lantern(light,0,.168f*shift,.13f*std::sin(3.16f*t));
        for (float sign:{-1.f,1.f}) {
            r.beam(light,lantern.at(sign*.12f,-.174f,0),.023f,oil);
            V3 p=lantern.at(0,-.311f+.171f*sign,0);
            s.section(p-lantern.y*.042f,p+lantern.y*.042f,.141f,.126f,1,brass,detail?7:5,3);
            r.beam(lantern.at(sign*.111f,-.167f,0),lantern.at(sign*.111f,-.479f,0),.026f,oil);
        }
        s.section(lantern.at(0,-.154f,0),lantern.at(0,-.45f,0),.084f,.094f,1,mint,detail?8:5,0,1);
        attach(cage,3);
        ribbon(trunk.at(.083f,.076f,.214f),.848f,t*3.71f,vellum);
    }
    // The archive and the turntable use the raid rig at the origin, with
    // no spawn location, terrain adjustment or external attack effects.
    void stationary(const Actor &a,float lift,float attention=1) {
        pose(a,true,false);
        investigate*=attention;
        const auto first=r.data.size();
        draw();
        for(size_t n=first;n<r.data.size();++n) {
            auto &v=r.data[n];
            v.p=posture(v.p)+Y*(a.jump*lift);
            if(twist)v.n=turnLoad(v.n);
        }
    }
};
} // namespace

#ifdef DC_STILLS
void visitorStudy(Renderer &r,const Actor &a,float time,float attention) {
    Study(r,profile(a.visitor()).folio,0,time).stationary(a,1,attention);
}
#endif

void Renderer::horrorStudy(int id,int clip,float elapsed) {
    if (!folio::creature(id) || clip<0 || clip>3 || !std::isfinite(elapsed)) return;
    if (id<=10) {
        manifestation(id,clip,elapsed);
        return;
    }
    const int i=visitorIndex(id);
    if(i<0)return;
    Study model(*this,id,clip==3?0:clip,elapsed);
    if(clip!=3) {model.draw();return;}
    // Replay the same quantised poses at the species' real attack tempo.
    // Only the vertical travel and cable length are reduced to fit the stage.
    const Visitor k=Visitor(i);
    const auto &f=profile(k);
    const int rush=k==Visitor::Porter?threat::porter::finish:f.rush;
    const float duration=f.wind+rush+f.recovery+24;
    float age=std::fmod(std::max(0.f,elapsed),duration*tick)/tick;
    Actor a{};
    a.faction=2;a.look=uint8_t(8|(i<<4));a.focusHeight=8;
    if(k==Visitor::Porter)a.look|=1;
    if(k==Visitor::Kiln)a.focusHeight=0;
    if(age<f.wind)a.animate(Gesture::Coil,age/f.wind);
    else if((age-=f.wind)<rush) {
        const float u=age/rush,h=clamp(u*1.15f,0.f,1.f);
        a.animate(Gesture::Strike,u);
        a.jump=4*h*(1-h)*visitorArc(k,false);
        if(k==Visitor::Porter){a.focusHeight=int8_t(age);a.jump=threat::porter::rise(age);}
    } else if((age-=rush)<f.recovery)a.animate(Gesture::Land,age/f.recovery);
    model.stationary(a,.16f);
}

void VisitorFall::start(Renderer &r,const Actor &a,Vec push,unsigned seed,
                        WorldState bits,float elapsed,FallImpulse hit) {
    if(!a.named() || !std::isfinite(a.pos.x+a.pos.z+a.yaw+a.jump+a.speed+elapsed) ||
       a.jump<0 || a.jump>3 || a.speed<0 || a.speed>=30)return;
    animal=a;seconds=elapsed;
    size_t first=r.data.size();
    Study model(r,profile(a.visitor()).folio,0,elapsed);
    model.pose(a,false,true);
    model.shelter(a,bits);
    model.draw();
    r.data.resize(first);
    auto transform=[&](Point &p) {
        const auto q=model.posture({p.x,p.y,p.z});
        p={q.x,q.y,q.z};
    };
    for(auto &link:model.rig.links) {
        transform(link.socket);transform(link.bend);transform(link.tip);
    }
    transform(model.rig.head);transform(model.rig.load);
    if(model.rig.carrier.y)transform(model.rig.carrier);
    bind(model.rig,push,seed,bits,hit);
}
void Renderer::visitor(const Actor &a,float t,Vec camera,const VisitorFall *body,WorldState bits,Luggage *bags,float detailRange) {
    if(!a.named())return;
    const auto k=a.visitor();
    const auto &f=profile(k);
    const float range=dist(camera,a.pos);
    size_t first=data.size();
    Study model(*this,f.folio,0,t);
    model.bags=bags;
    model.pose(a,range<detailRange,body);
    model.shelter(a,bits);
    if(body)model.weight(*body,bits);
    model.draw();
    if(body) {
        if(bags && k==Visitor::Porter)for(auto &range:*bags) {
            if(range[1]>first)for(auto &i:range)i-=first;
            else range={};
        }
        model.fall(first,*body,bits);
        return;
    }
    const Vec lateral=right(a.yaw)*-1,facing=front(a.yaw);
    V3 base{a.pos.x,a.jump,a.pos.z};
    auto rotate=[&](V3 p) {
        return V3{lateral.x*p.x+facing.x*p.z,p.y,lateral.z*p.x+facing.z*p.z};
    };
    // Walking and most rest poses are already solved in joint space.
    // Avoid evaluating the posture spline and the pack twist per vertex.
    const bool upright=k==Visitor::Kiln ||
        (!model.run && !model.attack && !model.wind && !model.settle &&
         !model.twist && !model.buried && model.air<=.001f);
    if(upright) {
        for(size_t i=first;i<data.size();++i) {
            auto &v=data[i];
            v.p=base+rotate(v.p);
            v.n=rotate(v.n);
        }
    } else {
        for(size_t i=first;i<data.size();++i) {
            auto &v=data[i];
            v.p=base+rotate(model.posture(v.p));
            v.n=rotate(model.twist?model.turnLoad(v.n):v.n);
        }
    }
    if(!a.jump && range<22 && !a.emerging()) {
        // A lashing cord or a swept fist can extend outside the foot
        // patch. Always sample the ground during a committed attack.
        if(a.action()==Gesture::Strike || !terrain::levelPatch(a.pos,bits,3.5f)) {
            const float baseY=elevation(a.pos,bits);
            for(size_t i=first;i<data.size();++i) {
                auto &p=data[i].p;
                if(p.y>=.39f)continue;
                float rise=elevation({p.x,p.z},bits)-baseY;
                p.y+=clamp(rise,-.17f,.17f)*(1-smooth(p.y/.39f));
            }
        }
    }
}
} // namespace dc
