#pragma once
// Offline choreography. Only set the same pose controls the renderer reads
// in a raid. No retargeting, frame interpolation of images or proxy meshes.
#include "archive.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace dc {
void undertideStudy(Renderer &,const Haunting &,float,int);
void visitorStudy(Renderer &,const Actor &,float time,float attention);

namespace turntable {
constexpr int fps=30;
enum Group { Horror, Militia, Raider };
enum Tint { Pink, Teal, Blue, Acid };
struct Subject {
    const char *slug, *label;
    Group group;
    int style;                 // -4..-1 Hollow, 9..20 folio, 0..7 field loadout
    Tint tint;
    float angle;               // three-quarter view for the animated pane
    constexpr int length()const{return (group==Horror?18:24)*fps;}
};
constexpr Subject roster[]={
    {"rasp","Rasp",Horror,-4,Acid,.48f},
    {"venin","Venin",Horror,-3,Pink,.44f},
    {"halo","Halo",Horror,-2,Blue,.22f},
    {"canker","Canker",Horror,-1,Teal,.37f},
    {"choir","The Choir",Horror,9,Pink,.23f},
    {"undertide","Undertide",Horror,10,Teal,.39f},
    {"caller","Night Operator",Horror,18,Acid,.34f},
    {"listener","The Listener",Horror,11,Blue,.36f},
    {"hart","Relay Hart",Horror,12,Pink,.85f},
    {"porter","Lost Property Man",Horror,13,Teal,.3f},
    {"bell","Night Bell",Horror,14,Acid,.36f},
    {"moth","Transformer Moth",Horror,16,Blue,.37f},
    {"toll","Toll Collector",Horror,17,Teal,.42f},
    {"negative","The Negative",Horror,19,Pink,.34f},
    {"kiln","Kiln Ox",Horror,20,Blue,.75f},
    {"warden","Warden",Militia,1,Acid,.48f},
    {"constable","Constable",Militia,2,Pink,.49f},
    {"marsh-patrol","Marsh Patrol",Militia,3,Blue,.43f},
    {"courier","Courier",Raider,0,Teal,.45f},
    {"lamplighter","Lamplighter",Raider,4,Acid,.42f},
    {"mire-runner","Mire Runner",Raider,5,Blue,.51f},
    {"switchback","Switchback",Raider,6,Pink,.47f},
    {"linekeeper","Linekeeper",Raider,7,Teal,.44f}
};
constexpr const char *sections[]={"Horrors","Militia","Raiders"};
constexpr const char *swatches[]={"Pale pink","Teal","Electric blue","Acid green"};
constexpr int count=sizeof(roster)/sizeof(roster[0]);
struct Beat {
    int from,until;
    const char *label;
    float angle=0;
    float mix(int f) const {return (f-from)/float(until-from);}
};
inline float ease(float k) {k=std::clamp(k,0.f,1.f);return k*k*(3-2*k);}
inline int stride(float cycles) {return int(cycles*64)&63;}

// Sample every authored motion at 30 Hz, then the additional field poses.
// Blend joints before skinning at the three transitions within the same rig.
inline Beat human(Renderer &r,int outfit,int f) {
    constexpr Beat clips[]={{0,96,"Idle"},{96,156,"Walk"},{156,216,"Crouch"},
        {216,300,"Search"},{300,354,"Creep"},{354,405,"Sprint"},{405,453,"Take cover"},
        {453,513,"Prone crawl"},{513,564,"Left leg limp"},{564,615,"Right leg limp"},
        {615,660,"Jump"},{660,720,"Stock strike"}};
    int i=0;
    while(f>=clips[i].until)++i;
    Beat beat=clips[i];
    const int frame=f-beat.from;
    const float t=frame/float(fps),u=beat.mix(f);
    constexpr uint8_t gear[]={7,0,16,32,5,22,36,55};
    Actor a{};
    a.look=gear[outfit];a.hp=100;
    a.faction=!outfit?0:outfit<4?1:scavFaction;
    a.yaw=pi;
    if(i<4) {
        V3 joints[104]{};
        auto &bank=r.motions;
        if(!bank.sample(Motion(i),t,0,joints))throw std::runtime_error("Motion bank");
        constexpr int transition=8;
        if(i && frame<transition) {
            V3 prior[104]{};
            bank.sample(Motion(i-1),t,0,prior);
            float w=ease(frame/float(transition));
            for(int j=0;j<104;++j)joints[j]=prior[j]*(1-w)+joints[j]*w;
        }
        if(!bank.skin(r.data,a.costume(),joints,{}))throw std::runtime_error("Outfit skinning");
        return beat;
    }
    if(i==4) {
        a.speed=1.03f;a.stride=uint8_t(stride(t/a.strideLength()));
        if(outfit)a.look|=listeningWalk;
        else {a.pose=1;a.speed=1.56f;beat.label="Low walk";}
    } else if(i==5) {
        a.speed=6.2f*ease(frame/6.f)*ease((beat.until-f)/7.f);
    }
    else if(i==6) {
        a.braced=true;
        a.duck=ease(4*u)*ease(4-4*u);
        a.lean=.216f*std::sin(u*pi);
        a.pitch=-.14f*a.duck;
    } else if(i==7) {
        a.pose=2;a.speed=1.12f;
    } else if(i==8 || i==9) {
        // The network stores the injury in two bits per leg. Release
        // the load on one side before shifting it onto the other.
        int edge=std::min(frame,beat.until-f-1);
        a.limp=uint8_t(std::min(3,1+edge/2)<<(i==8?0:2));
        a.speed=1.84f;
        a.stride=uint8_t(stride(2*u));
    } else if(i==10) {
        // Match the untrained take-off and semi-implicit 60 Hz fall.
        int n=2*std::max(0,frame-9);
        a.jump=std::max(0.f,3.9f*tick*n-13.f*tick*tick*n*(n+1)*.5f);
    } else {
        if(outfit)beat.label="Rifle bash";
        a.swing.grip=Grip::Long;
        int age=frame%30*2;
        if(age<a.swing.rule().finish)a.swing.frame=uint8_t(age);
    }
    r.human(a,t,{0,3});
    // Keep the tuck and stride at full amplitude. Suppress root travel
    // on the spot, leaving enough lift for foot clearance to read.
    if(a.jump>0)for(auto &v:r.data)v.p.y-=.72f*a.jump;
    return beat;
}

// Close the cycle for the independent breathing, feelers and cloth waves.
// Round the two turns over eight frames on either side. Action clocks and
// foot phases always run forwards, including through both turns.
inline float ambientFrame(int f) {
    float d=std::abs(f-240.f);
    d=std::min(d,540-d);
    if(d<8)d=4+d*d/16;
    else if(d>262)d=266-(270-d)*(270-d)/16;
    return 240-d;
}

inline Beat nest(Renderer &r,int kind,int f) {
    constexpr const char *strikes[]={"Pounce","Spit","Discharge","Retch"};
    constexpr Beat phases[]={{0,67,"Idle"},{67,149,"Walk"},{149,209,"Forage"},
        {209,281,"Listen"},{281,320,"Challenge"},{320,380,"Chase"},{380,505,"Attack"},{505,540,"Recover"}};
    int n=0;
    while(f>=phases[n].until)++n;
    Beat b=phases[n];
    float u=b.mix(f);
    const auto &gait=gaitTable[kind];
    Actor a{};
    a.faction=2;a.hp=250;a.yaw=pi;a.look=uint8_t(kind<<4);
    if(n==1 || n==5) {
        const float speed=n==1?gait.roam:gait.chase, ramp=n==1?8.f:10.f;
        a.speed=speed*ease(ramp*u)*ease(ramp*(1-u));
        // Even at rest the six feet use the last stride phase. Integrate
        // the smoothstep speed ramps and stop on a whole gait cycle.
        const float v=std::min(u,1-u),x=ramp*v,span=1-1/ramp;
        const float area=x<1?x*x*x*(1-.5f*x)/ramp:v-.5f/ramp;
        const float cycles=std::round(speed*(b.until-b.from)*span/(fps*gait.stride));
        a.stride=uint8_t(stride(cycles*(u<.5f?area/span:1-area/span)+.5f/64));
    }
    if(n==2)a.animate(Gesture::Forage,u);
    if(n==3) {a.animate(Gesture::Listen,u);a.look|=orienting;a.glance=int8_t(71*std::sin(2*pi*u));}
    if(n>=4 && n<7)a.look|=quarrySeen;
    if(n==4)a.animate(Gesture::Challenge,u);
    if(n==6) {
        b.label=strikes[kind];
        // Start both attacks on tick zero. A half-frame offset skips
        // the first part of Canker's opening throat contraction.
        int age=2*((f-b.from)%63);
        const int wind=tellTicks[kind],rush=kind==Rasp?31:24;
        if(age<wind)a.animate(Gesture::Coil,float(age)/wind);
        else if((age-=wind)<rush) {
            float h=float(age)/rush;
            a.animate(Gesture::Strike,h);
            if(!kind)a.jump=.59f*4*h*(1-h);
        } else if(age<rush+37)a.animate(Gesture::Land,(age-rush)/37.f);
    }
    r.hollow(a,1.91f+ambientFrame(f)/fps,{0,3},nullptr);
    return b;
}

inline Beat visitorPose(Renderer &r,int id,int f) {
    const int index=visitorIndex(id);
    const auto k=Visitor(index);
    const auto &spec=profile(k);
    constexpr const char *names[]={"Signal lock","Pressure wave","Gore","Double strike",
                                  "Toll","Dive","Punch","Exposure","Ram"};
    constexpr Beat clips[]={{0,65,"Idle"},{65,161,"Walk"},{161,237,"Investigate"},
        {237,274,"Threat"},{274,336,"Pursuit"},{336,540,"Attack"}};
    int i=0;
    while(f>=clips[i].until)++i;
    Beat b=clips[i];
    float ambient=ambientFrame(f);
    if(k==Visitor::Moth) {
        // Keep the wing tips trailing during flight, pursuit and both
        // dives. Reverse only while perched, with 270 frames each way.
        auto turn=[f](int at) {
            float d=f-at;
            return d<-8?0.f:d>8?2*d:(d+8)*(d+8)/16;
        };
        ambient=-f+turn(55)-turn(165)+turn(270)-turn(380)+turn(440)-turn(490);
    }
    const float u=b.mix(f),t=1.73f+ambient/fps;
    const int frame=f-b.from,span=b.until-b.from;
    const int edge=std::min(frame,span-frame);
    // Listen raises the head immediately in the raid. Ease in and out
    // of that pose when the adjacent beat is a walk, threat or strike.
    const float attention=i==2 || i==4?ease(edge/8.f):1.f;
    Actor a{};
    a.faction=2;a.hp=255;a.look=uint8_t(8|(index<<4));a.yaw=pi;
    a.focusHeight=id==20?0:8;
    if(id==13)a.look|=1;
    if(i==1 || i==4) {
        const float speed=i==1?spec.pace:spec.charge;
        constexpr float ramp=12;
        const float q=std::min(1.f,edge/ramp),blend=ease(q);
        // Integrate the speed ramp so the feet also slow to a stop.
        float travel=edge<ramp?edge*q*q*(1-.5f*q):edge-ramp*.5f;
        if(frame>span/2)travel=span-ramp-travel;
        a.speed=speed*blend;
        a.stride=uint8_t(k==Visitor::Moth?63*blend:stride(travel*speed/(fps*spec.stride)));
        if(k==Visitor::Moth && i==1)b.label="Flight";
        if(k==Visitor::Kiln)a.focusHeight=int8_t((i==1?12:24)*blend+.5f);
        if(i==4)a.animate(Gesture::Listen,u);
    } else if(i==2) {
        a.glance=int8_t(68*attention*std::sin(2*pi*u));
        a.animate(Gesture::Listen,u);
    } else if(i==3)a.animate(Gesture::Challenge,frame/float(span-1));
    else if(i==5) {
        int age=frame*2;
        const int swing=k==Visitor::Porter?threat::porter::finish:spec.rush;
        const int cycle=spec.wind+swing+spec.recovery;
        // Only start a second strike when there is room for it to settle.
        const bool second=age>=cycle && cycle<=span;
        if(second)age-=span;
        if(k==Visitor::Negative && f>=438)a.look|=1;
        if(age<0)b.label=k==Visitor::Kiln?"Vent":"Recover";
        else if(age<spec.wind) {b.label="Wind-up";a.animate(Gesture::Coil,float(age)/spec.wind);}
        else if((age-=spec.wind)<swing) {
            b.label=names[index];
            if(k==Visitor::Negative && f>=438)b.label="Rake";
            float s=float(age)/swing,h=std::min(1.f,s*1.15f);
            a.animate(Gesture::Strike,s);
            if(k==Visitor::Kiln)a.focusHeight=int8_t(-1-std::round(s*126));
            a.jump=4*h*(1-h)*visitorArc(k,false);
            if(k==Visitor::Porter) {
                a.focusHeight=int8_t(age);a.jump=threat::porter::rise(age);
                if(age>=threat::porter::crouch)b.label="Slam";
            }
        } else if((age-=swing)<spec.recovery) {
            a.animate(Gesture::Land,float(age)/spec.recovery);
            if(k==Visitor::Kiln && second)a.look|=2;
            if(k==Visitor::Kiln)a.focusHeight=int8_t(-1-std::round(126.f*age/spec.recovery));
            b.label=k==Visitor::Kiln?(a.look&2?"Quench":"Vent"):"Recover";
        } else b.label=k==Visitor::Kiln?"Quench":"Idle";
    }
    visitorStudy(r,a,t,attention);
    return b;
}

inline Beat choir(App &app,int f) {
    using C=Choir;
    constexpr Beat clips[]={{0,68,"Rest"},{68,94,"Wake"},{94,166,"Roam"},{166,238,"Hunt"},
        {238,254,"Draw breath"},{254,277,"Rush"},{277,345,"Winded"},{345,358,"Swipe"},
        {358,411,"Hold"},{411,429,"Throw"},{429,512,"Recover"},{512,540,"Rest"}};
    // Keep the masks awake for both walking speeds. Roam and Hunt share
    // the same body shape but changing sleep would snap all seven faces.
    constexpr C::Stage actions[]={C::Waiting,C::Stare,C::Hunt,C::Hunt,C::Gather,C::Rush,
        C::Winded,C::Swipe,C::Hold,C::Toss,C::Recover,C::Stare};
    int i=0;
    while(f>=clips[i].until)++i;
    Beat b=clips[i];
    auto &g=app.game;
    g.haunt={};g.choir={};
    auto &c=g.choir;
    g.time=600+int(std::round(2*ambientFrame(f)));
    c.health=C::strength;
    c.stage=actions[i];
    int age=2*(f-b.from);
    if(i) {c.prior=actions[i-1];c.priorAge=uint8_t(2*(b.from-clips[i-1].from));}
    if(i==10)age+=int((C::respite-2*(b.until-b.from))*ease(b.mix(f)));
    if(i==1 || i==11) {
        // Use every source tick in the deep bow (26..38). After the
        // recovery, fold the masks away through the same greeting pose.
        int frame=i==1?f-b.from:b.from+25-f;
        age=std::clamp(std::min(2*frame,frame+13),0,38);
    }
    if(i==11) {
        c.prior=C::Quiet;
        if(!age)c.stage=C::Waiting;
    }
    c.since=uint16_t(g.time-age);
    // Give the delayed outer masks time to finish each phrase.
    if(f>=94 && f<484) {
        int phrase=(f-94)/30;
        c.callAt=uint16_t(g.time-2*((f-94)%30));
        c.solo=int8_t(Haunting::voice(phrase*38));
    }
    if(i==2 || i==3) {
        const float run=ease((f-160)/12.f);
        const float walk=ease((f-94)/7.f)*ease((238-f)/7.f);
        c.pace=uint8_t((122+133*run)*walk);
        const int elapsed=f-94;
        c.gait=uint16_t(1246*elapsed+1342*std::max(0,f-166));
    }
    if(i==5) {
        c.pace=uint8_t(255*ease((f-254)/4.f)*ease((277-f)/4.f));
        c.gait=uint16_t(5702*(f-254));
    }
    const float lock=ease((f-166)/8.f)*ease((429-f)/8.f);
    g.haunt.voices={int16_t(std::sin(8*pi*f/540)*3691),-18,uint8_t(255*lock)};
    app.scene.horrors(g,{0,4});
    return b;
}

inline Beat diver(Renderer &r,int f) {
    using H=Haunting;
    constexpr Beat clips[]={{0,73,"Idle"},{73,155,"Stalk"},{155,220,"Track"},
        {220,314,"Pursuit"},{314,338,"Leap"},{338,390,"Bite"},{390,425,"Spit"},
        {425,449,"Leap"},{449,501,"Bite"},{501,540,"Recover"}};
    int i=0;
    while(f>=clips[i].until)++i;
    Beat b=clips[i];
    H h{};
    const int age=300+2*f;
    h.breachAt=0;
    if(i==1||i==3) {
        h.pace=uint8_t((i==1?139:255)*ease(10*b.mix(f))*ease(10-10*b.mix(f)));
        h.gait=uint16_t((i==1?1375:3172)*f);
    }
    const float track=ease((f-155)/8.f)*ease((220-f)/8.f);
    const float lock=ease((f-155)/8.f)*ease((501-f)/8.f);
    h.diver={int16_t(std::sin(10*pi*f/540)*(1777+3887*track)),-18,uint8_t(255*lock)};
    if(i>=4) {
        h.leapAt=uint16_t(300+2*(i<7?314:425));
        // The study plants the shell at the origin. Leave a lip's length
        // to the contact point so the closing jaw stays in front of it.
        h.aimZ=int16_t(std::lround(H::lip*100));
        if(i==5||i==6)h.captive=0;
    }
    undertideStudy(r,h,2.44f+ambientFrame(f)/fps,age);
    return b;
}

inline Beat pose(App &app,const Subject &s,int f) {
    auto &r=app.scene;
    r.data.clear();
    Beat b=s.group!=Horror?human(r,s.style,f):s.style<0?nest(r,s.style+4,f):
           s.style==9?choir(app,f):s.style==10?diver(r,f):visitorPose(r,s.style,f);
    if(r.data.empty() || r.data.size()%3)throw std::runtime_error(string("Missing pose for ")+s.slug);
    b.angle=-s.angle;
    // Ease towards profile to show the low crawl and weapon clearance.
    if(s.group!=Horror) {
        b.angle-=.105f*ease((f-448)/10.f)*ease((519-f)/10.f);
        b.angle-=.33f*ease((f-650)/12.f)*ease((719-f)/12.f);
    }
    return b;
}
} // namespace turntable
} // namespace dc
