#include "undertide-fx.hpp"
#include "choir-art.hpp"
#include "horror-contact.hpp"
namespace dc {
using namespace tissue;
namespace {
// A single tip keeps tiny claws and spines sharp from every angle.
// Their roots sit inside the adjoining finger, socket or vane.
void spike(Sculpt &s,V3 base,V3 tip,V3 across,float width,Color col) {
    V3 edge=Sculpt::unit(Sculpt::cross(tip-base,across))*width;
    V3 side=across*width;
    auto facet=[&](V3 a,V3 b) {
        V3 n=Sculpt::unit(Sculpt::cross(b-a,tip-base-a));
        s.face(base+a,base+b,tip,n,col*(.91f+.21f*n.y-.09f*n.x));
    };
    facet(side,edge);
    facet(edge,side*(-1));
    facet(side*(-1),edge*(-1));
    facet(edge*(-1),side);
}

void singer(Renderer &r,const Room &room,int ticks,bool near,Haunting::Gaze sight,
            const Choir *live=nullptr,int now=0,WorldState bits={}) {
    using C=Choir;
    if(ticks<0)return;
    // Archive and location studies use the very same body and facial rig.
    Choir archive{};
    archive.stage=ticks<84?C::Rising:C::Hunt;
    archive.health=C::strength;
    archive.pos=Haunting::choir(room);
    archive.solo=int8_t(Haunting::voice(ticks));
    archive.callAt=ticks-ticks%38;
    if(!live)now=ticks;
    const auto &c=live?*live:archive;
    ChoirPose pose(c,now,bits);
    if(!live) {
        pose.floor=0;
        pose.drop=4.76f*(1-smooth(std::min(ticks/65.f,(600-ticks)/96.f)));
        pose.sleep=1-smooth((ticks-69)/37.f);
        if(ticks>=420) {pose.sleep=1;pose.sing=pose.intake=0;}
    }
    auto &body=pose.body;
    const size_t first=r.data.size();
    Sculpt s{r};
    const float t=ticks/60.f, aim=sight.yaw(), locked=sight.attention/255.f;
    const float sway=pose.sway+.108f*aim-.12f*body.slash;
    auto at=[&](float x,float y,float z) {
        float spine=smooth((y-.32f)/2.64f);
        float swing=(aim*.34f+pose.step*.14f+.26f*body.draw-.37f*body.slash)*spine;
        return V3{x*std::cos(swing)+z*std::sin(swing)+sway*spine, pose.trunkY(y),
                  z*std::cos(swing)-x*std::sin(swing)+pose.trunkZ(y)};
    };
    // Tattered, double-breasted storm coat. The rocking belt is shared by
    // the hanging hem, the heavy upper garment and the tape recorder.
    V3 belt = at(0, 1.98f, 0), collar = at(0, 3.09f, 0);
    s.section(belt, at(0, 2.83f, 0), .452f, .672f, .72f, coat, 10, 3);
    s.section(at(0, 2.75f, 0), collar, .661f, .408f, .73f, coat * .73f, 10, 2);
    s.section(at(0, 2.92f, 0), at(0, 3.27f, 0), .385f, .53f, .68f, oil, 9, 2);
    s.section(at(0, 3.19f, 0), at(0, 3.25f, 0), .546f, .556f, .7f, coat, 9);
    s.section(at(0, 1.83f, 0), at(0, 2.02f, 0), .509f, .49f, .78f, brass * .52f, 10, 3);
    for (int i = 0; i < 16; ++i) {
        float a = 2 * pi * i / 16, b = a + 2 * pi / 16;
        auto hem = [&](float u) {
            float wave = .064f * std::sin(t * 3 + u * 7)+.102f*pose.stride;
            return at((.59f + wave) * std::cos(u), .57f + .17f * std::sin(5 * u + t * .48f),
                      (.43f + wave + .32f*pose.stride) * std::sin(u)-.27f*pose.stride);
        };
        auto waist = [&](float u) { return at(.48f * std::cos(u), 1.95f, .34f * std::sin(u)); };
        V3 l = hem(a), q = hem(b), w = waist(a);
        V3 normal{std::cos(a), .1f, std::sin(a)};
        Color tone = coat * (i % 2 ? .93f : .56f);
        s.strip(l, w, waist(b), q, normal, tone);
        s.face(l, (l + q) * .5f + V3{0, -.09f - .14f * (i % 3), 0}, q, normal, tone);
        if (near)
            r.beam(l + normal * .011f, w + normal * .011f, .011f, i == 3 ? pink : oil);
    }
    for (float side : {-1.f, 1.f}) {
        auto p = [&](float x, float y, float z) { return at(x * side, y, z); };
        // The shins move under the coat. Each foot takes its weight before
        // the other lifts, with a longer trailing step in the committed rush.
        const float step=pose.step*side, flight=std::max(0.f,side*pose.heel)*pose.stride;
        const float stride=.65f+.41f*body.reach;
        const auto &cross=pose.bound;
        const float tuck=cross.fold*(.46f+.17f*side)+cross.rail*.14f;
        V3 foot=p(.258f+.157f*body.bend,.038f+.30f*flight+tuck,
                  step*stride-.20f*body.draw*side-.38f*cross.drive+.43f*cross.stretch);
        V3 knee=p(.251f+.14f*body.bend,.97f+.16f*flight+.33f*tuck,
                  .161f+step*.369f+.269f*body.bend+.56f*tuck);
        s.section(foot+V3{0,.052f,0},knee,.076f,.114f,1,voidInk,5,2);
        s.section(knee,p(.213f,1.893f,.0f),.119f,.168f,1,coat*.46f,5,1);
        s.section(foot+V3{0,0,.087f},foot+V3{0,.13f,.032f},.128f,.092f,1.94f,oil,7,3);
        s.section(foot+V3{0,.11f,0},foot+V3{0,.234f,0},.108f,.095f,1,brass*.49f,6);
        const float cast=body.cast, swipe=body.slash*(side>0?1:.55f);
        const float conduct=clamp(.105f+.214f*locked+.124f*std::sin(t*2.49f+.86f*side)+
                             .281f*pose.sing-.152f*step+.21f*body.bow,0.f,.66f)*(1-pose.sleep);
        V3 u=p(.532f,2.822f,0), e=p(.742f+.212f*conduct+.29f*body.draw,
            2.264f+.38f*conduct,.08f+side*sway+.29f*conduct-.38f*body.draw-.104f*step),
            w=p(.837f+.074f*conduct+.43f*body.draw,1.818f+.65f*conduct,
                .121f+.80f*conduct-.34f*step-.39f*body.draw);
        V3 hand=p(.917f+.06f*std::sin(t*1.83f+side)+.58f*body.draw,
            1.196f+1.011f*conduct+.138f*body.draw,.202f+1.28f*conduct-.412f*step-.46f*body.draw);
        auto moveTo=[&](float f,V3 elbow,V3 wrist,V3 fingers) {
            e=e*(1-f)+elbow*f;
            w=w*(1-f)+wrist*f;
            hand=hand*(1-f)+fingers*f;
        };
        // Shoulder, elbow and wrist follow the same contact. Closed hands
        // straddle the target, then open and follow through after release.
        const V3 drop{0,pose.drop,0};
        auto reach=[&](float x,float y,float z){return V3{side*x,y,z}-drop;};
        moveTo(cross.fold,reach(.97f,2.45f,-.18f),reach(1.22f,2.09f,.28f),
               reach(1.34f,1.78f+.34f*cross.rail,.64f+.54f*cross.stretch));
        moveTo(body.reach,reach(.902f,1.969f,1.03f),reach(.772f-.357f*swipe,1.84f,1.648f),
            reach(.67f-.724f*swipe,1.549f,2.182f));
        moveTo(body.clasp,reach(.806f,2.112f,1.081f),reach(.552f,2.16f+.152f*body.draw,1.438f),
            reach(.264f,2.21f+.131f*body.draw,1.611f));
        moveTo(cast,reach(1.021f,2.36f,1.156f),reach(1.137f,2.623f,1.724f),
            reach(1.327f,2.766f,2.132f));
        moveTo(body.bow,p(.68f,2.24f,.491f),p(.43f,2.462f,.681f),p(.127f,2.825f,.781f));
        s.section(e, u, .222f, .218f, 1, coat, 7, 3);
        s.section(w, e, .184f, .19f, 1, coat * .78f, 7, 3);
        for (int k = 0; k < 4; k++) {
            float h = k * .19f;
            s.section(w * (1 - h) + e * h, w * (.86f - h) + e * (h + .14f), .231f, .169f, 1, k ? coat : oil,
                      7);
        }
        s.face(u + V3{.12f * side, .105f, .21f}, p(.09f, 2.24f, .4f), p(.32f, 3.234f, .246f),
               {0, .2f, .98f}, coat * .71f);
        r.beam(p(.45f, 3.22f, .197f), p(.05f, 2.22f, .405f), .036f, oil);
        r.anatomy.limb(r.data,Anatomy::Tibia,near,w,hand,{0,0,1},1.25f,1.39f);
        const auto axis=Sculpt::unit(hand-w);
        V3 palm=hand+axis*.248f;
        r.anatomy.limb(r.data,Anatomy::Palm,near,hand,palm,{0,0,1},.148f,.136f);
        for (int j=0;j<5;++j) {
            const float finger=(j-2)*.066f;
            V3 knuckle=palm+V3{finger,0,0};
            float bend=.53f+.39f*std::sin(t*2.41f+.47f*j+side)-.32f*conduct+.89f*body.clasp-.43f*body.reach;
            V3 joint=knuckle+axis*(.136f+.036f*(2-std::abs(j-2)))+V3{.45f*finger,.06f*bend,.055f*bend};
            V3 tip=joint+V3{-side*(.042f+.125f*body.clasp),-.168f+.106f*conduct+.141f*body.reach,
                             .03f+.125f*bend+.122f*body.reach-.283f*body.clasp};
            // Seat the fingers inside the palm, including the distant
            // hand with no raised tendons over the knuckles.
            V3 root=palm-axis*.045f+V3{finger*.61f,0,0};
            s.section(root,joint,.035f,.028f,1,brass,near?4:3);
            if(near)s.section(joint,tip,.031f,.009f,1,jaw*.71f,4,2);
            else spike(s,joint,tip,{1,0,0},.035f,jaw*.71f);
            if (near) {
                V3 flex=joint+V3{.019f*side,.036f,.035f};
                s.section(root,flex,.014f,.009f,1,{.561f,.174f,.181f},3);
                s.section(flex,tip,.009f,.006f,1,oil,3);
            }
        }
        auto pouch = p(.281f, 1.935f, .341f);
        r.box(pouch.x, pouch.y - .192f, pouch.z, .353f, .351f, .184f, brass * .64f);
        r.box(pouch.x, pouch.y + .037f, pouch.z + .021f, .366f, .108f, .197f, brass);
        if (side > 0) {
            r.box(pouch.x, pouch.y - .11f, pouch.z + .106f, .261f, .131f, .039f, voidInk);
            for (float sign : {-1.f, 1.f})
                disk(s,pouch+V3{sign*.066f,-.049f,.135f},{.023f,0,0},{0,.023f,0},{0,0,1},pink,6,1);
        }
    }
    for (float sign : {-1.f,1.f}) {
        auto p=[&](float x,float y,float z){return at(sign*x,y,z);};
        // Waterlogged lapels and the live leads to the tape machine.
        V3 back=p(.495f,3.201f,.205f), point=p(.132f,2.132f,.474f);
        s.strip(back,p(.251f,3.116f,.44f),point,p(.314f,2.617f,.529f),{0,0,1},oil);
        s.face(back,p(.314f,2.617f,.529f),p(.674f,2.847f,.283f),{0,0,1},coat*.56f);
        r.beam(p(.251f,3.116f,.448f),point,.021f,brass*.53f);
        if (near) {
            vessel<4>(s,back,p(.732f,2.381f,.52f),p(.18f,1.131f,.63f),p(.276f,1.94f,.449f),
                      .022f,.026f,oil,7);
            for (int q=0;q<4;q++) {
                float y=2.23f+q*.14f;
                V3 fastener=p(.125f+.036f*q,y,.467f+.024f*q);
                disk(s,fastener+V3{0,0,.012f},{.029f,0,0},{0,.033f,0},{0,0,1},brass,6);
            }
        }
    }
    // A salvaged pocket recorder hangs from the cross-belt. Reels and
    // keys stay together under the same rocking transform as the chest.
    if(near) {
        auto panel=[&](float x,float y,float z,float w,float h,float d,Color col,float material=0) {
            auto p=at(x,y,z);
            r.box(p.x,p.y,p.z,w,h,d,col,material);
        };
        panel(0,1.946f,.411f,.386f,.126f,.096f,oil);
        panel(-.044f,1.932f,.461f,.204f,.154f,.043f,brass);
        panel(-.044f,1.964f,.489f,.134f,.096f,.029f,voidInk);
        panel(-.03f,2.01f,.511f,.156f,.026f,.021f,brass);
        V3 deck=at(.323f,2.072f,.58f);
        auto tab=[&](float x,float y,float z,float w,float h,float d,Color col,float m=0) {
            r.box(deck.x+x,deck.y+y,deck.z+z,w,h,d,col,m);
        };
        tab(0,-.233f,0,.374f,.489f,.133f,oil);
        tab(0,-.207f,.072f,.328f,.446f,.062f,brass);
        tab(0,-.117f,.105f,.303f,.181f,.038f,voidInk);
        tab(0,-.088f,.131f,.255f,.114f,.021f,{.873f,.057f,.293f},1);
        for(float sign:{-1.f,1.f}) {
            disk(s,deck+V3{sign*.076f,-.032f,.147f},{.034f,0,0},{0,.036f,0},{0,0,1},voidInk,8);
            for(int j=0;j<2;j++)
                disk(s,deck+V3{sign*.136f,-.18f+.386f*j,.121f},{.014f,0,0},{0,.014f,0},{0,0,1},oil,5);
        }
        for(int j=0;j<5;j++) {
            tab(.045f*(j-2),.106f,.105f,.021f,.08f,.009f,oil);
            tab(.058f*(j-2),-.233f,.102f,.046f,.06f,.066f,j==4?pink:steel);
        }
        auto cable=deck+V3{-.17f,-.084f,0};
        vessel<4>(s,cable,cable+V3{-.19f,-.52f,.21f},at(.24f,1.28f,.67f),at(.459f,1.926f,.429f),
                  .018f,.021f,oil,8);
        for(float sign:{-1.f,1.f}) {
            V3 back=at(sign*.215f,2.36f,.47f),tip=at(sign*.809f,3.238f,.139f);
            V3 edge=at(sign*.118f,3.018f,.568f);
            s.strip(at(sign*.144f,2.122f,.515f),back,tip,edge,{0,.23f,1},coat*.71f);
            s.face(tip,at(sign*.452f,3.447f,-.18f),edge,{0,.7f,.3f},oil);
            r.beam(tip,edge,.019f,coat*1.46f);
            for(int j=0;j<5;++j) {
                float u=j*.095f;
                V3 a=edge*(1-u)+tip*u;
                s.face(a,a+V3{sign*.011f,0,.016f},back,{0,0,1},oil);
            }
        }
    }
    // The life of each head travels down its cable with a slight delay.
    // The centre stays level when the player first finds it at the phone.
    s.section(at(0,2.977f,.31f),at(0,3.28f,.102f),.181f,.31f,.55f,{.282f,.111f,.165f},8);
    float leadTime=c.callAt ? float(now-c.callAt) : 600;
    for(int k=-3;k<=3;++k) {
        const float n=std::abs(k), slack=pose.slack(c,k,now);
        const float fade=1-slack;
        const float hint=1-pose.sleep;
        const float ripple=leadTime-std::abs(k-c.solo)*2.15f;
        const float vocal=smooth((ripple+1)/6.f)*(1-smooth((ripple-16)/29.f))*hint*fade;
        const float voice=vocal*(c.solo==k?1.f:.72f);
        const float prep=pose.intake*hint*fade;
        const float tension=smooth(locked+.53f*body.clasp+.71f*body.reach);
        const float directed=clamp(aim-.136f*k*tension,-.69f,.69f);
        const float swing=(.11f+.142f*(1-tension))*std::sin(t*1.84f+.87f*k);
        float swivel=directed*fade+swing*(.27f+.73f*hint)+(.073f+.083f*pose.sleep)*k;
        float greet=pose.meet+body.clasp;
        float fix=smooth((pose.age-std::abs(k)*2.3f)/9.f);
        if(c.stage==C::Waiting)fix=0;
        swivel+=greet*(std::atan2(-pose.cheek(k),1.09f)*(.72f+.28f*fix)-swivel);
        float tilt=clamp(sight.rise(),-.7f,.08f)*(.82f*hint+.11f)-
                   .126f-.11f*prep+.172f*voice-.67f*slack-.27f*body.slump-.341f*body.clasp-.113f*pose.meet*voice;
        tilt+=.053f*std::sin(t*2.73f+1.63f*k)*hint+.067f*pose.recoil;
        const V3 side{std::cos(swivel),0,-std::sin(swivel)};
        const V3 face{std::sin(swivel)*std::cos(tilt),std::sin(tilt),std::cos(swivel)*std::cos(tilt)};
        const V3 crown=Sculpt::unit(Sculpt::cross(face,side));
        const float roll=(k==0?-.038f:(k<0?-1.f:1.f)*(.39f+.07f*n))+
                         .063f*std::sin(t*2.18f+k)+.081f*voice*std::sin(t*13+k)+.296f*k*slack;
        const V3 vertical=crown*std::cos(roll)+side*std::sin(roll);
        const V3 across=side*std::cos(roll)-crown*std::sin(roll);
        const float x=pose.cheek(k)+sway+.034f*std::cos(t*2.21f+k);
        const float y=pose.height(k,slack)-pose.drop+(.028f+.023f*hint)*std::sin(2.83f*t+.86f*k);
        const V3 head=V3{x,y,pose.lead(k,slack)}+face*(.072f*voice-.033f*prep);
        const float radius=k?.167f:.281f;
        const V3 root=at(k*.055f,3.04f,.021f-.036f*n);
        const V3 arch=at(x*.365f,3.67f-.173f*n,-.24f+.088f*std::sin(t*2.74f+k));
        const V3 bend={x*1.074f+.052f*std::sin(t*3.29f-k),y-.38f,.136f*body.bend-.2f-.16f*voice};
        const V3 end=head-face*(radius*.76f);
        vessel<5>(s,root,arch,bend,end,k?.079f:.127f,k?.064f:.093f,oil,near?7:4,voice*.38f);
        if(near) {
            const V3 tendon{.053f*(k<0?-1.f:1.f),0,.039f};
            vessel<3>(s,root+tendon,arch+tendon,bend+tendon,end,.019f,.015f,
                      {.342f,.192f,.373f},6,prep);
            // Cross ribs pick up the mint and pink edge lights.
            auto p=[&](float u) {
                float v=1-u;
                return root*(v*v*v)+arch*(3*v*v*u)+bend*(3*v*u*u)+end*(u*u*u);
            };
            for(int i=0;i<5;i++) {
                float f=.18f+.16f*i,w=(k?.087f:.131f)*(1-.14f*f);
                s.section(p(f),p(f+.018f),w,w*.96f,1.f,i%3?coat*.86f:oil,5);
            }
        }
        float opened=hint*fade*clamp(.05f+.79f*voice+.38f*pose.sing+.33f*body.clasp+
                          .061f*std::sin(11*t+2*k)+.17f*body.reach,0.f,1.f);
        if(c.stage==C::Appeased || c.stage==C::Waiting)opened=0;
        if(c.stage==C::Rising)opened*=.12f;
        choral::Mask{s,head,across,vertical,face,radius,near}.details(
            k,t,clamp((directed-swivel)*1.62f,-1.f,1.f),pose.sleep,opened,voice,slack);
    }
    // Pose in local space, then rotate the complete silhouette including
    // fingers, lapels, cable normals and enamel. No per-part yaw drift.
    const Vec forward=c.forward(),right=c.side();
    auto rotate=[&](V3 p){return V3{right.x*p.x+forward.x*p.z,p.y,right.z*p.x+forward.z*p.z};};
    for(size_t i=first;i<r.data.size();i++) {
        auto &v=r.data[i];
        v.p=rotate(v.p)+V3{c.pos.x,pose.floor,c.pos.z};
        v.n=rotate(v.n);
    }
    if(live)containReach(r.data,first,c.pos,bits,nav::choirBody.lifted(c.crossing.height()),
                         pose.floor-c.crossing.height());
}

// A pressure front like the edge of a buckled record. The bright thread
// is at the damaging radius. The comb of thinner lines trails behind it.
void overtone(Renderer &r,const Game &g,Vec ear) {
    const auto &c=g.choir;
    float radius=c.ring(g.time);
    if(radius<.05f || dist(ear,c.origin)>51.f)return;
    const float opacity=1-smooth((radius-16)/6);
    const int samples=48+int(4*radius);
    V3 last{},low{},echo{};
    bool previous=false;
    for(int j=0;j<=samples;j++) {
        float u=2*pi*j/samples;
        Vec n={std::cos(u),std::sin(u)};
        Vec p=c.origin+n*radius;
        if(!clear(c.origin,p,g.bits)) {previous=false;continue;}
        const float ground=elevation(p,g.bits);
        float height=std::sin(u*17+radius*.281f)*std::sin(u*11-radius*.173f);
        V3 foot={p.x,ground+.084f,p.z};
        V3 crest=foot+V3{0,.79f+.102f*height+.037f*std::sin(7*u),0};
        V3 ghost=crest-V3{n.x*.36f,.21f+.157f*height,n.z*.36f};
        if(previous) {
            if(j%5 || radius<5)r.beam(last,crest,.013f,Color{1.47f,.142f,.439f}*opacity,1);
            r.beam(low,foot,.022f,Color{.66f,.138f,.326f}*opacity,1);
            if(radius>1.4f && j%7<5)
                r.beam(echo,ghost,.011f,Color{.95f,.47f,.55f}*opacity,1);
            if(std::abs(height)>.44f)
                r.beam(crest,crest+V3{-.04f*n.x,.389f*height,-.04f*n.z},.013f,
                       Color{1.56f,.77f,.734f}*opacity,1);
        }
        last=crest;low=foot;echo=ghost;previous=true;
    }
}

void undertide(Renderer &r,Vec centre,float t,float age,bool near,const Haunting &haunt,float water,
               bool study=false,const WorldState *world=nullptr,bool inside=false) {
    using H=Haunting;
    Sculpt s{r};
    const int ticks=int(std::round(age*60));
    if (!study) {
        tide::rift(r,centre,water,haunt.riftTime(ticks),near,world,haunt.retreatAt!=0);
        if (world) tide::warning(r,haunt,ticks,*world);
    }
    if (age<2.34f || (!study && !haunt.present(ticks))) return;
    const size_t shellStart=r.data.size();
    const int elapsed=haunt.phase(ticks);
    const int held=elapsed-H::bite;
    const bool leap=elapsed>=0;
    const auto bound=dc::leap::pose(dc::leap::tide,haunt.crossing);
    const bool feeding=haunt.swallowAt!=0;
    const float meal=feeding ? float(elapsed-haunt.swallowAt) : -1;
    const float gulp=feeding ? std::exp(-.084f*std::abs(meal-41))+
                               std::exp(-.1f*std::abs(meal-73)):0;
    const bool gripping=haunt.captive>=0 || feeding;
    const float step=haunt.gait*(2*pi/65536.f), pace=haunt.pace/255.f;
    const float back=haunt.retreatAt?float(ticks-haunt.retreatAt):-1.f;
    const float brace=smooth((back-8)/39.f), roll=smooth((back-43)/53.f), pull=smooth((back-85)/40.f);
    const float windup=leap ? smooth(elapsed/6.f)*(1-smooth((elapsed-7)/4.f)) : 0;
    const float flight=leap ? haunt.airborne(ticks) : 0;
    const float jump=4*flight*(1-flight);
    const float land=leap ? smooth((elapsed-H::touch)/4.f)*(1-smooth((elapsed-H::touch-4)/12.f)) : 0;
    // First the hands take the landing. The face follows, shuts once and
    // recoils even when the teeth close on air.
    const float contact=leap && !haunt.stopped ? smooth((held+8)/8.f)*(1-smooth(held/14.f)) : 0;
    const float snapShut=leap && !haunt.stopped ? smooth((held+3)/3.f)*(1-smooth(held/9.f)) : 0;
    const float swipe=leap ? smooth((held+17)/11.f)*(1-smooth((held+4)/7.f)) : 0;
    const float recoil=leap && !gripping ? smooth(held/8.f)*(1-smooth((held-10)/25.f)) : 0;
    const float hold=gripping ? smooth(held/float(H::draw))*
                     (feeding?1-smooth((meal-60)/25):1-smooth((held-H::spit+5)/15.f)) : 0;
    const float spit=gripping && !feeding ? smooth((held-H::spit+9)/9.f)*(1-smooth((held-H::spit)/19.f)) : 0;
    const float snap=gripping ? std::exp(-.141f*std::abs(held-H::draw))+
                                    std::exp(-.141f*std::abs(held-H::draw-41)) : 0;
    const float aim=leap ? smooth(elapsed/12.f)*
                    (feeding ? 1-smooth((meal-85)/27) : 1-smooth((held-H::spit-16)/38.f)) : 0;
    const float start=haunt.stance*.0001f;
    const Vec dir=haunt.direction();
    const float planted=start+std::remainder(std::atan2(dir.x,dir.z)-start,2*pi)*aim;
    const float swivel=clamp(std::remainder(haunt.diver.yaw()-planted,2*pi),-.62f,.62f)*(1-aim);
    const float turn=planted+swivel*.82f*(1-brace)+pace*.065f*std::sin(step)+.037f*std::sin(2*t)+.13f*windup-.061f*swipe;
    const float locked=haunt.diver.attention/255.f;
    const float strike=smooth((age-2.84f)/.16f)*(1-smooth((age-3)/.41f));
    const float draw=smooth((age-2.47f)/.63f);
    const float fall=.17f*brace+.53f*roll+.61f*pull;
    if (back>146) return;
    if (leap && world) {
        centre=haunt.shell(ticks);
        water=elevation(centre,*world);
    }
    const float pitch=.096f*std::sin(2*t)-.25f*strike+.26f*bound.drive-.18f*bound.stretch-.149f*bound.follow
                      +clamp(haunt.diver.rise(),-.4f,.2f)*.48f*(1-aim)
                      -.23f*windup+.16f*jump-.23f*brace-.87f*roll-.23f*pull-.12f*land-.19f*contact+.09f*recoil+.125f*hold-.126f*spit-.058f*snap+.216f*gulp;
    const V3 side{std::cos(turn),0,-std::sin(turn)};
    const V3 face{std::sin(turn)*std::cos(pitch),std::sin(pitch),std::cos(turn)*std::cos(pitch)};
    const V3 top=Sculpt::cross(face,side);
    const V3 floor{centre.x,water+haunt.crossing.height(),centre.z};
    const float heave=1.66f*jump-.48f*windup-.49f*land-.66f*contact+.17f*recoil+.106f*hold-.12f*snap
                     -.587f*bound.gather-.47f*bound.land-.162f*bound.follow+.065f*bound.rebound;
    V3 core=floor+V3{0,2.92f-4.6f*(1-draw+fall)-.209f*strike+heave+.087f*std::sin(3.7f*t),0}+
            face*(.21f*strike+.137f*std::sin(2.48f*t)+.32f*contact+.21f*spit-.16f*hold-.24f*recoil)
            +side*(.133f*std::sin(2.62f*t));
    const float lower=1.947f-.12f*contact;
    core=core+V3{std::sin(planted),0,std::cos(planted)}*(.56f*roll-.26f*brace-.38f*pull)
        +side*(.134f*pace*std::sin(step)+.13f*brace*std::sin(back*.157f))
        +tide::up*(.094f*pace*std::sin(2*step));
    if (contact>0) {
        const Vec m=haunt.jaws();
        const V3 lockedMouth{m.x,water+H::jawY,m.z};
        core=core+(lockedMouth-(core+top*(lower-2.92f)+face*1.54f))*contact;
    }
    auto at=[&](float x,float y,float z) {return core+side*x+top*(y-2.92f)+face*z;};
    auto fixed=[&](float x,float y,float z) {
        return floor+V3{std::cos(planted)*x+std::sin(planted)*z,y,
                        std::cos(planted)*z-std::sin(planted)*x};
    };
    r.organ(core,{1.57f,1.426f,1.52f},coat*.72f,0,16);
    for (float hand:{-1.f,1.f}) {
        for (int j:{-1,1}) {
            const bool front=j>0;
            float lead=(hand>0?.071f:0)+(front?0:.24f);
            float grip=smooth((age-2.43f-lead)/.39f);
            float free=smooth((back-(front?78:104)-(hand>0?14:0))/25);
            float dig=std::sin(pi*grip);
            V3 base=at(hand*.98f,3.11f,j*.579f);
            V3 palm=fixed(hand*(1.48f+.21f*grip),.162f-1.24f*(1-grip+free)+1.05f*dig,
                          j*(front?1.99f:1.55f)+.33f*dig);
            float fold=jump*(front ? .91f-.61f*flight : .35f+.51f*flight);
            palm=palm+tide::up*(jump*(front ? 1.62f : 1.29f)+fold*.51f)
                      +face*(jump*(front ? .78f:-.34f)-fold*.36f)+side*(hand*.29f*fold);
            if (front) palm=palm+face*(.21f*swipe-.32f*windup)+side*(hand*.17f*land);
            // Launch on the rear fists, fold the leading hands against
            // the shell and catch on outstretched palms. Jaws stay shut.
            palm=palm+tide::up*(bound.fold*(front?.71f:.46f)+.22f*bound.rail)
                      +face*(front?-.44f*bound.drive+.37f*bound.stretch:.31f*bound.fold)
                      -side*(hand*.22f*bound.rail);
            if (pace>.005f) {
                const float phase=step+(hand>0 ? pi:0)+(front?0:pi);
                palm=palm+(face*(-.69f*std::cos(phase))+tide::up*(.44f*std::max(0.f,std::sin(phase))))*pace;
            }
            if (back>=0) {
                // Reach, hook the rim, bear weight, then release. The rear
                // palms follow after the shell has rotated face first.
                const float plant=clamp((back-(front?14.f:49.f)-(hand>0?15.f:0.f))/25.f,0.f,1.f);
                const float arch=std::sin(pi*plant), hook=std::sin(pi*free);
                const float radius=1.69f-.23f*smooth(plant)-1.13f*free;
                palm=fixed(hand*radius,.166f+.73f*arch+.36f*hook-1.76f*free,
                           j*(front?1.99f:1.55f)+.34f*arch+j*.25f*smooth(plant)-j*1.63f*free);
                if(world) palm.y+=elevation({palm.x,palm.z},*world)-water;
            }
            V3 wrist=palm+fixed(hand*.117f,.532f-.071f*strike,-j*.34f)-floor;
            V3 elbow=(wrist+base)*.5f+side*hand*(.688f+.116f*strike)+top*(.238f-.226f*strike)-face*(.35f*j);
            // Bunched sleeves against a rigid cuff. Exposed tendons lag
            // behind the elbow before the leading palm hits the water.
            const int sides=near?8:6;
            s.section(base,elbow,.58f,.393f,1,coat*.766f,sides,3);
            const V3 axis=elbow-base;
            for (int k=0;k<5;k+=(near?1:2)) {
                const float u=.16f+k*.184f;
                const float length=(near || k==4) ? .109f : .218f;
                s.section(base+axis*u,base+axis*(u+length),.608f-k*.041f,.547f-k*.026f,1,
                          k==4?brass*.92f:k%2?coat*.49f:coat*.929f,sides,3);
            }
            r.anatomy.limb(r.data,Anatomy::Tibia,near,elbow,wrist,face,2.79f,2.39f);
            if (near) vessel<4>(s,elbow,elbow+side*(.37f*hand)-top*.62f,wrist+side*(.21f*hand)+top*.17f,
                                wrist,.086f,.043f,{.592f,.211f,.235f},4);
            r.anatomy.limb(r.data,Anatomy::Palm,near,wrist,palm,face,.284f,.325f);
            const V3 low=face*float(j);
            for (int k=0;k<4;++k) {
                const float finger=k-1.5f;
                V3 joint=palm+fixed(finger*.181f,.173f+.055f*strike,.246f*j)-floor;
                V3 nail=palm+fixed(finger*.241f,-.139f+.283f*dig,j*(.482f-.041f*std::abs(finger)))-floor;
                s.section(palm+side*(.109f*finger),joint,.079f,.064f,1,jaw*.59f,near?4:3,2);
                if(near)r.anatomy.limb(r.data,Anatomy::Claw,false,joint,nail,low,1.39f,1.45f);
                else {
                    V3 hook=joint*.22f+nail*.78f;
                    s.section(joint,hook,.074f,.035f,1,jaw*.77f,4);
                    spike(s,hook,nail,side,.036f,voidInk);
                }
            }
        }
        for (int i=0;i<3;++i) {
            float x=hand*(.776f+.164f*i);
            vessel<4>(s,at(hand*.23f,3.79f,1.04f),at(x,5.035f,-.31f),at(hand*1.71f,4.38f,-1.07f),
                      at(hand*1.38f,2.57f,-.27f),.084f,.076f,i==1?brass*.53f:oil,near?8:5);
        }
        V3 buoy=at(1.842f*hand,2.86f+.227f*std::sin(t*3.47f+hand),-.31f-.25f*strike);
        vessel<4>(s,at(hand*.56f,4.097f,.01f),at(hand*1.74f,4.58f,-.14f),buoy+top*.69f,
                  buoy,.145f,.086f,voidInk,near?6:4);
        r.organ(buoy,{.351f,.42f,.379f},brass,0,8);
        s.section(buoy-top*.045f,buoy+top*.082f,.391f,.392f,1,pink,9,0,1);
        // The ribs plug into the shell at the back.
        if (near) for (int k=0;k<5;k++) {
            float h=2.03f+.377f*k;
            vessel<5>(s,at(0,h,-1.23f),at(hand*1.13f,h-.24f,-1.62f),
                      at(hand*1.58f,h+.254f,-.764f),at(hand*1.275f,h+.07f,.4f),.107f,.047f,
                      k==2?brass:jaw*.61f,5);
        }
    }
    V3 glass=at(0,3,1.522f);
    r.anatomy.fit(r.data,Anatomy::Collar,near,glass,side,top,face);
    disk(s,glass,side*.834f,top*.834f,face,voidInk,near?24:16);
    // One large pupil pulls the seven smaller ones after it.
    const Vec gaze{clamp((swivel*.35f+.16f*std::sin(3*t)*(1-locked))*2,-.96f,.96f),
                  clamp((haunt.diver.rise()-pitch)*2.31f,-.91f,.91f)};
    for (int i=-1;i<7;++i) {
        float a=i*2*pi/7, h=i<0?0:.53f, w=i<0?.328f:.165f;
        V3 socket=glass+side*(std::cos(a)*h)+top*(std::sin(a)*h)+face*.072f;
        float blink=i<0?eyeOpen(t,2,5,4.7f):eyeOpen(t-.179f,i,7,2.13f);
        disk(s,socket-face*.028f,side*w*1.21f,top*w*.884f,face,{.194f,.217f,.169f},near?10:8);
        eye(s,socket,side,top,face,w,w*.656f,gaze-Vec{.174f*std::cos(a)*h,.16f*std::sin(a)*h},
            std::max(strike,blink),mint*(i<0?1.f:.79f),green,near);
    }
    const V3 mouth=at(0,lower,1.54f+.13f*spit);
    if(feeding && !inside && meal<81) {
        // Reconstruct the raider directly at the articulated jaw. This
        // stays attached if a player has already returned to the lobby.
        const float into=smooth(held/float(H::draw));
        const float twitch=1-smooth((meal-32)/29);
        const float swallow=.34f*smooth((meal-23)/23)+1.28f*smooth((meal-47)/32);
        const auto j=haunt.jaws();
        const V3 start{j.x,water+.91f,j.z};
        const V3 hips=start*(1-into)+(mouth+face*(.38f-swallow)+top*(.084f*gulp))*into;
        Actor victim{};
        victim.faction=haunt.mealFaction;
        victim.look=haunt.mealLook;
        victim.fit=haunt.mealFit;
        victim.outfit=haunt.mealOutfit;
        victim.yaw=std::atan2(-dir.x,dir.z);
        victim.pos={hips.x,hips.z};
        victim.jump=hips.y-.91f-.163f*into;
        r.human(victim,t,centre+Vec{near?1.f:29.f,0},into,{},twitch);
    }
    const float gape=.49f+.061f*std::sin(5.56f*t)+.27f*swipe+.19f*hold-.088f*snap+.211f*spit-.16f*snapShut-.18f*gulp;
    disk(s,mouth,side*gape*1.16f,top*gape,face,voidInk*.31f,near?24:16);
    tide::teeth(s,mouth+face*.018f,side*1.08f,top,face*(-1),gape,.21f+.49f*snap+.64f*snapShut,t,0,1.f,false,22);
    if (near) tide::teeth(s,mouth+face*.022f,side*1.08f,top,face*(-1),gape*.686f,.057f+.38f*snap+.61f*snapShut,t,1,.61f,false,19);
    for (int i=-7;i<=7;i++) {
        const float x=i*.107f;
        const float flail=std::sin(t*3.55f+i*1.74f);
        const float a=pi*(i/14.f-.5f);
        const V3 radial=side*std::cos(a)+top*std::sin(a);
        V3 root=mouth+radial*(gape+.12f);
        // Local, curved feelers. They trail in flight and tuck under the
        // chin on impact. None of their controls depends on target range.
        const float curl=hold*.93f;
        const float length=.71f+.19f*std::sin(i*2.278f)+.06f*flail;
        const float fan=.15f*strike+.23f*swipe+.14f*spit;
        const V3 drag=face*(.18f+.13f*flail+fan-.64f*jump-.18f*snapShut)
            +side*(.13f*std::cos(i+t*3)+x*fan)-top*(.59f+.12f*flail-.29f*jump-.34f*contact);
        V3 first=root+radial*(.12f+fan)+face*(.18f+.07f*flail);
        V3 second=root+drag*(.62f*length)+face*.32f+side*(.11f*flail);
        V3 tip=root+drag*length+face*(.1f+.08f*std::sin(4*t+i*.83f))+radial*fan;
        if (curl>0) {
            const V3 across=side*std::cos(a*2+t*1.3f)+top*std::sin(a*2+t*1.3f);
            first=first*(1-curl)+(mouth+across*.85f+face*.36f)*curl;
            second=second*(1-curl)+(mouth+across*.62f+face*.8f)*curl;
            tip=tip*(1-curl)+(mouth+face*(.81f+.13f*flail)+across*.21f)*curl;
        }
        const Color tint=i%3?Color{.734f,.097f,.281f}:pink;
        const float width=.093f+.046f*swipe;
        if(near)vessel<5>(s,root,first,second,tip,width,.014f,tint,7,.207f*flail);
        else vessel<4>(s,root,first,second,tip,width,.014f,tint,4,.207f*flail);
    }
    if(world)containReach(r.data,shellStart,centre,*world,
                         nav::tideBody.lifted(1.66f*jump+haunt.crossing.height()),water);
}
} // namespace

#ifdef DC_STILLS
// The turntable uses the live leap and jaw timeline with no rift, water
// reflection or horizontal travel. Keep this next to the archive adapter.
void undertideStudy(Renderer &r,const Haunting &h,float t,int age) {
    undertide(r,{},t,age*tick,true,h,0,true);
}
#endif
void Renderer::manifestation(int id,int clip,float t) {
    const bool lock=clip>=2;
    Haunting h{};
    if (id==9) {
        const Room stage{{0,0},12,6.84f,6,""};
        int ticks=clip==1 ? int(std::fmod(t,10.f)*60) :
                  clip==3 ? 80+int(std::fmod(t*60,330.f)) : 420+int(std::fmod(t*60,74.f));
        h.voices={int16_t((lock?.71f:.204f)*std::sin(t*1.37f)*10000),int8_t(lock?-34:-14),uint8_t(lock?255:0)};
        singer(*this,stage,ticks,true,h.voices);
    } else {
        h.diver={int16_t((lock?.86f:.19f)*std::sin(t*1.97f)*10000),int8_t(lock?-29:0),uint8_t(lock?255:0)};
        float age=clip==1 ? 2.34f+std::fmod(t,5.66f) : clip==3 ? 3.34f+.49f*std::sin(4*t) : 4.12f;
        undertide(*this,{},t,age,true,h,0,true);
    }
}
void Renderer::horrors(const Game &g, Vec q,bool inside) {
    const auto &room = world(g.bits).rooms[0];
    int ticks = g.time - g.haunt.choirAt;
    if (g.choir.waveAt)overtone(*this,g,q);
    if (g.choir.present() && dist(q,g.choir.pos)<70)
        singer(*this,room,ticks,dist(q,g.choir.pos)<19,g.haunt.voices,&g.choir,g.time,g.bits);
    else if (g.choir.stage==Choir::Quiet && ticks >= 0 && ticks < 600 && dist(q, room) < 32)
        singer(*this, room, ticks, dist(q, room) < 16,g.haunt.voices);
    float age = (g.time - g.haunt.breachAt) / 60.f;
    Vec b = g.haunt.breach;
    if (g.haunt.present(g.time-g.haunt.breachAt) && dist(q,g.haunt.shell(g.time-g.haunt.breachAt))<60)
        undertide(*this,b,g.time/60.f,age,dist(q,g.haunt.shell(g.time-g.haunt.breachAt))<23,
                  g.haunt,elevation(b,g.bits),false,&g.bits,inside);
}
void Renderer::actor(const Actor &a, float t, Vec camera,const WorldState *bits,const ActorRig *rig) {
    if (a.faction == 2) hollow(a, t, camera, nullptr,bits);
    else human(a,t,camera,0,{},1,-1,nullptr,rig,false,false,nullptr,bits);
}
void Renderer::hollow(const Actor &a, float t, Vec camera, const HollowRagdoll *body,const WorldState *bits) {
    using Joint = HollowRagdoll::Point;
    auto vec = [](Joint p) { return V3{p.x,p.y,p.z}; };
    Vec pos = a.view();
    const HollowRagdoll::Gait gait(a,t);
    const auto frame = body ? body->frame() : gait.frame;
    const V3 facing = vec(frame.facing), lateral = vec(frame.side), up = vec(frame.up);
    auto local = [&](float x,float y,float z) { return vec(frame.place({x,y,z})); };
    const float far = dist(camera,pos);
    const int detail = body ? body->lod(dist(camera,a.pos)) : far < 17 ? 2 : far < 28 ? 1 : 0;
    const bool close = detail == 2, middle = detail >= 1;
    const bool full=close && !(body && body->asleep());
    const int kind = (a.look >> 4) & 3;
    constexpr Color hides[] = {{.446f,.159f,.196f}, {.284f,.311f,.169f}, {.367f,.152f,.358f}, {.519f,.356f,.286f}};
    constexpr Color signals[] = {pink, {.747f,1.f,.124f}, {1.f,.284f,.863f}, {.986f,.93f,.624f}};
    const Color skin = hides[kind];
    const Color signal = signals[kind]*(body ? .34f : 1.f);
    const float glow = body ? 0.f : 1.f;
    const size_t begin = data.size();
    Sculpt s{*this};
    constexpr int count = HollowRagdoll::rim;
    if (middle) {
        const float size=gait.socket(0).x/.505f;
        anatomy.fit(data,Anatomy::Mantle,full,vec(frame.center),lateral*size,up*size,facing,skin);
    }
    for (int j=0;j<HollowRagdoll::lashes;++j) {
        const auto path=gait.feeler(j);
        V3 previous=vec(frame.place(path[0])), normal=facing;
        array<V3,4> base{};
        // The fast curl is at the tip. Keep its original samples up
        // close and take longer chords along the straighter stem.
        const int stemStep=close?2:middle?3:6, tipStep=close?1:middle?2:4;
        for (int link=0;link<gait.links;) {
            const int stride=link<12 ? stemStep : tipStep;
            const int end=std::min(link+stride,gait.links);
            const float u=float(end)/gait.links;
            const auto p=path[end];
            V3 next=vec(body ? body->bend(j,u,frame,p) : frame.place(p));
            // Parallel transport prevents the section flipping when a lash
            // points directly forward during a grab.
            V3 tangent=Sculpt::unit(Sculpt::minus(next,previous));
            V3 side=Sculpt::unit(Sculpt::cross(normal,tangent));
            normal=Sculpt::unit(Sculpt::cross(tangent,side));
            auto ring=[&](V3 at,float v) {
                float w=(.062f-.056f*v)*(1.f+.109f*std::cos(v*23));
                return array<V3,4>{at+normal*w,at+side*w,at+normal*(-w),at+side*(-w)};
            };
            if (!link) base=ring(previous,-.18f);
            auto top=ring(next,u);
            for (int k=0;k<(middle?4:2);k++) {
                const int right=(k+1)%4;
                V3 n=Sculpt::unit(Sculpt::minus((top[k]+top[right])*.5f,next));
                const Color tone=k==0 ? skin*1.32f : k==3 ? skin : oil;
                if(end==gait.links)s.face(base[k],base[right],next,n,tone,k==0?14:0);
                else s.strip(base[k],base[right],top[right],top[k],n,tone,k==0?14:0);
            }
            if (close && link%(link<12?4:3)==0 && u<.86f) {
                V3 spike=previous+side*(.138f-.085f*u)+tangent*(-.075f);
                s.face(base[0],top[1],spike,normal,jaw*.72f);
                s.face(base[2],top[1],spike,side,skin);
            }
            previous=next;
            base=top;
            link=end;
        }
    }
    for (int j=0;j<count;++j) {
        const float angle=gait.angle(j), dx=std::cos(angle), dy=std::sin(angle);
        V3 node=body ? vec(body->pose()[j]) : vec(frame.place(gait.socket(j)));
        V3 radial=lateral*dx+up*dy, across=up*dx+lateral*(-dy);
        const float open=body ? .089f : gait.lid(j);
        if (!middle) {
            beam(node,body ? vec(body->pose()[(j+1)%count]) : vec(frame.place(gait.socket(j+1))),.132f,skin);
            if(open>.013f)
                s.face(node+facing*.144f+lateral*.093f,node+facing*.144f+lateral*(-.093f),
                       node+facing*.144f+up*(.081f*open),facing,signal,glow);
            continue;
        }
        // The mandibular teeth grip their sockets. Withdrawing the gums
        // reveals the roots as the neck arches and calls.
        for (float sign:{-1.f,1.f}) {
            V3 root=node+across*(.052f*sign)-radial*.104f+facing*.055f;
            const float worn=.5f+.5f*std::sin(j*5.17f+sign*1.24f);
            float length=.097f+.07f*worn+.034f*gait.charge;
            V3 end=root-radial*length+facing*(.035f+.074f*gait.challenge);
            const bool tusk=(j+int(sign))%3==0;
            if (close) {
                auto split=root*.51f+end*.49f+facing*.025f;
                s.section(root,split,.046f,.037f,1,{.677f,.401f,.294f},4);
                if(tusk)spike(s,split,end,across,.039f,jaw*.95f);
                else s.section(split,end,.037f,.023f,.83f,jaw*.95f,4,2);
            } else spike(s,root,end,across,.056f,jaw*.91f);
        }
        V3 socket=node+facing*.171f;
        float tilt=dx*dy*.49f+.052f*std::sin(j*3.7f);
        V3 horizontal=lateral*std::cos(tilt)+up*std::sin(tilt);
        V3 vertical=up*std::cos(tilt)-lateral*std::sin(tilt);
        eye(s,socket,horizontal,vertical,facing,.119f-.012f*std::abs(dx),.064f,
            gait.pupil(j),open,signal,skin,close,!body);
        if (close && dy<-.04f) {
            float fall=.166f+.217f*std::abs(std::sin(j*8.f));
            V3 top=node+radial*.092f+across*.061f;
            V3 tip=top-up*fall+radial*.067f+facing*(.026f*std::sin(3*t+j)-.12f*gait.speed);
            s.face(top+facing*.062f,top+across*.073f,tip,facing,j%2 ? oil:green);
        }
    }
    // All four forms retain the hollow centre. Their identifying organs
    // follow the rim when it tips over. The phosphor dies with the animal.
    if (kind == 1) {
        // One bladder drains a fraction before the other, pulling against
        // the tendons on the loaded side. Both feed the inner aperture.
        for (float hand:{-1.f,1.f}) {
            const float pulse=body ? .76f : 1.f+.078f*std::sin(4*t+hand)+
                (.18f+.124f*hand)*gait.charge-(.37f-.102f*hand)*gait.snap;
            V3 sac=local(hand*(.637f+.064f*gait.charge),-.454f-.073f*pulse,.116f+.103f*gait.snap);
            if (middle) {
                anatomy.fit(data,Anatomy::Bladder,full,sac,lateral*(.247f*pulse*hand),up*(.341f*pulse),
                            facing*(.229f*pulse),skin,signal*.79f);
                V3 tail=local(hand*.284f,-.561f,.104f);
                s.section(sac-up*(.238f*pulse),tail,.083f,.049f,1,skin,4);
                s.section(tail,tail+up*.147f+facing*.136f,.052f,.021f,1,signal,4,0,glow);
                if (!body) {
                    V3 slit=sac+facing*(.22f*pulse);
                    s.face(slit+lateral*.046f,slit-lateral*.049f,slit-up*.201f+facing*.01f,facing,signal,1);
                }
            } else organ(sac,{.24f,.34f,.23f},signal*.63f,glow,4);
        }
    } else if (kind == 2) {
        // Two broken semicircles surrounding the upper lashes. The charge
        // bridges small discontinuities, never closes the gap above the head.
        for (float hand : {-1.f,1.f}) {
            auto angle=[&](float u) {return .18f+u*(1.267f+.088f*gait.charge-.174f*gait.snap);};
            auto vane = [&](float u) {
                float theta = angle(u);
                return local(hand*.966f*std::cos(theta),.33f+1.106f*std::sin(theta),
                             .039f+.048f*std::sin(4*u)+u*(.174f*gait.snap-.131f*gait.charge));
            };
            V3 root=local(hand*.501f,.127f,-.044f),last=vane(0);
            if (middle)s.section(root,last,.047f,.034f,1,oil,4);
            else beam(root,last,.026f,signal,glow);
            // The light and its backing share a continuous cross section
            // so even the narrow stripe stays joined as the crown flexes.
            V3 edge{};
            const int steps=middle?8:6;
            for(int i=0;i<=steps;++i) {
                float u=float(i)/steps, a=angle(u);
                V3 radial=lateral*(hand*std::cos(a))+up*std::sin(a);
                V3 p=vane(u);
                if(i) {
                    // The raised centre keeps the charge visible edge-on.
                    V3 rim=facing*(middle?.037f:0.f);
                    V3 peak=facing*(middle?.058f:.037f);
                    for(float side:{-1.f,1.f}) {
                        float width=side*(middle?.017f:.026f);
                        V3 l=last+rim+edge*width,r=p+rim+radial*width;
                        s.strip(l,last+peak,p+peak,r,facing,signal,glow);
                        if(!middle)continue;
                        V3 lo=last+edge*(side*.044f),hi=p+radial*(side*.044f);
                        s.strip(lo,l,r,hi,Sculpt::unit(facing+radial*side),oil);
                        s.strip(lo,last-facing*.042f,p-facing*.042f,hi,Sculpt::unit(radial*side-facing),oil*.79f);
                    }
                    if (middle && !(i%2))
                        spike(s,p,p+lateral*(hand*.091f)+up*(i*.024f),facing,.057f,skin);
                }
                last = p;
                edge=radial;
            }
            if (!body && middle) {
                V3 node = vane(.375f);
                V3 tooth = local(.581f*hand,.625f,.089f);
                V3 arc = (tooth+node)*.5f + lateral*(.048f*std::sin(17*t+hand));
                beam(node,arc,.011f,signal,1);
                beam(arc,tooth,.009f,signal,1);
            }
        }
    } else if (kind == 3) {
        // Extended drooping mandible, dotted with pale nodules.
        V3 chin = local(0,body ? -.84f : -.918f+.049f*std::sin(t*2)-.108f*gait.challenge+.118f*gait.snap+.09f*gait.strain,.165f+.088f*gait.snap);
        organ(chin,{.221f,.171f,.165f},skin,0,middle?7:4);
        if (middle) {
            const auto palate=local(0,-.526f,.027f);
            const float pressure=1+.27f*gait.charge-.38f*gait.strain;
            anatomy.fit(data,Anatomy::Bladder,false,(palate+chin)*.5f-facing*.013f,
                        lateral*(.293f*pressure),up*.243f,facing*.17f,skin,{.48f,.184f,.137f});
            if (full) for (float hand:{-1.f,1.f}) {
                V3 thread=chin+lateral*(hand*.079f)+facing*.143f;
                float drool=.094f+.104f*(1+std::sin(5*t+hand));
                vessel<3>(s,thread,thread-up*.073f,thread-up*(drool*.71f)-facing*.023f,
                          thread-up*drool-facing*(gait.speed*.115f),.013f,.006f,signal*.72f,3);
            }
        }
        for (float hand : {-1.f,1.f}) {
            V3 hinge = local(hand*.415f,-.324f,.012f);
            V3 bend = local(hand*.34f,-.837f,.077f);
            s.section(hinge,bend,.123f,.098f,1,skin,close?6:4);
            s.section(bend,chin,.101f,.128f,1,skin,close?6:4);
            if (middle) {
                for (int k=0;k<3;++k) {
                    float u = .19f+k*.296f;
                    V3 base = chin*(1-u)+bend*u+facing*.094f;
                    spike(s,base,base+up*(.164f+.091f*u),lateral,.056f,jaw);
                }
                for (int k=0;k<5;++k) {
                    float a = k*.305f-.521f, r = k%2 ? .081f : .116f;
                    V3 cyst = local(hand*.659f*std::cos(a),.686f*std::sin(a),.043f);
                    // The ivory and raised phosphor share one rim. Both
                    // rotate with the jaw and meet even at mid distance.
                    V3 crown=cyst+facing*(1.29f*r);
                    const int sides=close?6:4;
                    V3 prev=lateral*r;
                    for(int i=1;i<=sides;++i) {
                        float u=i*2*pi/sides;
                        V3 edge=(lateral*std::cos(u)+up*std::sin(u))*r;
                        V3 n=Sculpt::unit(prev+edge);
                        V3 a=cyst+prev*.54f+facing*(.94f*r),b=cyst+edge*.54f+facing*(.94f*r);
                        s.face(cyst+edge,cyst+prev,cyst-facing*r,Sculpt::unit(n-facing),jaw*.57f);
                        s.strip(cyst+prev,cyst+edge,b,a,Sculpt::unit(n+facing*.46f),jaw*.717f);
                        s.face(a,b,crown,facing,signal,glow);
                        prev=edge;
                    }
                }
            }
        }
    }
    for (int j=0;j<HollowRagdoll::legs;j++) {
        const auto limb=body ? array<Joint,5>{} : gait.plant(j,bits);
        auto at=[&](int k) { return vec(body ? body->pose()[HollowRagdoll::leg(j)+k] : frame.place(limb[k])); };
        V3 shoulder=at(0), knee=at(1), ankle=at(2), heel=at(3), toe=at(4);
        if (middle) {
            const float hand=j%2?1.f:-1.f;
            const V3 pole=lateral*(hand*.46f)+facing*.83f;
            anatomy.limb(data,Anatomy::Thigh,full,shoulder,knee,pole,1,1,skin);
            anatomy.limb(data,Anatomy::Tibia,full,knee,ankle,pole,.974f,.99f,skin);
            anatomy.limb(data,Anatomy::Tibia,false,ankle,heel,pole,.78f,.79f,skin);
            anatomy.limb(data,Anatomy::Claw,full,heel,toe,up,1,1,skin);
            if (close) {
                // A raised flexor stretches over the hock.
                V3 bypass=ankle+facing*.116f;
                s.section(knee*.535f+ankle*.465f,bypass,.016f,.022f,1,{.78f,.419f,.35f},3);
                s.section(bypass,heel,.022f,.009f,1,{.645f,.232f,.203f},3);
                for (int i=0;i<(kind==Venin?1:3);i++) {
                    float u=i*.164f+.076f;
                    V3 top=shoulder*(1-u)+knee*u;
                    V3 rag=top-up*(.186f+.312f*std::abs(std::sin(j+i*3.5f)))+
                           lateral*(.053f*std::sin(2*t+i))-facing*(.115f*gait.speed);
                    s.face(top+lateral*.126f+facing*.041f,top-lateral*.1f+facing*.041f,rag,
                           facing,j%2?green*.68f:oil);
                }
            }
        } else {
            beam(shoulder,knee,.072f,skin);
            beam(knee,ankle,.043f,jaw*.58f);
            beam(ankle,heel,.032f,jaw*.51f);
            s.face(heel+lateral*.032f,heel-lateral*.032f,toe,up,ink);
            s.face(heel+up*.032f,heel-up*.032f,toe,lateral,ink);
        }
    }
    // Pigment follows the tumbling rim, never the world axes.
    const V3 center = vec(frame.center);
    for (size_t i = begin; i < data.size(); i++) {
        V3 d = Sculpt::minus(data[i].p,center);
        auto project = [&](V3 axis) { return d.x*axis.x + d.y*axis.y + d.z*axis.z; };
        data[i].paint = {project(lateral),project(up),project(facing)};
    }
}
} // namespace dc
