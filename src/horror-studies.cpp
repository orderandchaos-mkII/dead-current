#include "archive.hpp"
#include "tissue.hpp"

namespace dc {
namespace {
using namespace tissue;
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr Color crimson{.512f,.057f,.135f}, canvas{.356f,.319f,.25f}, patina{.2f,.369f,.326f},
                ochre{.768f,.518f,.295f}, vellum{.856f,.75f,.593f};
float wave(float t) { return .5f-.5f*std::cos(t); }
float loop(float u) { return u-std::floor(u); }
float dot(V3 a,V3 b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
V3 hinge(V3 a,V3 b,V3 pole,float l,float r) {
    V3 x=b-a;
    float d=std::sqrt(std::max(1.e-8f,dot(x,x)));
    x=x*(1/d);
    float t=clamp((d*d+l*l-r*r)/(2*d),-l,l);
    return a+x*t+Sculpt::unit(pole-x*dot(pole,x))*std::sqrt(std::max(0.f,l*l-t*t));
}
struct Axes {
    V3 c,x=X,y=Y,z=Z;
    V3 at(float u,float v,float w) const {return c+x*u+y*v+z*w;}
    Axes(V3 p,float yaw=0,float pitch=0,float roll=0):c(p) {
        V3 horizontal{std::cos(yaw),0,-std::sin(yaw)};
        z={std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
        V3 vertical=Sculpt::cross(z,horizontal);
        x=horizontal*std::cos(roll)+vertical*std::sin(roll);
        y=vertical*std::cos(roll)-horizontal*std::sin(roll);
    }
};

struct Study {
    Renderer &r;
    Sculpt s;
    int id,clip;
    float t,walk,phase,investigate,act,breath,shift;
    Study(Renderer &out,int subject,int mode,float sec):r(out),s{out},id(subject),clip(mode),t(sec) {
        walk=clip==1;
        constexpr float frequency[]{.717f,.804f,.586f,.593f,0,1.27f,.731f};
        phase=t*frequency[id-11];
        investigate=clip==2 ? smooth(wave(2.73f*t)*1.32f):0;
        float cycle=loop(t*.397f);
        act=clip==3 ? smooth((cycle-.089f)/.179f)*(1-smooth((cycle-.39f)/.39f)):0;
        breath=std::sin(t*2.21f+.28f*std::sin(t*4.86f));
        shift=walk*std::sin(phase*2*pi);
    }
    void part(Anatomy::Part piece,const Axes &p,V3 size,Color c=canvas) {
        r.anatomy.fit(r.data,piece,true,p.c,p.x*size.x,p.y*size.y,p.z*size.z,c);
    }
    void bone(V3 a,V3 b,float width,bool muscle=false,V3 pole=Z) {
        r.anatomy.limb(r.data,muscle?Anatomy::Thigh:Anatomy::Tibia,true,a,b,pole,width,width);
    }
    void wrist(V3 origin,V3 end,float w,float side,float curl) {
        V3 axis=Sculpt::unit(end-origin);
        const V3 palm=end+axis*(.133f*w);
        r.anatomy.limb(r.data,Anatomy::Palm,true,end,palm,Z,w*.093f,w*.109f);
        for (int i=0;i<4;i++) {
            const float spread=(i-1.5f)*.039f*w;
            V3 base=palm+X*spread;
            V3 joint=base+axis*((.108f-.013f*std::abs(i-1.5f))*w)+X*(spread*.54f)+Z*(.038f*w);
            V3 tip=joint+axis*(.071f*w)-X*(.039f*side*w)+Z*((curl-.4f)*.155f*w);
            s.section(base,joint,.02f*w,.013f*w,1,brass,5,3);
            s.section(joint,tip,.019f*w,.004f*w,1,jaw*.82f,5,2);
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
                return origin.at(x*flare*std::cos(q),-length*u,z*flare*std::sin(q)-u*u*(walk*.113f+.066f*breath));
            };
            V3 n=origin.x*std::cos(a)+origin.z*std::sin(a);
            float u=.772f+.164f*std::sin(j*5.18f)+.037f*std::sin(t*2.84f+a);
            V3 p=vertex(a,u), q=vertex(b,u*.941f);
            const Color c=colour*(.792f+.231f*std::cos(j*3.473f));
            s.strip(vertex(a,0),vertex(b,0),q,p,n,c);
            s.face(p,q,vertex(a*.487f+b*.513f,u+.24f),n,c*.85f);
            if (!(j%3)) r.beam(vertex(a,0),p,.014f,oil);
        }
    }
    V3 step(float side,float span,float distance,float height,float offset=0) const {
        float u=loop(phase+(side<0?.5f:0)+offset);
        const float swing=clamp((u-.624f)/.376f,0.f,1.f);
        float lift=std::sin(pi*swing);
        return {side*span,height*walk*lift*lift,distance*(.312f-u+smooth(swing))*walk};
    }
    void legs(const Axes &hips,float stance,float stride,bool shoe,float high,float bend) {
        for (float sign:{-1.f,1.f}) {
            V3 base=hips.at(sign*.144f,0,0);
            V3 foot=step(sign,stance,stride,high);
            V3 ankle=foot+Y*(shoe?.134f:.209f);
            V3 knee=hinge(base,ankle,{sign*.417f,0,bend},.524f,.493f);
            bone(base,knee,.81f,false);
            bone(knee,ankle,.76f);
            if (shoe) part(Anatomy::Boot,Axes(foot,sign*.157f),{.147f,.241f,.184f},canvas*.74f);
            else for(int i=-1;i<=1;i++) {
                V3 end=foot+V3{.132f*i,.013f,.25f-.078f*std::abs(i)};
                r.anatomy.limb(r.data,Anatomy::Claw,true,ankle,end,Y,.782f,.814f);
            }
        }
    }
    void ribbon(V3 a,float length,float time,Color c,float width=.037f) {
        V3 p=a,edge=X*width;
        for (int i=1;i<=12;i++) {
            const float u=i/12.f, x=time-u*6.42f;
            V3 q=a+V3{.19f*std::sin(x)*u,-length*u,.081f*u*std::sin(x*2.06f)-.17f*u*walk};
            V3 next=(X*std::cos(x)+Z*std::sin(x))*width;
            s.strip(p-edge,p+edge,q+next,q-next,{std::sin(x),.082f,std::cos(x)},c*(i%3?.77f:1));
            p=q;edge=next;
        }
    }
    void listener() {
        float body=1.054f+.047f*walk*std::sin(phase*4*pi)+.026f*breath-.136f*investigate;
        Axes hips({-.068f+.103f*shift,body,0},.104f*shift);
        legs(hips,.207f,.776f,false,.174f,1);
        Axes spine(hips.c,.114f*shift,-.334f-.206f*act-.087f*investigate,.214f+.113f*shift);
        part(Anatomy::Coat,spine,{.46f,.731f,.314f},{.278f,.333f,.223f});
        rags(Axes(spine.at(0,.51f,-.036f),0,-.086f,.101f),.418f,.284f,.613f,{.291f,.299f,.178f});
        // Third point of support. The far-reaching hand holds through the
        // short leg's recovery before it plants for the next limp.
        V3 root=spine.at(-.338f,.626f,0);
        V3 palm=step(-1,.699f,.789f,.209f,.168f)+V3{0,.154f,.322f};
        V3 elbow=hinge(root,palm,{-1,0,-.67f},.794f,.873f);
        s.section(root,elbow,.182f,.109f,1,green*.61f,7);
        bone(elbow,palm,.91f);
        for (int j=-1;j<=1;j++)
            s.section(palm,palm+V3{j*.096f,-.143f,.115f},.028f,.008f,1,jaw,5,3);
        V3 shoulder=spine.at(.338f,.602f,0), hand=spine.at(.114f,.363f,.39f);
        V3 arm=spine.at(.45f,.19f,.311f);
        s.section(shoulder,arm,.156f,.089f,1,green*.72f,7);
        bone(arm,hand,.67f);
        part(Anatomy::Luggage,Axes(hand,-.19f,.074f,.296f),{.14f,.238f,.109f},patina);
        for (int j=-2;j<=2;j++) {
            float y=.08f+.018f*std::sin(t*6+j);
            s.section(hand+V3{.037f*j,0,.084f},hand+V3{.037f*j,y,.084f},.009f,.006f,1,mint,4,0,1);
        }
        float aim=.578f*std::sin(1.96f*t)*(.29f+.71f*investigate)*(1-act);
        Axes neck(spine.at(.104f,.83f,.147f)+Z*(.159f*act),aim,-.169f-.29f*investigate+.391f*act,-.27f*investigate);
        vessel(s,spine.at(.02f,.593f,0),neck.at(-.127f,-.2f,-.202f),neck.at(.09f,.13f,-.28f),neck.c,
               .183f,.16f,crimson,7);
        for (int j=-1;j<=1;j++) {
            float sign=float(j), w=j?.119f:.287f;
            V3 end=neck.at(sign*.367f,j?.214f+.132f*sign:.012f,j?-.161f:.319f);
            V3 direction=j?Sculpt::unit(neck.x*sign+neck.y*.572f-neck.z*.46f):neck.z;
            r.anatomy.limb(r.data,Anatomy::Bell,true,end,neck.c,direction+neck.y,w,w,patina);
            disk(s,end-direction*.014f,j?neck.z*w:neck.x*w,neck.y*w,direction,voidInk,14);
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
        const float dip=clip==0?.27f+.082f*breath:0;
        Axes body({.068f*shift,1.634f+.035f*breath+.058f*walk*std::sin(phase*4*pi),0},
                  -.061f*shift,-.167f*act+.019f*breath,.066f*shift);
        V3 rump=body.at(0,.092f,-.563f),chest=body.at(0,.051f,.515f);
        bone(rump,chest,1.72f,true,Y);
        for (int i=0;i<9;i++) {
            float z=i*.144f-.57f, size=.262f+.115f*std::sin((i+1)*.31f);
            V3 origin=body.at(0,.16f,z);
            s.section(origin,origin+body.y*(.156f+.06f*std::sin(i*2.43f)),.071f,.019f,.7f,jaw,5);
            for (float sign:{-1.f,1.f}) {
                float w=size*sign*(1+.057f*breath);
                vessel(s,origin,body.at(w*1.36f,.23f,z-.063f),body.at(w*1.15f,-size,z-.058f),
                        body.at(.037f*sign,-size*.946f,z+.078f),.041f,.022f,jaw,7);
            }
        }
        vessel(s,body.at(0,-.22f,-.47f),body.at(0,-.3f,.11f),body.at(0,-.456f,.365f),
               chest,.08f,.138f,crimson,9);
        for (float fore:{-1.f,1.f}) for (float sign:{-1.f,1.f}) {
            V3 hoof=step(sign,.237f,1.149f,.216f,fore>0?-.234f:0)+Z*(.591f*fore);
            V3 socket=body.at(sign*.21f,.085f,fore*.523f);
            V3 ankle=hoof+V3{0,.153f,-.047f};
            V3 fetlock=ankle+Sculpt::unit(socket-ankle+Z*(fore*.44f))*.345f;
            V3 knee=hinge(socket,fetlock,{.14f*sign,0,-fore},.634f,.661f);
            bone(socket,knee,1.02f,true);
            bone(knee,fetlock,.936f);
            bone(fetlock,ankle,.706f);
            for (float split:{-1.f,1.f})
                s.section(ankle,hoof+X*(split*.04f),.046f,.064f,1.26f,oil,6,3);
        }
        rags(Axes(body.at(0,.172f,-.467f),0,-.157f),.394f,.446f,.877f,green*.752f,21);
        V3 poll=chest+V3{.123f*shift+.273f*investigate,.471f+.053f*breath-
                             (.754f*act+dip*2.26f)+.12f*investigate,.481f+.163f*act};
        vessel(s,chest,body.at(0,.386f,.553f),poll+V3{0,.165f,-.302f},poll,.223f,.094f,crimson,10);
        for (int i=0;i<6;i++) {
            float u=i/6.f;
            V3 a=chest*(1-u)+poll*u+Y*(.076f+.134f*std::sin(pi*u));
            s.section(a,a+Y*(.103f-.064f*u)-Z*.074f,.084f-.037f*u,.02f,1,jaw,6,3);
        }
        float pitch=.227f-dip*1.41f+.037f*breath-.717f*act+.12f*investigate;
        Axes face(poll,.103f*std::sin(t*2.73f)+investigate*.68f,pitch,.35f*investigate-.11f*shift);
        part(Anatomy::Hart,face,{.36f,.423f,.368f});
        for (float sign:{-1.f,1.f}) {
            V3 normal=face.x*(sign*.741f)+face.z*.67f, side=face.x*.67f-face.z*(sign*.741f);
            V3 centre=face.at(.146f*sign,.178f,.091f);
            disk(s,centre,side*.109f,face.y*.112f,normal,voidInk,11);
            eye(s,centre+normal*.012f,side,face.y,normal,.081f,.077f,{-.28f*sign,.52f*investigate},
                eyeOpen(t,sign>0,2,2.86f),mint,brass,true);
            // The crossbars hang behind the skull. Free ends shake after
            // the main beam has stopped, especially when the hart bows.
            V3 root=face.at(sign*.104f,.283f,-.092f),last=root;
            for (int i=1;i<=5;i++) {
                V3 tip=face.at(sign*(.085f+i*.181f),.305f+.044f*i+.012f*i*i,
                               -.198f-.048f*i+.012f*i*std::sin(3.66f*t-i*.329f));
                bone(last,tip,.864f-i*.091f);
                if (i%2) {
                    V3 p=tip+face.y*(.258f+.082f*std::sin(i*4.8f))-face.z*.08f;
                    s.section(tip,p,.031f,.004f,1,jaw,6);
                    for (int k=0;k<4;k++) {
                        V3 q=tip+(p-tip)*(.23f*k+.24f);
                        r.beam(q-face.x*.132f,q+face.x*.132f,.014f,oil);
                    }
                    ribbon(tip,.291f+.097f*i,2.72f*t+.8f*i+sign,crimson,.023f);
                }
                last=tip;
            }
            vessel(s,last,last-Y*.307f,root+V3{0,-.286f,.066f*breath},root,.007f,.012f,oil,11);
        }
        ribbon(face.at(.028f,-.398f,.102f),.994f-.578f*act-1.04f*dip,3.876f*t,pink,.022f);
    }

    void porter() {
        float stepDown=walk*wave(4*pi*phase+.316f);
        Axes load({.139f*shift,1.077f-.119f*stepDown+.017f*breath-.128f*act,0},
                  .222f*shift-.183f*investigate,-.115f-.326f*act,.116f*shift-.091f*investigate);
        legs(load,.181f,.694f,true,.093f,-1);
        V3 back=load.at(0,.61f,-.082f);
        s.section(load.c,back,.371f,.478f,.884f,oil,10,3);
        rags(Axes(load.at(0,.533f,-.119f),0,-.099f),.581f,.414f,.688f,canvas*.815f);
        // Loose bags lag behind the one carrying the weight.
        part(Anatomy::Luggage,Axes(load.at(0,.492f,-.315f),pi,.241f,.173f*shift),
             {.532f,.758f,.681f},patina*.732f);
        float swing=std::sin(t*3.15f-.422f)*(.123f+.155f*walk);
        part(Anatomy::Luggage,Axes(load.at(0,.015f,.386f),-.147f,.071f,swing),
             {.551f,.331f,.456f},coat*.793f);
        for (float sign:{-1.f,1.f}) {
            V3 root=load.at(sign*.473f,.393f,-.042f);
            V3 hand=load.at(sign*(.768f-.485f*investigate),-.38f+.371f*investigate, .19f-.23f*shift*sign+
                            .341f*investigate);
            if (sign<0) hand=hand+V3{.212f,.648f,.742f}*act;
            V3 elbow=hinge(root,hand,{sign,0,-.44f},.53f,.517f);
            bone(root,elbow,.738f);
            bone(elbow,hand,.65f);
            wrist(elbow,hand,1.106f,sign,1-.644f*act);
            part(Anatomy::Luggage,Axes(load.at(sign*.387f,.524f,.181f),sign*.632f,.234f,-sign*.432f+swing*.46f),
                 {.266f,.658f,.583f},sign<0?canvas:patina*.774f);
            V3 a=load.at(sign*.119f,.931f,.399f),b=load.at(sign*.069f,.163f,.494f);
            vessel(s,a,load.at(sign*.18f,.76f,.496f),load.at(sign*.237f,.416f,.618f),b,.031f,.024f,ochre,10);
        }
        Axes hood(load.at(0,.574f,.389f),.26f*investigate,-.071f-.515f*investigate+.211f*act,.16f*shift);
        disk(s,hood.c,hood.x*.202f,hood.y*.429f,hood.z,voidInk,13);
        for(int i=0;i<8;i++) {
            float x=(i%2?-.059f:.047f)+.027f*std::sin(i*5.3f);
            float h=.056f+.014f*std::sin(i*2.62f);
            V3 p=hood.at(x,.28f-.072f*i,.09f);
            eye(s,p,hood.x,hood.y,hood.z,h,h*.482f,{shift,-investigate},
                eyeOpen(t,i,8,4.49f),mint,green*.811f,true);
        }
        part(Anatomy::Luggage,Axes(load.at(.198f,.934f,.003f),.314f,.13f,-.341f+swing*.366f),
             {.342f,.317f,.631f},brass*.747f);
        V3 roll=load.at(-.193f,.996f,-.154f);
        s.section(roll-load.x*.33f,roll+load.x*.33f,.173f,.173f,1,canvas,12,3);
        for(float sign:{-1.f,1.f}) {
            V3 strip=roll+load.x*(sign*.167f);
            s.section(strip-load.x*.032f,strip+load.x*.032f,.178f,.178f,1,oil,12);
        }
        ribbon(load.at(.14f,-.015f,.703f),.268f,3*t,mint);
    }

    void bell() {
        float oscillation=std::sin(t*3.24f);
        float cant=.172f+.17f*shift+investigate*.41f*oscillation;
        float impact=act*std::sin(8.9f*t);
        V3 suspension{.118f*shift,2.758f+.049f*breath+.073f*walk*std::sin(phase*4*pi),0};
        Axes frame(suspension,.196f*shift,0,cant*.341f);
        Axes shell(suspension,.167f*shift,-.379f-.263f*investigate-.354f*act,cant+.26f*impact);
        shell.c=shell.at(0,-.884f,0);
        part(Anatomy::Bell,shell,{.67f,.884f,.67f});
        rags(Axes(frame.at(0,.054f,-.237f),0,.413f,cant*.432f),.697f,.497f,1.813f,coat*.642f,21,true);
        for (float sign:{-1.f,1.f}) {
            V3 hip=frame.at(sign*.316f,-.594f,-.39f);
            bone(suspension,hip,1.42f,true);
            V3 foot=step(sign,.713f,1.138f,.257f)+V3{0,.167f,sign*.153f};
            V3 knee=hinge(hip,foot,{sign*.779f,0,-1},1.142f,1.097f);
            bone(hip,knee,1.151f);
            bone(knee,foot,1.16f);
            V3 band=knee+(foot-knee)*.34f;
            s.section(band,band+(foot-knee)*.078f,.093f,.083f,1,crimson,8,3);
            ribbon(band,.352f,3*t+sign,crimson,.042f);
            for (int digit=-1;digit<2;digit++) {
                auto v=foot+V3{digit*.157f,-.151f,.347f-.106f*std::abs(digit)};
                r.anatomy.limb(r.data,Anatomy::Claw,true,foot,v,Y,1.168f,1.146f);
            }
        }
        // A second, shorter pendulum falls against the inside rim. The
        // heavy lip leads it on the backswing and the little chains lag both.
        float swing=.127f*std::sin(3.24f*t-.41f)+.419f*act*std::sin(8.9f*t-.76f);
        Axes clapper(shell.at(swing,-.021f+.216f*swing*swing,.136f),-.479f*swing,0,-.342f*swing);
        r.beam(suspension,clapper.c,.129f,oil);
        part(Anatomy::Skull,clapper,{.164f,.199f,.169f});
        Axes chin(clapper.at(0,-.115f,-.014f),0,-.447f*act-.211f*breath);
        part(Anatomy::Jaw,chin,{.142f,.124f,.136f});
        for(float sign:{-1.f,1.f})
            eye(s,clapper.at(sign*.072f,.047f,.112f),clapper.x,clapper.y,clapper.z,.049f,.026f,
                {-swing,-.551f},eyeOpen(t,sign>0,2,5.61f),mint,oil,true);
        for (int i=0;i<13;i++) {
            float a=i*2*pi/13,b=(i+1)*2*pi/13;
            V3 p=shell.at(.618f*std::cos(a),0,.618f*std::sin(a));
            V3 q=shell.at(.618f*std::cos(b),0,.618f*std::sin(b));
            V3 drop={swing*.195f+.07f*std::sin(t*3.33f+i),-.236f-.155f*std::sin(i*2.169f),0};
            vessel(s,p,p+drop,q+drop,q,.011f,.009f,brass,8);
            V3 end=p+drop*1.327f;
            r.beam(p,end,.015f,oil);
            s.section(end-Y*.061f,end+Y*.058f,.017f,.043f,1,pink,5,3,1);
        }
        for (int i=0;i<18;i++) {
            auto loopPoint=[&](int j){
                float a=j*pi/9;
                return suspension+V3{.126f*std::cos(a),.159f+.166f*std::sin(a),0};
            };
            r.beam(loopPoint(i),loopPoint(i+1),.056f,brass);
        }
        V3 pull=frame.at(-.324f,-.072f,0);
        vessel(s,pull,pull+V3{-1,-.67f,-.54f},V3{-.451f+swing,.315f,.861f},
               {-.264f,.038f,.58f},.025f,.021f,crimson,28);
    }

    void wing(const Axes &chest,float sign,bool high,float flutter) {
        const float swing=high?flutter:.59f*flutter-.173f;
        V3 root=chest.at(.143f*sign,high?.337f:.112f,-.143f);
        V3 span=chest.x*(sign*std::cos(swing))+chest.z*std::sin(swing);
        V3 front=chest.z*std::cos(swing)-chest.x*(sign*std::sin(swing));
        const float rise=high?1.f:-1.f;
        auto point=[&](float u,float v) {
            float twist=.115f*u*std::sin(5.43f*t-.7f*v+sign*.382f)+(high?.14f:-.16f)*u*u;
            float y=rise*(.11f+.664f*u+v*(.351f+.46f*u));
            return root+span*(u*(high?1.304f:1.216f)-.214f*v*v*u)+chest.y*y
                  +front*(twist+v*v*u*.129f-.113f*std::sin(u*pi));
        };
        // Chitin along the leading edge, translucent-looking intercostal
        // panels and a sawtooth trailing edge. All seams share the same arc.
        for(int j=0;j<14;j++) {
            float u=j/14.f, v=(j+1)/14.f;
            float end=.644f+.323f*std::sin((u+.15f)*2.27f);
            for(int k=-3;k<3;k++) {
                float a=k/3.f,b=(k+1)/3.f;
                Color c=(k==2 || k==-3 ? oil:coat)*(.669f+.167f*std::sin(.81f*j)+.153f*k);
                if(k==2 && j>9 && j%2) c=ochre;
                float next=.644f+.323f*std::sin((v+.15f)*2.27f);
                s.strip(point(u,a*end),point(v,a*next),point(v,b*next),point(u,b*end),
                        front,c);
            }
            V3 p=point(u,-end),q=point(v,-end);
            s.face(p,q,point((u+v)*.5f,-end-.256f-.214f*std::cos(5.77f*j)),front,j&1?oil:coat*.596f);
            r.beam(point(u,end),point(v,end),.046f,j>10 && j%2 ? ochre:oil);
            r.beam(point(u,end),p,.013f,j%3?oil:crimson);
        }
        V3 eyelet=point(.623f,.09f)+front*.19f;
        const V3 w=span*.214f, h=chest.y*.179f;
        disk(s,eyelet,w*1.32f,h*1.35f,front,voidInk,16);
        disk(s,eyelet+front*.014f,w,h,front,pink,16,1);
        for (int j=-2;j<=2;j++) {
            float a=.371f*j;
            V3 p=eyelet+front*.035f+w*a;
            float k=std::sqrt(1-a*a)*(1-.55f*act);
            r.beam(p-h*k,p+h*k,.036f,oil);
        }
        ribbon(point(.954f,-.66f),high?.213f:.478f,4.66f*t+rise,crimson,.016f);
    }
    void moth() {
        float beat=phase*2*pi;
        float lift=walk*(.308f-.161f*std::sin(beat-.839f));
        Axes thorax({.093f*shift,1.512f+lift+.032f*breath,0},.128f*shift,
                    -.119f-.317f*investigate+.169f*act,.081f*std::sin(t*1.836f));
        rags(thorax,.383f,.306f,1.265f,canvas*.745f,23);
        s.section(thorax.at(0,-.123f,0),thorax.at(0,.666f,-.011f),.273f,.311f,.763f,oil,10,3);
        V3 bulb=thorax.at(0,.291f,.364f+act*.27f);
        for (float sign:{-1.f,1.f}) {
            float flutter=-.215f+.051f*breath+.184f*investigate+.32f*act;
            wing(thorax,sign,true,flutter+walk*.793f*std::cos(beat+sign*.062f));
            wing(thorax,sign,false,flutter+walk*.827f*std::cos(beat-.841f+sign*.085f));
            V3 foot={sign*.188f,.014f+.88f*lift,-.135f*walk};
            V3 knee=thorax.at(sign*.239f,-.748f,-.184f);
            bone(thorax.at(sign*.136f,0,0),knee,.807f);
            bone(knee,foot,.612f);
            for(int i=-1;i<=1;i++) r.beam(foot,foot+V3{.132f*i,0,.166f},.023f,brass);
            for(int low=0;low<2;low++) {
                V3 root=thorax.at(sign*.221f,.489f-.263f*low,0);
                V3 hand=low?thorax.at(sign*.058f,-.168f,.379f):bulb+thorax.x*(.091f*sign);
                V3 elbow=hinge(root,hand,{sign,-.665f,0},.413f,.386f);
                bone(root,elbow,.631f,true);
                bone(elbow,hand,.635f);
                wrist(elbow,hand,.569f,sign,1);
            }
            ribbon(thorax.at(sign*.187f,0,.199f),1.105f,4.16f*t+sign,crimson,.025f);
        }
        float power=.097f+.018f*breath+.122f*act;
        s.section(bulb-Y*power,bulb,power*.33f,power,1,pink,9,1,1);
        s.section(bulb,bulb+Y*power,power,power*.231f,1,act>.69f?jaw:pink,9,2,1);
        Axes hood(thorax.at(0,.697f,.036f),investigate*.627f,-.162f*investigate,.241f*investigate);
        part(Anatomy::Bell,Axes(hood.c,.627f*investigate,pi*.5f),{.303f,.281f,.324f});
        disk(s,hood.c,hood.x*.259f,hood.y*.302f,hood.z,voidInk,12);
        rags(hood,.311f,.213f,.395f,vellum*.813f,16,true);
        V3 lamp=hood.at(0,0,.167f);
        s.section(lamp-hood.y*.136f,lamp+hood.y*.168f,.082f,.068f,1,mint,7,3,1);
        for (float sign:{-1.f,1.f}) {
            V3 base=hood.at(sign*.06f,.247f,-.06f),end=hood.at(.708f*sign,.634f+.126f*breath,.142f);
            vessel(s,base,hood.at(sign*.134f,.751f,.112f),end+Y*.222f,end,.015f,.012f,oil,13);
            s.section(end,end-Y*.082f,.018f,.031f,1,act>.5f?pink:ochre,6,3);
        }
    }

    void collector() {
        float click=act*act;
        Axes trunk({.082f*shift,1.036f+.048f*walk*std::sin(phase*4*pi)+.029f*breath-.092f*investigate,0},
                   -.192f*shift+.216f*act,-.091f-.298f*investigate-.17f*click,-.132f+.087f*shift);
        legs(trunk,.178f,.869f,true,.141f,1);
        part(Anatomy::Coat,trunk,{.378f,.812f,.265f},crimson*.827f);
        rags(Axes(trunk.at(0,.14f,0),0,-.062f),.339f,.241f,.865f,crimson*.795f,21);
        Axes head(trunk.at(0,1.008f,.058f),-.194f-.51f*investigate+.081f*shift,
                  -.061f-.491f*investigate-.18f*click,.17f+.047f*breath);
        part(Anatomy::Cap,Axes(head.at(0,.192f,-.038f),-.187f-.51f*investigate,-.407f*investigate,.17f),
             {.231f,.181f,.227f});
        s.section(trunk.at(0,.811f,0),head.at(0,.139f,-.026f),.083f,.096f,1,voidInk,8);
        // A spool of torn tickets occupies the face. A slack section
        // flares away from the eye slit when the punch comes down.
        for (int j=0;j<6;j++) {
            auto point=[&](int i,float h) {
                float u=i/16.f, a=2*pi*u+j*2.48f+.328f*std::sin(t*2.19f+j*.66f);
                float r=.141f+.026f*std::cos(a*2.176f)+u*u*u*(.069f+.116f*click);
                return head.at(std::sin(a)*r,.139f-.079f*j+.044f*u+h+.029f*std::cos(a*2),std::cos(a)*r);
            };
            for (int k=0;k<16;k++) {
                V3 p=point(k,0),q=point(k+1,0),n=Sculpt::unit(Sculpt::cross(q-p,head.y));
                s.strip(p,q,point(k+1,.071f),point(k,.071f),n,k%3?jaw*.802f:vellum*.666f);
                if(k%3==1) r.beam(point(k,.029f),point(k+1,.03f),.014f,crimson);
            }
        }
        part(Anatomy::Luggage,Axes(trunk.at(-.158f,.061f,.277f),-.218f,0,.193f),{.146f,.209f,.179f},brass);
        r.beam(trunk.at(.281f,.741f,.169f),trunk.at(-.164f,.121f,.321f),.092f,oil);
        V3 light=trunk.at(.523f,-.054f+.428f*investigate,.279f-.222f*shift+.147f*investigate);
        V3 punch=trunk.at(-.479f+.288f*investigate,.293f+.319f*investigate-.13f*click,
                          .462f+.213f*shift+.321f*act);
        for (float sign:{-1.f,1.f}) {
            V3 shoulder=trunk.at(sign*.308f,.686f,0);
            V3 hand=sign>0?light:punch;
            V3 elbow=hinge(shoulder,hand,{sign,-.8f,-.271f},.433f,.472f);
            s.section(shoulder,elbow,.162f,.121f,1,crimson*.727f,8,3);
            s.section(elbow,hand,.129f,.093f,1,crimson*.907f,8,3);
            wrist(elbow,hand,.786f,sign,.937f);
        }
        Axes ticket(punch+V3{0,.009f,.133f},.21f*shift,.39f+.697f*click,.31f*investigate);
        s.strip(ticket.at(-.078f,0,0),ticket.at(.078f,0,0),ticket.at(.078f,-.247f,0),
                ticket.at(-.078f,-.247f,0),ticket.z,vellum);
        r.beam(ticket.at(0,.059f,-.042f),ticket.at(0,-.059f,.029f),.073f,oil);
        if (click>.513f)
            disk(s,ticket.at(.026f,-.176f,.003f),ticket.x*.019f,ticket.y*.019f,ticket.z,voidInk,7);
        Axes lantern(light,0,.168f*shift,.13f*std::sin(3.16f*t));
        for (float sign:{-1.f,1.f}) {
            r.beam(light,lantern.at(sign*.12f,-.174f,0),.023f,oil);
            V3 p=lantern.at(0,-.311f+.171f*sign,0);
            s.section(p-lantern.y*.042f,p+lantern.y*.042f,.141f,.126f,1,brass,8,3);
            r.beam(lantern.at(sign*.111f,-.167f,0),lantern.at(sign*.111f,-.479f,0),.026f,oil);
        }
        s.section(lantern.at(0,-.154f,0),lantern.at(0,-.45f,0),.084f,.094f,1,mint,9,3,1);
        ribbon(trunk.at(.083f,.076f,.214f),.848f,t*3.71f,vellum);
    }
};
} // namespace

void Renderer::horrorStudy(int id,int clip,float elapsed) {
    if (!folio::creature(id) || clip<0 || clip>3 || !std::isfinite(elapsed)) return;
    if (id<=10) {
        manifestation(id,clip,elapsed);
        return;
    }
    Study model(*this,id,clip,elapsed);
    switch (id) {
        case 11:model.listener();break;
        case 12:model.hart();break;
        case 13:model.porter();break;
        case 14:model.bell();break;
        case 16:model.moth();break;
        case 17:model.collector();break;
    }
}
} // namespace dc
