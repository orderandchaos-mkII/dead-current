#pragma once
#include "sculpt.hpp"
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
    V3 hip, neck, up, front, head, aim, hand;
    HumanPose(const Actor &a, float time, bool close)
        : creep(a.creeping() ? Creep(a,time) : Creep{}), near(close), crawl(a.pose==2),
          low(a.pose==1), cautious(a.creeping()), patrol(a.faction==1) {
        const unsigned variant=(a.look>>4)&3;
        const bool warden=patrol && (variant==0 || variant==3), marsh=patrol && variant==2;
        const bool electrician=a.faction==scavFaction && variant==0, mire=a.faction==scavFaction && variant==1;
        eye=a.eye()-a.jump;
        width=warden?.235f:marsh?.216f:mire?.191f:.186f;
        walk=std::min(1.f,a.speed*.48f);
        run=clamp((a.speed-3.6f)*.38f,0.f,1.f);
        const float phase=time*(crawl?5.f:low?7.f:9.f)+(patrol?1.6f:0);
        swing=cautious ? creep.swing*.47f : std::sin(phase)*walk;
        lift=std::cos(phase)*walk;
        breath=.009f*std::sin(time*2.8f)+.015f*std::abs(swing);
        tucked=std::min(1.f,a.jump*3.f);
        hip=cautious ? V3{creep.shift,.722f-creep.sink,-.186f} : crawl ? V3{0,.224f,-.766f}
                     : V3{0,(low?.453f:.9f)-.03f*std::abs(swing),low?-.295f:-.068f-.05f*run};
        neck=cautious ? V3{creep.shift*.58f,eye-.184f+breath-.61f*creep.sink,-.065f}
                      : crawl ? V3{0,.305f+breath,-.202f} : V3{0,eye-.204f+breath,low?-.105f:-.034f};
        up=Sculpt::unit(neck-hip);
        front=Sculpt::cross({1,0,0},up);
        head=cautious ? V3{neck.x+.024f*creep.scan,eye+breath-.61f*creep.sink,.017f}
             : near ? V3{electrician?-.013f:mire?.011f:0,eye+breath-(warden?.013f:.007f),crawl?0:.018f}
             : V3{0,eye+breath,0};
        pitch=cautious ? creep.nod : clamp(a.pitch,-.62f,.64f);
        aim=cautious ? Sculpt::unit({-.58f+.25f*creep.scan,std::sin(pitch)-(patrol?.10f:.27f),.72f})
           : crawl ? Sculpt::unit({-.14f,.34f*std::sin(pitch),1}) : Sculpt::unit({-.74f,std::sin(pitch)-.29f,.56f});
        hand=neck+(cautious ? V3{.116f+.048f*creep.scan,(patrol?-.201f:-.263f)+.009f*creep.swing,.338f}
                    : V3{.121f,crawl?-.093f:near?(warden?-.279f:-.253f):-.228f,crawl?.294f:.311f});
    }
    Leg leg(float side) const {
        const float step=side*swing, height=std::max(0.f,side*lift);
        V3 socket=hip+V3{side*(near&&!crawl?.111f:width*.53f),0,0};
        if (crawl) return {socket,{side*(.219f+.14f*height),.126f+.079f*height,-1.142f+.14f*step},
                           {side*(.19f+.054f*step),.104f,-1.55f+.153f*step}};
        V3 foot{side*(width*.74f+.036f*walk+(near?.018f:0.f)),
                .104f+height*(low?.078f:.16f)+tucked*(side>0?.19f:.06f),
                side*.053f+step*(low?.14f:.237f+.074f*run)-tucked*.116f};
        if (cautious) {
            const auto contact=creep.boot(side,walk>.035f*.48f);
            foot={side*(width*.55f+.025f),.104f+contact.lift,contact.z};
        }
        const V3 d=socket-foot;
        const float flex=std::sqrt(std::max(.0025f,.418f*.418f-.25f*(d.z*d.z+d.y*d.y)));
        V3 knee=socket+d*(-.5f)+Sculpt::unit({0,-d.z,d.y})*flex+V3{side*(low?.086f:cautious?.047f:.018f),0,0};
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
        return {shoulder,elbow,hand+aim*(side>0?-.035f:.274f)+across*.037f};
    }
    float bend(V3 p) const {
        return clamp(crawl ? (p.z-hip.z)/-hip.z : (p.y-hip.y)/(eye-hip.y),0.f,1.f);
    }
    static float searchTime(int frame,int id) { return 1.4f+.55f*std::sin(frame*.077f+id*1.73f); }
};
} // namespace dc
