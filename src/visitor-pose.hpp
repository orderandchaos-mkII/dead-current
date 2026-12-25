#pragma once
#include "game.hpp"
#include "vec3.hpp"
#include "leap.hpp"

namespace dc {
// Local +X is the animal’s left. Sample the same small set of joints on
// the server, in the live mesh and at the instant the death solver takes over.
// No renderer, model bank or per-vertex work on a shot.
struct VisitorPose {
    struct Axes {
        V3 c,x,y,z;
        V3 at(float u,float v,float w) const {return c+x*u+y*v+z*w;}
        Axes(V3 p,float yaw=0,float pitch=0,float roll=0):c(p) {
            V3 horizontal{std::cos(yaw),0,-std::sin(yaw)};
            z={std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
            V3 vertical={z.y*horizontal.z,z.z*horizontal.x-z.x*horizontal.z,-z.y*horizontal.x};
            x=horizontal*std::cos(roll)+vertical*std::sin(roll);
            y=vertical*std::cos(roll)-horizontal*std::sin(roll);
        }
    };
    int id,clip;
    float t,walk=0,phase=0,investigate=0,act=0,breath,shift=0;
    float wind=0,attack=0,settle=0,air=0,run=0,gaze=0,strike=0,distance=3,vent=0;
    bool closeSwing=false,cooled=false,dead=false;
    leap::Pose bound{};
    static float smooth(float u){u=clamp(u,0.f,1.f);return u*u*(3-2*u);}
    VisitorPose(int subject,float seconds,int mode=0):id(subject),clip(mode),t(seconds) {
        breath=std::sin(t*2.21f+.28f*std::sin(t*4.86f));
    }
    void sample(const Actor &a,bool fallen=false) {
        dead=fallen;
        const Gesture motion=a.action();const float u=a.progress();
        bool running=motion==Gesture::Listen && a.speed>3.2f;
        walk=smooth(a.speed*.88f);
        run=running?smooth((a.speed-2)/4.f):0;
        phase=a.stride/64.f;
        shift=walk*std::sin(phase*2*pi);
        closeSwing=a.look&1;cooled=a.look&2;
        distance=a.focusHeight/6.f;
        gaze=a.glance/110.f;
        investigate=motion==Gesture::Listen?.51f+.19f*breath:
            motion==Gesture::Challenge?std::sin(u*pi):motion==Gesture::Ram?.81f:0;
        wind=motion==Gesture::Coil?smooth(u*1.31f):motion==Gesture::Strike?1-smooth(4*u):0;
        strike=motion==Gesture::Strike?u:0;
        attack=motion==Gesture::Strike?smooth(3.6f*u)*(1-smooth((u-.61f)/.39f)):0;
        if(id==14 && motion==Gesture::Strike)attack=.13f+.87f*std::abs(std::sin(u*2*pi));
        if(id==17 && motion==Gesture::Strike)attack=std::abs(std::sin(u*2*pi));
        air=smooth(a.jump*1.7f);
        settle=motion==Gesture::Land?(1-smooth(u))*(.67f+.33f*std::sin(pi*u*3)):0;
        vent=motion==Gesture::Land && !fallen?smooth(u*5)*(1-smooth((u-.54f)*3)):0;
        act=clamp(wind*.79f+attack+.21f*settle,0.f,1.f);
        if(motion==Gesture::Strike) {walk=0;shift=0;}
        if(id==16) {
            walk=smooth(a.stride/63.f);
            run=walk*(.54f+.46f*run);
            shift=walk*std::sin(3.1f*t);
        }
        if(id==20)sampleKiln(a);
        if(id==13)openPacks(motion,u,a.focusHeight);
        bound=leap::pose(a);
        if(a.leap) {
            // The centre is moving under its own momentum. Don't play
            // a stride during push-off, flight or the braking step.
            walk=run=bound.stride;
            shift=walk*std::sin(phase*2*pi);
            if(id!=16)air=bound.fold;
            settle=bound.land;
            if(id==13) {
                // Counterweight the luggage, keeping the cases shut.
                braceDown=bound.gather;
                lifted=bound.fold;
                lurch=.77f*bound.drive-.54f*bound.stretch-.16f*bound.rail;
                crash=.46f*bound.land+.29f*bound.follow;
                lurch+=.242f*bound.follow-.085f*bound.rebound;
            } else if(id==20) {
                kiln.brace=bound.gather;
                kiln.drive=bound.drive;
                kiln.fold=bound.fold+.19f*bound.rail;
                kiln.reach=bound.stretch;
                kiln.impact=.8f*bound.land+.34f*bound.follow;
                kiln.brake=bound.follow;
                kiln.sniff=kiln.hipShift=0;
                kiln.clock=bound.flight;
            }
        }
        if(a.emerging())riseFromBag(a);
        // The moving pose freezes at the moment of impact. No reset to idle.
    }
    // Share the live forward lean and leg tuck with the collapse rig.
    // Dropping either at impact pulls the skeleton out from under a dive.
    V3 posture(V3 p) const {
        if(id==20)return p; // limbs already solve against world contacts
        const float top=smooth(p.y/1.48f);
        p.z+=top*(run*.23f+attack*.217f-.116f*wind);
        p.y-=top*(wind*.107f+settle*.196f);
        // Delay the head and upper carriage behind the planted feet.
        // Porter and Listener already have their own deep hip compression.
        if(bound.gather || bound.drive || bound.follow || bound.rebound) {
            const float weight=id==16?.28f:id==13?.54f:id==11?1.19f:1.f;
            const float load=id==10 || id==13?.076f:.24f;
            p.y+=top*weight*(-load*bound.gather+.078f*bound.drive-.132f*bound.follow+.059f*bound.rebound);
            p.z+=top*weight*(-.139f*bound.gather+.119f*bound.drive+.133f*bound.follow);
        }
        if(air>.001f && id<18) {
            const float tuck=1-smooth(p.y/.82f);
            p.z-=air*tuck*(.36f-.21f*bound.rail);
            p.y+=air*tuck*(.192f+.16f*bound.rail);
        }
        if(twist!=0) {
            float pivot=smooth((p.y-.17f)/.76f);
            p=p+(turnLoad(p)-p)*pivot;
        }
        p.y-=buried;
        return p;
    }
    V3 step(float side,float span,float distance,float height,float offset=0) const {
        float u=phase+(side<0?.5f:0)+offset;u-=std::floor(u);
        const float swing=clamp((u-.624f)/.376f,0.f,1.f);
        float lift=std::sin(pi*swing);
        return {side*(span+.094f*air),height*walk*lift*lift*(1+.34f*run)+air*(.179f+.062f*side),
                distance*(.312f-u+smooth(swing))*walk*(1+.25f*run)-.237f*air
                +side*.165f*(bound.drive-bound.stretch)+.149f*bound.stretch};
    }
    struct OperatorJoints { Axes hip,body,tv; };
    OperatorJoints operatorJoints() const {
        // Operator keeps the screen upright as the trunk folds forward.
        float lean=.06f+.19f*run+.22f*wind-.155f*attack+.31f*bound.gather+.245f*bound.fold;
        Axes hip({shift*.038f,.925f+.024f*std::cos(phase*4*pi)*walk-.11f*wind-.13f*air,0},
                  -.159f*shift,-lean);
        Axes body(hip.c,.242f*shift+.117f*investigate-.3f*attack,-lean,.053f*shift);
        V3 nape=body.at(0,.738f,.015f);
        Axes tv(nape+body.y*.263f+body.z*.036f,
                gaze*.6f+.074f*breath+.285f*investigate-.31f*wind,
                -.109f-.033f*breath+.214f*wind-.166f*attack+.12f*bound.stretch,
                -.089f+.277f*investigate-.29f*wind+.067f*shift);
        return {hip,body,tv};
    }
    struct ListenerJoints { Axes hips,spine,neck;float aim; };
    ListenerJoints listenerJoints() const {
        float body=1.054f+.047f*walk*std::sin(phase*4*pi)+.026f*breath-.136f*investigate;
        // Listener twists sideways and presents the ear over the rail.
        body-=.18f*bound.gather;
        Axes hips({-.068f+.103f*shift,body,0},.104f*shift-.38f*bound.fold);
        Axes spine(hips.c,.114f*shift,-.334f-.206f*act-.087f*investigate,.214f+.113f*shift);
        float aim=.53f*gaze+.578f*std::sin(1.96f*t)*(.29f+.71f*investigate)*(1-act);
        aim+=.49f*bound.drive-.31f*bound.stretch;
        Axes neck(spine.at(.104f,.83f,.147f)+V3{0,0,.159f*act},aim,-.169f-.29f*investigate+.391f*act,-.27f*investigate);
        return {hips,spine,neck,aim};
    }
    struct HartJoints { Axes body,face;float dip; };
    HartJoints hartJoints() const {
        const float dip=clip==0?.27f+.082f*breath:0;
        Axes body({.068f*shift,1.634f+.035f*breath+.058f*walk*std::sin(phase*4*pi),0},
                  -.061f*shift,-.167f*act+.019f*breath+.282f*bound.drive-.237f*bound.stretch-.151f*bound.land,.066f*shift);
        V3 poll=body.at(0,.051f,.515f)+V3{.123f*shift+.273f*investigate,.471f+.053f*breath-
                             (.754f*act+dip*2.26f)+.12f*investigate,.481f+.163f*act};
        float pitch=.227f-dip*1.41f+.18f*bound.drive-.16f*bound.stretch+.037f*breath-.717f*act+.12f*investigate;
        Axes face(poll,.103f*std::sin(t*2.73f)+investigate*.68f,pitch,.35f*investigate-.11f*shift);
        return {body,face,dip};
    }
#include "porter-pose.inc"
    struct BellJoints { Axes frame,shell,clapper;float swing,cant; };
    BellJoints bellJoints() const {
        const float wobble=std::sin(t*2.54f);
        // The bell is hung by its crown. Pull the clapper to one wall,
        // strike twice, then let its much shorter pendulum ring down.
        const float ringing=smooth((.99f-strike)*4.f);
        const float knock=std::cos(2*pi*strike);
        const float response=wind+.88f*attack;
        const float tail=settle*std::sin(14.32f*t);
        float cant=.091f+.153f*shift+.27f*investigate*wobble+.073f*std::sin(t*2.42f-.38f);
        // The clapper trails the frame, then swings past it on touchdown.
        cant+=.26f*bound.gather-.16f*bound.drive;
        V3 suspension{.146f*shift,2.794f+.049f*breath+.074f*walk*std::sin(phase*4*pi)
                            +.112f*wind-.071f*attack,0};
        Axes frame(suspension,.196f*shift,0,cant*.341f);
        const float ring=ringing*smooth(14*strike);
        float roll=cant-.215f*wind-.253f*ring*std::cos(2*pi*strike-.47f)+.125f*tail;
        Axes shell(suspension,.167f*shift+.124f*gaze,
                   .443f+.087f*wobble+.219f*investigate+.128f*act+.09f*tail,roll);
        shell.c=shell.at(0,-.974f,0);
        float swing=.112f*std::sin(3.24f*t-.41f)*(1-act)
                   +.343f*(wind*(1-ring)+ring*knock)+.136f*tail;
        swing+=.28f*(bound.stretch-bound.drive)-.22f*bound.land;
        V3 centre=shell.c+shell.x*swing+V3{0,-.247f+.215f*swing*swing,.153f+.071f*response};
        Axes clapper(centre,-.56f*swing+.623f*gaze+.14f*shift,
                     -.109f+.139f*breath-.213f*investigate+.188f*wind,-.675f*swing+.114f*tail);
        return {frame,shell,clapper,swing,cant};
    }
    struct CollectorJoints { Axes trunk,head;float click; };
    CollectorJoints collectorJoints() const {
        // Collector turns a shoulder through and snaps upright on release.
        float click=act*act+.37f*bound.gather;
        Axes trunk({.082f*shift,1.036f+.048f*walk*std::sin(phase*4*pi)+.029f*breath-.092f*investigate,0},
                   -.192f*shift+.216f*act-.49f*bound.fold,-.091f-.298f*investigate-.17f*click,-.132f+.087f*shift+.26f*bound.drive);
        Axes head(trunk.at(0,1.008f,.058f),-.194f-.51f*investigate+.081f*shift,
                  -.061f-.491f*investigate-.18f*click,.17f+.047f*breath);
        return {trunk,head,click};
    }
    struct NegativeJoints {
        Axes body,lens;
        V3 hips()const{return body.at(0,.084f,-.588f);}
        V3 chest()const{return body.at(0,-.027f,.489f);}
        // A cubic ending behind the flower. The last tangent is the lens
        // axis, so neither a turned head nor the recoil can pull a vertebra
        // through the pupil. The shot solver samples the very same curve.
        V3 neck(float u)const {
            const V3 root=chest(),socket=lens.at(0,0,-.202f);
            V3 elbow=body.at(-.126f,.68f,.374f);
            V3 stem=socket-lens.z*.502f;
            float v=1-u;
            V3 q=root*(v*v*v)+elbow*(3*v*v*u)+stem*(3*v*u*u)+socket*(u*u*u);
            float guard=dot(q-lens.c,lens.z)+.202f;
            if(guard>0 && u>.12f)q=q-lens.z*(guard*smooth((u-.12f)*3.2f));
            return q;
        }
    };
    NegativeJoints negativeJoints() const {
        // Negative folds its neck back before the hind legs leave.
        float sway=.113f*shift+.044f*breath+.16f*bound.fold;
        Axes body({sway,1.337f+.054f*walk*std::cos(phase*4*pi)-.109f*wind-.147f*attack,-.153f},
                  .171f*shift,-.043f-.163f*run-.122f*attack,.72f*sway);
        Axes lens({-.072f+.223f*std::sin(t*1.87f)+.26f*gaze,2.429f-.103f*run+.089f*breath-.31f*investigate
            +.132f*wind-.251f*attack-.245f*bound.gather, .872f+.176f*investigate+.326f*attack-.46f*bound.fold},
            gaze*.571f+.227f*std::sin(1.76f*t)*(1-act),-.204f+.063f*breath-.183f*attack,
            .186f*shift+.177f*breath+.176f*act);
        return {body,lens};
    }
    static float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
    static V3 unit(V3 v){return v*(1/std::sqrt(std::max(1.e-14f,dot(v,v))));}
    static V3 hinge(V3 a,V3 b,V3 pole,float l,float r) {
        V3 x=b-a;
        float d=std::sqrt(std::max(1.e-8f,dot(x,x)));
        x=x*(1/d);
        float t=clamp((d*d+l*l-r*r)/(2*d),-l,l);
        return a+x*t+unit(pole-x*dot(pole,x))*std::sqrt(std::max(0.f,l*l-t*t));
    }
    struct Chain {V3 start,bend,end;};
    void shelter(const Actor &a,WorldState state) {
        if(id==13)luggageAnchor(a,state);
        if(id==16)shelterMoth(a,state);
        if(id==18 && operatorReach()>.1f && !visitorPath(a.pos,a.pos+front(a.yaw)*operatorReach(),state))
            distance=0;
    }
#include "moth-pose.inc"
    struct Leg {V3 start,bend,ankle,foot;};
    struct Hoof {V3 socket,knee,fetlock,ankle,hoof;};
    struct Rear {V3 hip,mid,hock,ankle,foot;};
    struct Hook {V3 shoulder,elbow,wrist;float reach;};
    Leg walkingLeg(const Axes &hips,float sign,float stance,float stride,bool shoe,float high,float bend) const {
        V3 base=hips.at(sign*.144f,0,0);
        V3 foot=step(sign,stance,stride,high);
        if(id==13) {
            float wide=.104f*act+.141f*crash;
            foot.x+=wide*sign;
            foot.z+=.121f*sign*twist+.127f*act-.293f*air;
            foot.y+=.174f*air;
        }
        V3 ankle=foot+V3{0,1,0}*(shoe?.134f:.209f);
        V3 knee=hinge(base,ankle,{sign*.417f,0,bend},.524f,.493f);
        return {base,knee,ankle,foot};
    }
    Leg operatorLeg(const Axes &hip,float sign) const {
        // step() already lengthens the cycle and raises the heel at a
        // run. Compounding both boosts drove the kneecap above the belt.
        V3 foot=step(sign,.159f,1.24f-.112f*run,.144f-.006f*run);
        foot=foot+V3{sign*.1f*air,.236f*air,-air*(.26f+.12f*sign)};
        // Fold the rear heel forwards under the frame on a rail. The
        // leading boot stays slightly lower to feel for the landing.
        foot=foot+V3{-.082f*sign,.125f+.047f*sign,.29f+.098f*sign}*bound.rail;
        V3 ankle=foot+V3{0,1,0}*.208f;
        V3 root=hip.at(sign*.123f,.068f,-.03f);
        V3 knee=hinge(root,ankle,{sign*.25f,.02f,1},.471f,.437f);
        return {root,knee,ankle,foot};
    }
    Chain operatorArm(const Axes &body,float sign) const {
        V3 shoulder=body.at(sign*.285f,.58f,.015f);
        V3 fist=body.at(sign*(.398f+.153f*wind),-.122f+.132f*walk+.077f*shift*sign,
                   .082f-.34f*shift*sign+.09f*run);
        fist.z+=sign*(bound.drive-bound.stretch)*.236f;
        fist.y+=.193f*bound.fold;
        // Bring the receiver clear of the uprights without winding up a strike.
        if(sign<0)fist=fist+(body.at(-.146f,.308f,.281f)-fist)*bound.rail;
        float reach=sign<0?act:investigate*.76f+attack*.56f;
        fist=fist+(body.at(sign*.353f,.593f+.238f*wind,.692f-.361f*wind)-fist)*reach;
        V3 elbow=hinge(shoulder,fist,{sign*.56f,-.38f,-1},.382f,.398f);
        return {shoulder,elbow,fist};
    }
    // The lead on the second earpiece and its electric discharge must
    // follow the wrist through wind-up, extension and recoil.
    struct Receiver {V3 ear,mouth;};
    Receiver operatorReceiver(V3 fist) const {
        const V3 centre=fist+V3{0,0,.061f};
        const auto half=V3::unit({.24f*shift,.87f-.67f*attack,.18f+.76f*attack})*.148f;
        return {centre-half,centre+half};
    }
    float operatorReach() const {
        return closeSwing || dead ? 0 : clamp(distance,0.f,7.3f)*smooth(strike*2.4f)*
               (1-smooth((strike-.51f)*2.4f));
    }
    Chain listenerReach(const Axes &spine) const {
        V3 root=spine.at(-.338f,.626f,0);
        V3 palm=step(-1,.699f,.789f,.209f,.168f)+V3{0,.154f,.322f};
        V3 elbow=hinge(root,palm,{-1,0,-.67f},.794f,.873f);
        return {root,elbow,palm};
    }
    static V3 hartRoot(const Axes &face,float sign) {
        return face.at(sign*.104f,.283f,-.092f);
    }
    V3 hartBeam(const Axes &face,float sign,int i) const {
        return face.at(sign*(.085f+i*.181f),.305f+.044f*i+.012f*i*i,
                       -.198f-.048f*i+.012f*i*std::sin(3.66f*t-i*.329f));
    }
    V3 hartTine(const Axes &face,float sign,int i) const {
        return hartBeam(face,sign,i)+face.y*(.258f+.082f*std::sin(i*4.8f))-face.z*.08f;
    }
    Hoof hartLeg(const Axes &body,float sign,float fore) const {
        V3 hoof=step(sign,.237f,1.149f,.216f,fore>0?-.234f:0)+V3{0,0,1}*(.591f*fore);
        // The Hart folds its forelegs under the sternum, brings the
        // hocks through, then puts one forehoof out to catch the descent.
        if(fore>0) {
            hoof.y+=(.22f-.048f*sign)*bound.fold*(1-bound.stretch);
            hoof.z+=.62f*bound.stretch-.167f*bound.fold;
        } else {
            hoof.y+=(.17f+.046f*sign)*bound.stretch;
            hoof.z+=-.41f*bound.drive+.328f*bound.fold;
        }
        V3 socket=body.at(sign*.21f,.085f,fore*.523f);
        V3 ankle=hoof+V3{0,.153f,-.047f};
        V3 fetlock=ankle+unit(socket-ankle+V3{0,0,1}*(fore*.44f))*.345f;
        V3 knee=hinge(socket,fetlock,{.14f*sign,0,-fore},.634f,.661f);
        return {socket,knee,fetlock,ankle,hoof};
    }
    float stroke(float sign) const {
        if(!closeSwing)return 0;
        return sign>0?smooth((heave+32)/24.f)*(1-smooth((heave-21)/13.f)):
                      smooth((heave-9)/16.f)*(1-smooth((heave-50)/15.f));
    }
    Chain porterArm(const Axes &load,float sign) const {
        const float punch=stroke(sign);
        V3 root=load.at(sign*(.591f+.108f*punch+.091f*fists),.506f-.061f*crash,-.062f+.139f*punch);
        float sweep=lurch+.764f*investigate;
        V3 hand=load.at(sign*(.81f+.266f*lurch-.22f*investigate),-.35f+.21f*investigate+.41f*lurch,
                        .19f-.191f*shift*sign+.499f*sweep);
        hand.y+=.078f*std::sin(t*3.25f+sign)*walk;
        if(punch>0) {
            float u=smooth((heave-(sign>0?0:threat::porter::cross))/22);
            float arc=1.23f-1.91f*u;
            V3 swing=root+V3{sign*1.176f*std::sin(arc),-.285f-.237f*std::sin(pi*u)+.218f*u,
                              1.204f*std::cos(arc)};
            hand=hand+(swing-hand)*punch;
        }
        if(fists>0) {
            const float smash=smooth((heave-90)/12);
            const V3 low{sign*.897f,.685f,.61f};
            const V3 high=root+V3{sign*.281f,.992f,.586f};
            V3 hit{sign*(.345f+.072f*press),.279f-.032f*press,1.006f};
            V3 travel=high+(hit-high)*smash+V3{0,0,.517f*std::sin(pi*smash)};
            auto at=low+(travel-low)*std::max(lifted,smash);
            hand=hand+(at-hand)*fists;
        }
        V3 reach=hand-root;
        if(dot(reach,reach)>1.331f*1.331f)hand=root+unit(reach)*1.331f;
        V3 pole{sign,.093f+.415f*fists,-.504f-.146f*punch};
        V3 elbow=hinge(root,hand,pole,.692f,.649f);
        return {root,elbow,hand};
    }
    Chain collectorArm(const Axes &trunk,float sign)const {
        V3 shoulder=trunk.at(sign*.308f,.686f,0);
        V3 hand=sign>0?trunk.at(.523f,-.054f+.428f*investigate,.279f-.222f*shift+.147f*investigate):
            trunk.at(-.479f+.288f*investigate,.293f+.319f*investigate-.13f*act*act,
                     .462f+.213f*shift+.321f*act);
        return {shoulder,hinge(shoulder,hand,{sign,-.8f,-.271f},.433f,.472f),hand};
    }
    Chain bellLeg(const Axes &frame,float sign) const {
        V3 hip=frame.at(sign*.316f,-.594f,-.39f);
        V3 foot=step(sign,.713f,1.138f,.257f)+V3{0,.167f,sign*.153f};
        V3 knee=hinge(hip,foot,{sign*.779f,0,-1},1.142f,1.097f);
        return {hip,knee,foot};
    }
    Rear negativeLeg(const NegativeJoints &j,float sign,bool front) const {
        // A walking diagonal quartet, shortening into a trot. The two
        // predatory arms above the shoulder are never used for support.
        const float lag=front?.455f+.045f*run:0;
        const float stride=profile(Visitor::Negative).stride/(1+.25f*run);
        V3 foot=step(sign,front?.468f:.391f,stride,.262f,lag);
        foot=foot+V3{sign*(front?.102f:.132f)*wind,air*.245f,(front?.517f:-.686f)-.17f*air};
        // Gather the hind pair under the lens, then reach with the front
        // pair only once the last hock has passed the top bar.
        foot=foot+V3{-.074f*sign,front?.117f:.197f,front?-.103f:.327f}*bound.rail;
        foot.z+=front?.27f*bound.stretch:-.292f*bound.drive;
        foot.y+=front?.087f*bound.drive:.126f*bound.stretch;
        V3 ankle=foot+V3{.029f*sign,.227f,front?-.092f:-.15f};
        V3 hip=(front?j.chest():j.hips())+j.body.x*(sign*(front?.258f:.231f));
        V3 mid=hip+j.body.x*(.09f*sign)-j.body.y*.182f+j.body.z*(front?-.102f:.156f);
        V3 hock=hinge(mid,ankle,{sign*.64f,.054f,front?1.f:-1.f},.674f,.748f);
        return {hip,mid,hock,ankle,foot};
    }
    struct Sickle {
        V3 shoulder,elbow,wrist,edge,point;
        V3 at(float u)const {
            return wrist*((1-u)*(1-u))+edge*(2*u*(1-u))+point*(u*u);
        }
    };
    Sickle sickle(const NegativeJoints &j,float side) const {
        const float sway=std::sin(2.65f*t+1.72f*side);
        float scissor=closeSwing?smooth((strike-.171f-.047f*side)*3.96f)*(1-smooth((strike-.68f)*3.12f)):
                                .34f*attack;
        float rear=.38f*wind+.093f*investigate;
        V3 socket=j.chest()+j.body.x*(side*.239f)+j.body.y*.184f;
        V3 guard=socket+V3{(.837f+.08f*sway+rear*.34f)*side,
                            .338f+.161f*sway+.105f*shift*side+.284f*wind,.58f-.39f*wind+.114f*breath};
        V3 wrist=guard*(1-scissor)+(socket+V3{.259f*side,-.35f,1.303f})*scissor;
        V3 elbow=hinge(socket,wrist,{side,-.337f,-.874f},.698f,.787f);
        V3 hook=unit({side*(.284f-.744f*scissor),.18f-.364f*scissor,1});
        V3 blade=unit({side*(-.263f-.497f*scissor),-.922f+.45f*scissor,.442f+.46f*scissor});
        return {socket,elbow,wrist,wrist+hook*.757f+blade*.23f,wrist+blade*.936f};
    }
#include "kiln-pose.inc"
};
} // namespace dc
