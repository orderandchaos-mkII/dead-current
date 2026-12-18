#pragma once
#include "vec3.hpp"
#include "creep.hpp"

namespace dc {
// Joint centres shared by the drawn actor and the first frame of a fall.
// Coordinates are metres, X to the wearer's right and Z forward.
struct HumanPose {
    struct Leg { V3 socket, knee, foot; };
    struct Arm { V3 shoulder, elbow, glove; };
    Creep creep;
    bool near, crawl, low, cautious, patrol;
    float eye, width, walk, run, swing, lift, breath, tucked, pitch;
    float struggle=0, kick=0,phone=-1;
    bool ready=false;
    // Optional presentation target for a remote player's support hand.
    bool handling=false;
    V3 guide{};
    float lateral=0,advance=1,duck=0;
    float leftPain=0,rightPain=0,phase01=0,limpWalk=0;
    static float load(int level) {
        constexpr float severity[]={0,.32f,.54f,1.f};
        return severity[level&3];
    }
    float legTime(float side) const {
        // The sound leg comes down early. Its longer contact period pays
        // for the short stance on the injured side, with some double support.
        float start=side<0 ? .5f-.155f*(rightPain-leftPain) : 0;
        float t=phase01-start;
        return t<0 ? t+1 : t;
    }
    float stance(float side) const {
        return .554f+.155f*side*(leftPain-rightPain);
    }
    V3 hip, neck, up, front, head, aim, hand;
    Grip grip=Grip::Long;
    Swing::Pose melee{};
    HumanPose(const Actor &a, float time, bool close,float held=0,Vec flinch={})
        : creep(a.creeping() ? Creep(a,time) : Creep{}), near(close), crawl(a.pose==2),
          low(a.pose==1), cautious(a.creeping()), patrol(a.faction==1) {
        struggle=held;
        ready=a.braced && !crawl && !cautious && !held;
        duck=a.crouch();
        if (ready) {
            lateral=std::sin(a.bearing*pi/127);
            advance=std::cos(a.bearing*pi/127);
        }
        if (held>0) kick=time*14.1f+std::sin(time*6.47f)*.94f;
        const unsigned variant=(a.look>>4)&3;
        const bool warden=patrol && (variant==0 || variant==3), marsh=patrol && variant==2;
        const bool electrician=a.faction==scavFaction && variant==0, mire=a.faction==scavFaction && variant==1;
        eye=a.eye()-a.jump;
        width=warden?.235f:marsh?.216f:mire?.191f:.186f;
        walk=std::min(1.f,a.speed*.48f);
        run=clamp((a.speed-3.6f)*.38f,0.f,1.f);
        const float phase=ready ? a.stride*(2*pi/64) : time*(crawl?5.f:low?7.f:9.f)+(patrol?1.6f:0);
        swing=cautious ? creep.swing*.47f : std::sin(phase)*walk;
        lift=std::cos(phase)*walk;
        breath=.009f*std::sin(time*2.8f)+.015f*std::abs(swing);
        tucked=std::min(1.f,a.jump*3.f);
        hip=cautious ? V3{creep.shift,.722f-creep.sink,-.186f} : crawl ? V3{0,.224f,-.766f}
                     : V3{0,(low?.453f:.9f)-.03f*std::abs(swing),low?-.295f:-.068f-.05f*run};
        neck=cautious ? V3{creep.shift*.58f,eye-.184f+breath-.61f*creep.sink,-.065f}
                      : crawl ? V3{0,.305f+breath,-.202f} : V3{0,eye-.204f+breath,low?-.105f:-.034f};
        if (ready) {
            hip.y=.858f-.405f*duck-.026f*std::abs(swing);
            hip.x=-lateral*.043f*walk-.023f*swing;
            hip.z=-.077f-.218f*duck-.051f*advance*run;
            neck.z=-.026f-.079f*duck+.032f*advance*run;
            neck.x=hip.x*.34f;
        }
        if (a.limp && !crawl && held<=0 && a.jump<=0) {
            phase01=a.stride/64.f;
            leftPain=load(a.limp);
            rightPain=load(a.limp>>2);
            limpWalk=clamp(a.speed*1.8f,0.f,1.f);
            const float stress=std::max(leftPain,rightPain);
            auto loadAt=[&](float side) {
                return std::sin(pi*std::min(1.f,legTime(side)/stance(side)));
            };
            const float drop=(loadAt(-1)*leftPain+loadAt(1)*rightPain)*limpWalk;
            const float lean=(leftPain-rightPain)*(.027f+.037f*limpWalk)+
                               (loadAt(1)-loadAt(-1))*.024f*limpWalk;
            hip.x+=lean;
            hip.y-=(low?.45f:1.f)*(.032f*stress+.065f*drop);
            neck.x+=lean*1.39f;
            neck.y-=.026f*stress+.088f*drop;
            neck.z+=.058f*stress+.031f*drop;
            swing=std::cos(phase01*2*pi)*limpWalk*(.86f-.58f*stress);
        }
        // A live swing drives the same joints in every uniform. Only a
        // player carries an idle grip override. Captives must keep struggling.
        const bool usingGrip=!held && (!a.faction || a.swing.frame);
        if(usingGrip) {
            grip=a.swing.grip;
            melee=a.swing.pose();
            const float torque=melee.drive+.5f*melee.follow-.52f*melee.prepare;
            neck.x-=.048f*torque;
            neck.z+=(crawl?.045f:.123f)*torque;
            if(!crawl)neck.y-=.046f*melee.drive;
        }
        neck=neck+V3{flinch.x,0,flinch.z}*(crawl?.27f:1.f);
        up=V3::unit(neck-hip);
        front=V3::cross({1,0,0},up);
        head=cautious ? V3{neck.x+.024f*creep.scan,eye+breath-.61f*creep.sink,.017f}
             : near ? V3{electrician?-.013f:mire?.011f:0,eye+breath-(warden?.013f:.007f),crawl?0:.018f}
             : V3{0,eye+breath,0};
        if (leftPain || rightPain) {
            head.x+=neck.x- (cautious ? creep.shift*.58f:0);
            head.y=neck.y+.197f;
            head.z+=.037f*std::max(leftPain,rightPain);
        }
        head=head+V3{flinch.x,0,flinch.z}*(crawl?.4f:1.4f);
        pitch=cautious ? creep.nod : clamp(a.pitch-flinch.z*1.59f,-.62f,.64f);
        aim=cautious ? V3::unit({-.58f+.25f*creep.scan,std::sin(pitch)-(patrol?.10f:.27f),.72f})
           : crawl ? V3::unit({-.14f,.34f*std::sin(pitch),1}) : V3::unit({-.74f,std::sin(pitch)-.29f,.56f});
        hand=neck+(cautious ? V3{.116f+.048f*creep.scan,(patrol?-.201f:-.263f)+.009f*creep.swing,.338f}
                    : V3{.121f,crawl?-.093f:near?(warden?-.279f:-.253f):-.228f,crawl?.294f:.311f});
        if (ready) {
            aim=V3::unit({-.134f,std::sin(pitch)-.089f*run,1});
            hand=neck+V3{.112f,-.071f-.074f*run+.11f*aim.y,.274f};
        }
        if(usingGrip) {
            float load=melee.prepare,hit=melee.drive,end=melee.follow;
            head.z+=.07f*hit;
            head.x-=.03f*hit;
            if(grip!=Grip::Long) {
                hand=neck+V3{.19f,crawl?-.08f:-.118f,.33f};
                aim=V3::unit({-.25f,std::sin(pitch)-.095f,1});
            }
            const float strike=std::clamp(hit+.25f*end,0.f,1.f);
            const V3 through{-.068f*end,(crawl?.045f:.121f)+.44f*std::sin(pitch),
                    (grip==Grip::Long?.572f:.655f)*std::cos(pitch)};
            hand=hand*(1-strike)+(neck+through)*strike+V3{.147f*load-.052f*end,.079f*load,-.139f*load};
            if(grip==Grip::Long)aim=V3::unit(aim+V3{-.24f*load,-.028f*load+.59f*hit,-1.81f*hit-.77f*end});
            if(grip==Grip::Short)aim=V3::unit(aim+V3{-.44f*hit,1.52f*hit+.43f*load,-1.04f*hit});
        }
    }
    Leg leg(float side) const {
        const float step=side*swing, height=std::max(0.f,side*lift);
        V3 socket=hip+V3{side*(near&&!crawl?.111f:width*.53f),0,0};
        if (struggle>0) {
            // Swing each thigh from its socket and kick from the knee.
            // Neither segment changes length as the two legs cross.
            float phase=kick+(side<0 ? 2.71f : 0);
            float thigh=struggle*(.14f+.69f*std::sin(phase));
            float shin=thigh-struggle*(.69f+.65f*std::sin(phase-.93f));
            const float apart=side*(.09f+.18f*std::sin(phase*.54f));
            V3 knee=socket+V3::unit({apart,-std::cos(thigh),std::sin(thigh)})*.423f;
            V3 ankle=knee+V3::unit({apart*.43f,-std::cos(shin),std::sin(shin)})*.414f;
            return {socket,knee,ankle};
        }
        if (crawl) return {socket,{side*(.219f+.14f*height),.126f+.079f*height,-1.142f+.14f*step},
                           {side*(.19f+.054f*step),.104f,-1.55f+.153f*step}};
        V3 foot{side*(width*.74f+.036f*walk+(near?.018f:0.f)),
                .104f+height*(low?.078f:.16f)+tucked*(side>0?.19f:.06f),
                side*.053f+step*(low?.14f:.237f+.074f*run)-tucked*.116f};
        if (cautious) {
            const auto contact=creep.boot(side,walk>.035f*.48f);
            foot={side*(width*.55f+.025f),.104f+contact.lift,contact.z};
        }
        if (leftPain || rightPain) {
            const float pain=side>0 ? rightPain:leftPain;
            const float t=legTime(side), plant=stance(side);
            const float u=clamp((t-plant)/(1-plant),0.f,1.f);
            const float swingArc=4*u*(1-u);
            const float length=low?.78f:cautious?creep.length:1.16f;
            // The planted foot recedes by actual distance travelled. A
            // broken leg skims the ground and arcs out from the hip.
            foot.z=(low?-.13f:-.065f)+length*(plant*.5f-t+u*u*(3-2*u))*limpWalk;
            foot.y=.104f+swingArc*swingArc*((low?.059f:.106f)*(1-.78f*pain))*limpWalk;
            foot.x+=side*pain*(.021f+.047f*swingArc*limpWalk);
        }
        if (ready) {
            // Shorten the inward half of a side step to keep the boots
            // apart. The pelvis follows the planted leg while the head
            // stays oriented towards the contact.
            float travel=leftPain || rightPain ? foot.z+(low?.13f:.065f) :
                         step*(.257f+.064f*run-.097f*duck);
            foot.x+=side*std::max(-.085f,lateral*travel*side*.73f);
            foot.z=side*.061f-.11f*duck+advance*travel;
        }
        const V3 d=socket-foot;
        const float flex=std::sqrt(std::max(.0025f,.418f*.418f-.25f*(d.z*d.z+d.y*d.y+(ready?d.x*d.x:0))));
        V3 knee=socket+d*(-.5f)+V3::unit({0,-d.z,d.y})*flex+V3{side*(low?.086f:cautious?.047f:.018f),0,0};
        if (ready) {
            knee.x+=lateral*.042f*walk;
            knee.x+=side*((.018f+.068f*duck)-(low?.086f:.018f));
        }
        return {socket,knee,foot};
    }
    Arm arm(float side) const {
        const V3 across{side,0,0};
        V3 shoulder=neck+up*-.051f+across*width;
        if (near && !crawl) shoulder=shoulder+up*(side*.018f)+front*(side*-.014f);
        V3 elbow=crawl ? V3{side*.33f,.132f,-.052f+side*.049f*swing}
                       : V3{side*(width+.101f),neck.y-.338f+side*swing*.035f,neck.z+.094f};
        if (cautious) {
            shoulder.z-=side*(.026f*creep.swing+.049f*creep.scan);
            elbow.x+=neck.x-side*.027f;
            elbow.z+=.043f-side*.033f*creep.swing;
        }
        if (ready) elbow=neck+V3{side*(width+.055f),-.285f-.049f*run,side>0?.036f:.218f};
        V3 glove=hand+aim*(side>0?-.035f:.274f)+across*.037f;
        if(handling || phone>=0 || grip!=Grip::Long || melee.prepare || melee.drive || melee.follow) {
            const float turn=melee.drive-.52f*melee.prepare;
            shoulder.z+=side*.079f*turn;
            if(grip!=Grip::Long) {
                glove=side>0 ? hand : neck+V3{-.236f,-.045f+.082f*melee.prepare,
                                              .341f+.065f*melee.prepare-.142f*melee.drive};
            }
            if(handling)glove=side>0 ? hand : guide;
            if(phone>=0) {
                const V3 ear=head+V3{.212f,-.112f,.055f};
                const V3 reach=shoulder+V3{-.058f,-.088f,.559f};
                glove=side>0?reach*(1-phone)+ear*phone:shoulder+V3{-.085f,-.54f,.137f};
            }
            // Two bones, one wrist target. The elbow travels in the outward
            // plane, including when a miss carries the hand across the chest.
            V3 d=glove-shoulder;
            float length=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
            V3 axis=V3::unit(d);
            length=std::min(.642f,length);
            glove=shoulder+axis*length;
            V3 pole={side*(.43f+.56f*melee.prepare),crawl?-.18f:-1.f,-.18f};
            auto bend=V3::unit(V3::cross(axis,V3::cross(pole,axis)));
            elbow=shoulder+axis*(.5f*length)+bend*std::sqrt(.327f*.327f-.25f*length*length);
            if(crawl)elbow.y=std::max(.091f,elbow.y);
        }
        return {shoulder,elbow,glove};
    }
    float bend(V3 p) const {
        return clamp(crawl ? (p.z-hip.z)/-hip.z : (p.y-hip.y)/(eye-hip.y),0.f,1.f);
    }
    static float searchTime(int frame,int id) { return 1.4f+.55f*std::sin(frame*.077f+id*1.73f); }
};
} // namespace dc
