#include "undertide-fx.hpp"
namespace dc {
using namespace tissue;
namespace {
void singer(Renderer &r, const Room &room, int ticks, bool near, Haunting::Gaze sight) {
    Sculpt s{r};
    const Vec origin = Haunting::choir(room);
    float t = ticks / 60.f;
    float rise = std::min({1.f, t * .92f, (10 - t) * .61f});
    float sink = (rise * rise * (3 - 2 * rise) - 1) * 4.76f;
    const float aim=sight.yaw(), locked=sight.attention/255.f;
    const float stab=ticks<420 ? std::exp(-.16f*(ticks%38)) : 0;
    const float inhale=ticks<420 ? std::max(0.f,1.f-(38-ticks%38)*.084f) : 0.f;
    const float reach=.5f-.5f*std::cos(t*2.4f)+.34f*stab;
    float sway=.068f*std::sin(t*1.8f)+.144f*aim;
    auto at = [&](float x, float y, float z) {
        float spine=clamp((y-.22f)*.29f,0.f,1.f);
        float swing=aim*.34f*spine;
        return V3{origin.x+x*std::cos(swing)+z*std::sin(swing)+sway*spine,
                  y+sink+spine*(.047f*inhale-.033f*stab),
                  origin.z+z*std::cos(swing)-x*std::sin(swing)+spine*(.07f*reach-.045f*inhale)};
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
            float wave = .064f * std::sin(t * 3 + u * 7);
            return at((.59f + wave) * std::cos(u), .57f + .17f * std::sin(5 * u + t * .48f),
                      (.43f + wave) * std::sin(u));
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
        s.section(p(.253f, .14f, 0), p(.22f, 1.15f, 0), .073f, .105f, 1, voidInk, 6);
        s.section(p(.253f, .041f, .094f), p(.253f, .18f, .094f), .123f, .08f, 1.89f, oil, 7, 3);
        s.section(p(.253f, .16f, 0), p(.253f, .283f, 0), .119f, .098f, 1, brass * .44f, 6);
        const float conduct=clamp((.48f+.39f*side*std::sin(t*2.4f))*(reach+.361f*locked),0.f,1.f);
        V3 u = p(.526f,2.8f,0), e=p(.748f+.173f*conduct,2.235f+.205f*conduct,.043f+side*sway+.272f*conduct),
           w=p(.88f+sway,1.725f+.512f*conduct,.081f+.757f*conduct);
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
        const V3 hand=p(.915f+.061f*std::sin(t*1.79f+side),1.116f+1.024f*conduct,.234f+1.28f*conduct);
        r.anatomy.limb(r.data,Anatomy::Tibia,near,w,hand,{0,0,1},1.25f,1.39f);
        const auto axis=Sculpt::unit(hand-w);
        V3 palm=hand+axis*.248f;
        r.anatomy.limb(r.data,Anatomy::Palm,near,hand,palm,{0,0,1},.148f,.136f);
        for (int j=0;j<5;++j) {
            const float finger=(j-2)*.066f;
            V3 knuckle=palm+V3{finger,0,0};
            float bend=.53f+.39f*std::sin(t*2.41f+.47f*j+side)-.32f*conduct;
            V3 joint=knuckle+axis*(.136f+.036f*(2-std::abs(j-2)))+V3{.45f*finger,.06f*bend,.055f*bend};
            V3 tip=joint+V3{-side*.042f,-.168f+.106f*conduct,.03f+.125f*bend};
            s.section(knuckle,joint,.035f,.028f,1,brass,5);
            s.section(joint,tip,.031f,.009f,1,jaw*.71f,5,2);
            if (near) {
                V3 flex=joint+V3{.019f*side,.036f,.035f};
                s.section(knuckle,flex,.014f,.009f,1,{.561f,.174f,.181f},4);
                s.section(flex,tip,.009f,.006f,1,oil,4);
            }
        }
        auto pouch = p(.281f, 1.935f, .341f);
        r.box(pouch.x, pouch.y - .192f, pouch.z, .353f, .351f, .184f, brass * .64f);
        r.box(pouch.x, pouch.y + .037f, pouch.z + .021f, .366f, .108f, .197f, brass);
        if (side > 0) {
            r.box(pouch.x, pouch.y - .11f, pouch.z + .106f, .261f, .131f, .039f, voidInk);
            for (float sign : {-1.f, 1.f})
                r.organ(pouch + V3{sign * .066f, -.049f, .135f}, {.023f, .023f, .01f}, pink, 1, 5);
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
            vessel(s,back,p(.732f,2.381f,.52f),p(.18f,1.131f,.63f),p(.276f,1.94f,.449f),
                   .022f,.026f,oil,11);
            for (int q=0;q<4;q++) {
                float y=2.23f+q*.14f;
                V3 fastener=p(.125f+.036f*q,y,.467f+.024f*q);
                r.organ(fastener,{.029f,.033f,.02f},brass,0,5);
            }
        }
    }
    // The sternum lifts before a note. Gaps between the lapels expose
    // the red root mass. Each of the seven throats has a different delay.
    s.section(at(0,2.977f,.31f),at(0,3.28f,.102f),.181f,.31f,.55f,{.422f,.137f,.165f},8);
    for (int k=-3;k<=3;++k) {
        const float n=std::abs(k);
        const float voice=ticks<420 && Haunting::voice(ticks)==k ? std::exp(-.077f*(ticks%38)) : 0;
        const float prep=ticks<400 && Haunting::voice(ticks+38)==k ? inhale : 0;
        const float turn=smooth((t-.65f-.127f*n-.044f*k)/.397f);
        const float swivel=.802f*aim*turn+(.24f-.137f*locked)*std::sin(t*2.39f+.73f*k);
        const float pitch=clamp(sight.rise(),-.64f,.092f)*turn+.086f*std::sin(t*2.14f+k)+.24f*prep-.17f*voice;
        const V3 side{std::cos(swivel),0,-std::sin(swivel)};
        const V3 face{std::sin(swivel)*std::cos(pitch),std::sin(pitch),std::cos(swivel)*std::cos(pitch)};
        const V3 crown=Sculpt::unit(Sculpt::cross(face,side));
        const float x=.454f*k+.041f*std::cos(2.46f*t+k);
        const float y=4.214f-.202f*n+.086f*std::sin(3.11f*t+.86f*k)+.117f*prep-.084f*voice;
        const V3 head=at(x,y,.206f-.033f*n)+face*(.212f*voice-.116f*prep+.099f*locked);
        const float radius=k?.163f:.234f;
        V3 root=at(k*.043f,3.102f,.084f-.022f*n);
        V3 arch=at(x*.406f,3.55f-.069f*n,-.16f+.127f*std::sin(t*2.36f+.79f*k));
        V3 bend=at(x*1.092f+.091f*std::sin(t*3.49f-k),y-.43f,-.089f-.131f*voice);
        vessel(s,root,arch,bend,head,.097f,.059f,k%2?oil:Color{.231f,.066f,.137f},near?9:5,voice*.56f);
        if (near) {
            const V3 tendon{.063f*(k<0?-1.f:1.f),0,.037f};
            vessel(s,root+tendon,arch+tendon,bend+tendon,head,.021f,.013f,{.629f,.248f,.202f},6,prep);
        }
        const V3 right=side*radius, top=crown*radius, front=face*radius;
        r.anatomy.fit(r.data,Anatomy::Skull,near,head,right,top,front);
        const float gap=.506f+.087f*std::sin(t*4+k)+.587f*voice-.084f*prep;
        const V3 chin=head-top*(.225f+gap)+front*(.623f+.16f*voice);
        r.anatomy.fit(r.data,Anatomy::Jaw,near,chin,right,top,front);
        const V3 mouth=head-top*(.127f+.56f*gap)+front*.719f;
        disk(s,mouth,right*.349f,top*(.137f+.56f*gap),face,voidInk,10);
        disk(s,mouth+front*.018f-top*.048f,right*.144f,top*(.069f+.33f*gap),face,pink*(.36f+voice),8,1);
        for (float sign:{-1.f,1.f}) {
            V3 orbit=head+right*(sign*.414f)+top*.361f+front*.732f;
            const float blink=eyeOpen(t+.05f*sign,k+3,7,3.81f);
            disk(s,orbit-front*.028f,right*.25f,top*.288f,face,voidInk,8);
            eye(s,orbit+front*.023f,side,crown,face,.157f*radius,.107f*radius,
                {clamp((aim-swivel)*1.63f-.103f*k,-1.f,1.f),clamp(sight.rise()-pitch,-.81f,.81f)},
                std::max(voice,blink),mint,oil,near);
            if (near) s.section(head+right*(sign*.342f)+front*.665f,chin+right*(sign*.337f),
                                .011f,.008f,1,{.553f,.106f,.144f},4);
        }
    }
}

void undertide(Renderer &r,Vec centre,float t,float age,bool near,const Haunting &haunt,float water,
               bool study=false,const WorldState *world=nullptr) {
    using H=Haunting;
    Sculpt s{r};
    const int ticks=int(std::round(age*60));
    if (!study) {
        tide::rift(r,centre,water,age,near,world);
        if (world) tide::warning(r,haunt,ticks,*world);
    }
    if (age<2.34f || ticks>=H::end) return;
    const int elapsed=ticks-haunt.lashAt;
    const int held=ticks-H::bite;
    const bool hunting=haunt.lashAt && elapsed>=0;
    const bool leap=haunt.leap && hunting;
    const bool gripping=haunt.captive>=0;
    const float windup=hunting ? smooth(elapsed/20.f)*(1-smooth((elapsed-26)/15.f)) : 0;
    const float swipe=hunting ? smooth((elapsed-33)/15.f)*(1-smooth((elapsed-H::warning)/H::recoil)) : 0;
    const float run=leap ? smooth((elapsed-6)/11.f)*(1-smooth((elapsed-28)/11.f)) : 0;
    const float flight=leap ? clamp((elapsed-22)/26.f,0.f,1.f) : 0;
    const float jump=4*flight*(1-flight);
    const float contact=leap ? smooth((elapsed-43)/5.f)*(1-smooth((elapsed-48)/16.f)) : 0;
    const float hold=gripping ? smooth(held/float(H::draw))*(1-smooth((held-H::spit+5)/15.f)) : 0;
    const float spit=gripping ? smooth((held-H::spit+9)/9.f)*(1-smooth((held-H::spit)/19.f)) : 0;
    const float snap=gripping ? std::exp(-.141f*std::abs(held-H::draw))+
                                    std::exp(-.141f*std::abs(held-H::draw-41)) : 0;
    const float aim=hunting ? smooth(elapsed/21.f)*(leap ? 1.f:1-smooth((elapsed-53)/26.f)) : 0;
    const float start=haunt.stance*.0001f;
    const Vec dir=haunt.direction();
    const float planted=start+std::remainder(std::atan2(dir.x,dir.z)-start,2*pi)*aim;
    const float swivel=clamp(std::remainder(haunt.diver.yaw()-planted,2*pi),-.62f,.62f)*(1-aim);
    const float turn=planted+swivel*.82f+.037f*std::sin(2*t)+.13f*windup-.061f*swipe;
    const float locked=haunt.diver.attention/255.f;
    const float strike=smooth((age-2.84f)/.16f)*(1-smooth((age-3)/.41f));
    const float draw=smooth((age-2.47f)/.63f);
    const float fall=leap ? smooth((ticks-H::retreat)/float(H::end-H::retreat)) : smooth((age-5.81f)/2.19f);
    if (fall>=1) return;
    if (leap && world) {
        centre=haunt.shell(ticks);
        water=elevation(centre,*world);
        if (ticks>H::retreat-49) tide::rift(r,centre,water,(H::end-ticks)/28.f,near,world);
    }
    const float pitch=.096f*std::sin(2*t)-.25f*strike+clamp(haunt.diver.rise(),-.4f,.2f)*.48f*(1-aim)
                      -.23f*windup+.16f*jump-.24f*contact+.125f*hold-.126f*spit-.058f*snap;
    const V3 side{std::cos(turn),0,-std::sin(turn)};
    const V3 face{std::sin(turn)*std::cos(pitch),std::sin(pitch),std::cos(turn)*std::cos(pitch)};
    const V3 top=Sculpt::cross(face,side);
    const V3 floor{centre.x,water,centre.z};
    const float heave=1.36f*jump-.49f*windup-.66f*contact+.106f*hold-.12f*snap;
    const V3 core=floor+V3{0,2.92f-4.6f*(1-draw+fall)-.209f*strike+heave+.087f*std::sin(3.7f*t),0}+
                  face*(.21f*strike+.137f*std::sin(2.48f*t)+.32f*contact+.21f*spit-.16f*hold)+side*(.133f*std::sin(2.62f*t));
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
            float free=leap ? smooth((ticks-H::retreat-8*lead)/73.f) : smooth((age-6.21f-lead)/1.29f);
            float dig=std::sin(pi*grip);
            V3 base=at(hand*.98f,3.11f,j*.579f);
            V3 palm=fixed(hand*(1.48f+.21f*grip),.162f-1.24f*(1-grip+free)+1.05f*dig,
                          j*(front?1.99f:1.55f)+.33f*dig);
            float bound=std::sin(elapsed*.297f+hand*1.57f+(front?0:pi))*run;
            palm=palm+tide::up*(jump*(front?1.69f:1.23f)+.84f*std::max(0.f,bound))
                      +face*(bound*1.04f+jump*(front?.72f:-.39f));
            if (front) palm=palm+face*(.49f*swipe-.43f*windup)+side*(hand*.19f*contact);
            V3 wrist=palm+fixed(hand*.117f,.532f-.071f*strike,-j*.34f)-floor;
            V3 elbow=(wrist+base)*.5f+side*hand*(.688f+.116f*strike)+top*(.238f-.226f*strike)-face*(.35f*j);
            // Bunched sleeves against a rigid cuff. Exposed tendons lag
            // behind the elbow before the leading palm hits the water.
            s.section(base,elbow,.58f,.393f,1,coat*.766f,9,3);
            const V3 axis=elbow-base;
            for (int k=0;k<5;k++) {
                const float u=.16f+k*.184f;
                s.section(base+axis*u,base+axis*(u+.109f),.608f-k*.041f,.547f-k*.026f,1,
                          k==4?brass*.92f:k%2?coat*.49f:coat*.929f,9,3);
            }
            r.anatomy.limb(r.data,Anatomy::Tibia,near,elbow,wrist,face,2.79f,2.39f);
            if (near) vessel(s,elbow,elbow+side*(.37f*hand)-top*.62f,wrist+side*(.21f*hand)+top*.17f,
                             wrist,.086f,.043f,{.592f,.211f,.235f},5);
            r.anatomy.limb(r.data,Anatomy::Palm,near,wrist,palm,face,.284f,.325f);
            const V3 low=face*float(j);
            for (int k=0;k<4;++k) {
                const float finger=k-1.5f;
                V3 joint=palm+fixed(finger*.181f,.173f+.055f*strike,.246f*j)-floor;
                V3 nail=palm+fixed(finger*.241f,-.139f+.283f*dig,j*(.482f-.041f*std::abs(finger)))-floor;
                s.section(palm+side*(.109f*finger),joint,.079f,.064f,1,jaw*.59f,5,3);
                r.anatomy.limb(r.data,Anatomy::Claw,false,joint,nail,low,1.39f,1.45f);
            }
        }
        for (int i=0;i<3;++i) {
            float x=hand*(.776f+.164f*i);
            vessel(s,at(hand*.23f,3.79f,1.04f),at(x,5.035f,-.31f),at(hand*1.71f,4.38f,-1.07f),
                   at(hand*1.38f,2.57f,-.27f),.084f,.076f,i==1?brass*.53f:oil,near?10:5);
        }
        V3 buoy=at(1.842f*hand,2.86f+.227f*std::sin(t*3.47f+hand),-.31f-.25f*strike);
        vessel(s,at(hand*.56f,4.097f,.01f),at(hand*1.74f,4.58f,-.14f),buoy+top*.69f,
               buoy,.145f,.086f,voidInk,7);
        r.organ(buoy,{.351f,.42f,.379f},brass,0,8);
        s.section(buoy-top*.045f,buoy+top*.082f,.391f,.392f,1,pink,9,0,1);
        // The ribs plug into the shell at the back.
        if (near) for (int k=0;k<5;k++) {
            float h=2.03f+.377f*k;
            vessel(s,at(0,h,-1.23f),at(hand*1.13f,h-.24f,-1.62f),
                   at(hand*1.58f,h+.254f,-.764f),at(hand*1.275f,h+.07f,.4f),.107f,.047f,
                   k==2?brass:jaw*.61f,7);
        }
    }
    V3 glass=at(0,3,1.522f);
    r.anatomy.fit(r.data,Anatomy::Collar,near,glass,side,top,face);
    disk(s,glass,side*.834f,top*.834f,face,voidInk,32);
    // One large pupil pulls the seven smaller ones after it.
    const Vec gaze{clamp((swivel*.35f+.16f*std::sin(3*t)*(1-locked))*2,-.96f,.96f),
                  clamp((haunt.diver.rise()-pitch)*2.31f,-.91f,.91f)};
    for (int i=-1;i<7;++i) {
        float a=i*2*pi/7, h=i<0?0:.53f, w=i<0?.328f:.165f;
        V3 socket=glass+side*(std::cos(a)*h)+top*(std::sin(a)*h)+face*.072f;
        float blink=i<0?eyeOpen(t,2,5,4.7f):eyeOpen(t-.179f,i,7,2.13f);
        disk(s,socket-face*.028f,side*w*1.21f,top*w*.884f,face,{.194f,.217f,.169f},10);
        eye(s,socket,side,top,face,w,w*.656f,gaze-Vec{.174f*std::cos(a)*h,.16f*std::sin(a)*h},
            std::max(strike,blink),mint*(i<0?1.f:.79f),green,near);
    }
    const V3 mouth=at(0,1.947f-.12f*contact,1.54f+.13f*spit);
    const float gape=.49f+.061f*std::sin(5.56f*t)+.21f*swipe+.19f*hold-.088f*snap+.211f*spit;
    disk(s,mouth,side*gape*1.16f,top*gape,face,voidInk*.31f,32);
    tide::teeth(s,mouth+face*.018f,side*1.08f,top,face*(-1),gape,.21f+.49f*snap,t,0,1.f,false,22);
    if (near) tide::teeth(s,mouth+face*.022f,side*1.08f,top,face*(-1),gape*.686f,.057f+.38f*snap,t,1,.61f,false,19);
    for (int i=-7;i<=7;i++) {
        const float x=i*.107f;
        const float flail=std::sin(t*3.55f+i*1.74f);
        const float reach=(.5f+.5f*std::sin(i*2.278f))*(1.68f+1.16f*strike);
        const float a=pi*(i/14.f-.5f);
        V3 root=mouth+(side*std::cos(a)+top*std::sin(a))*(gape+.12f);
        V3 first=at(x+.29f*std::sin(4*t+i),1.817f,1.824f+.71f*strike);
        V3 second=at(1.33f*x+.197f*flail,1.178f+.113f*std::sin(2*t+i),1.928f+.314f*flail+strike);
        V3 tip=at(x+.293f*std::cos(i+t*3),1.287f-.443f*reach+.207f*flail,1.489f+.26f*reach+1.81f*strike);
        if (hunting && !leap && world && std::abs(i)<4) {
            const Vec m=haunt.mark();
            const float sweep=clamp((elapsed-H::warning)*.184f,-1.f,1.f);
            const V3 target{m.x,elevation(m,*world)+.134f,m.z};
            const float reach=clamp(swipe*1.12f,0.f,1.f);
            const V3 across=side*(sweep*H::spread+x*1.67f);
            tip=tip*(1-reach)+(target+across)*reach;
            first=first+top*windup*1.26f+face*.34f*reach;
            second=second*(1-reach)+(root*.28f+tip*.72f+top*(.66f+.04f*i)+across*.74f)*reach;
        } else if (leap) {
            const float curl=hold*.93f;
            const float splay=swipe+spit;
            const V3 across=side*std::cos(a*2+t*1.3f)+top*std::sin(a*2+t*1.3f);
            first=first+top*(.39f*jump)+face*.31f*splay;
            second=second+face*.87f*splay+side*x*splay;
            tip=tip+face*(splay*1.26f)+top*(.64f*jump+.31f*splay)+side*x*splay;
            first=first*(1-curl)+(mouth+across*.85f+face*.36f)*curl;
            second=second*(1-curl)+(mouth+across*.62f+face*.82f)*curl;
            tip=tip*(1-curl)+(mouth+face*(.9f+.27f*flail)+across*.21f)*curl;
        }
        vessel(s,root,first,second,tip,.093f+.046f*swipe,.014f,i%3?Color{.734f,.097f,.281f}:pink,near?11:5,.207f*flail);
    }
}
} // namespace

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
void Renderer::horrors(const Game &g, Vec q) {
    const auto &room = world(g.bits).rooms[0];
    int ticks = g.time - g.haunt.choirAt;
    if (ticks >= 0 && ticks < 600 && dist(q, room) < 32)
        singer(*this, room, ticks, dist(q, room) < 16,g.haunt.voices);
    float age = (g.time - g.haunt.breachAt) / 60.f;
    Vec b = g.haunt.breach;
    if (age >= 0 && age < Haunting::end*tick && dist(q,b)<60)
        undertide(*this,b,g.time/60.f,age,dist(q,g.haunt.shell(g.time-g.haunt.breachAt))<23,
                  g.haunt,elevation(b,g.bits),false,&g.bits);
}
void Renderer::actor(const Actor &a, float t, Vec camera,const WorldState *bits) {
    if (a.faction == 2) hollow(a, t, camera, nullptr,bits);
    else human(a, t, camera);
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
        const int segments=close ? gait.links : middle ? 10 : 5;
        V3 previous=vec(frame.place(path[0])), normal=facing;
        array<V3,4> base{};
        for (int i=1;i<=segments;i++) {
            float u=float(i)/segments;
            const auto p=path[gait.links*i/segments];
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
            if (i==1) base=ring(previous,-.18f);
            auto top=ring(next,u);
            for (int k=0;k<(middle?4:2);k++) {
                const int right=(k+1)%4;
                V3 n=Sculpt::unit(Sculpt::minus((top[k]+top[right])*.5f,next));
                s.strip(base[k],base[right],top[right],top[k],n,k==0 ? skin*1.32f : k==3 ? skin : oil, k==0 ? 14 : 0);
            }
            if (close && i%3==1 && u<.86f) {
                V3 spike=previous+side*(.138f-.085f*u)+tangent*(-.075f);
                s.face(base[0],top[1],spike,normal,jaw*.72f);
                s.face(base[2],top[1],spike,side,skin);
            }
            previous=next;
            base=top;
        }
    }
    for (int j=0;j<count;++j) {
        const float angle=gait.angle(j), dx=std::cos(angle), dy=std::sin(angle);
        V3 node=body ? vec(body->pose()[j]) : vec(frame.place(gait.socket(j)));
        V3 radial=lateral*dx+up*dy, across=up*dx+lateral*(-dy);
        const float open=body ? .089f : gait.lid(j);
        if (!middle) {
            beam(node,body ? vec(body->pose()[(j+1)%count]) : vec(frame.place(gait.socket(j+1))),.132f,skin);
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
                s.section(root,split,.046f,.037f,1,{.677f,.401f,.294f},5);
                s.section(split,end,.037f,tusk?.006f:.023f,.83f,jaw*.95f,5,2);
            } else s.section(root,end,.048f,.021f,1,jaw*.91f,4,2);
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
                s.section(sac-up*(.238f*pulse),tail,.083f,.049f,1,skin,6);
                s.section(tail,tail+up*.147f+facing*.136f,.052f,.021f,1,signal,6,0,glow);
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
            auto vane = [&](float u) {
                float theta = .18f + u*(1.267f+.088f*gait.charge-.174f*gait.snap);
                return local(hand*.966f*std::cos(theta),.33f+1.106f*std::sin(theta),
                             .039f+.048f*std::sin(4*u)+u*(.174f*gait.snap-.131f*gait.charge));
            };
            V3 last = local(hand*.501f,.127f,-.044f);
            for (int i=0;i<=8;++i) {
                V3 p = vane(i*.125f);
                if (middle) {
                    s.section(last,p,.047f,.034f,1,oil,5);
                    if (i) s.section(last+facing*.04f,p+facing*.04f,.018f,.014f,1,signal,4,0,glow);
                    if (i>1 && !(i%2)) {
                        V3 spike = p + lateral*(hand*.091f) + up*(i*.024f);
                        s.section(p,spike,.057f,.003f,1,skin,5);
                    }
                } else beam(last,p,.026f,signal,glow);
                last = p;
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
                vessel(s,thread,thread-up*.073f,thread-up*(drool*.71f)-facing*.023f,
                       thread-up*drool-facing*(gait.speed*.115f),.013f,.006f,signal*.72f,5);
            }
        }
        for (float hand : {-1.f,1.f}) {
            V3 hinge = local(hand*.415f,-.324f,.012f);
            V3 bend = local(hand*.34f,-.837f,.077f);
            s.section(hinge,bend,.123f,.098f,1,skin,middle?7:4);
            s.section(bend,chin,.101f,.128f,1,skin,middle?7:4);
            if (middle) {
                for (int k=0;k<3;++k) {
                    float u = .19f+k*.296f;
                    V3 base = chin*(1-u)+bend*u+facing*.094f;
                    s.section(base,base+up*(.164f+.091f*u),.056f,.005f,1,jaw,5);
                }
                for (int k=0;k<5;++k) {
                    float a = k*.305f-.521f, r = k%2 ? .081f : .116f;
                    V3 cyst = local(hand*.659f*std::cos(a),.686f*std::sin(a),.043f);
                    organ(cyst,{r,r,r},jaw*.717f,0,5);
                    organ(cyst+facing*r,{r*.54f,r*.54f,r*.29f},signal,glow,4);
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
                s.section(knee*.535f+ankle*.465f,bypass,.016f,.022f,1,{.78f,.419f,.35f},4);
                s.section(bypass,heel,.022f,.009f,1,{.645f,.232f,.203f},4);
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
            beam(heel,toe,.026f,ink);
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
