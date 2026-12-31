#include "hollow.hpp"

namespace dc {
namespace {
using P=HollowRagdoll::Point;
float dot(P a,P b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
float span(P p) { return std::sqrt(dot(p,p)); }
P unit(P p) { return p*(1.f/std::max(.00001f,span(p))); }
float ease(float x) { x=clamp(x,0.f,1.f);return x*x*(3-2*x); }
float fract(float x) { return x-std::floor(x); }
float pulseAt(float u,float peak) { return ease(u/peak)*ease((1-u)/(1-peak)); }
// Hold each glance, then move in a short saccade. Independent small
// corrections fade out once all eyes have acquired the same subject.
float glance(float t,float seed) {
    const float n=std::floor(t);
    auto pick=[&](float j){return std::sin(11.18f*std::sin((j+seed)*2.1f)+j*1.63f);};
    return pick(n)+(pick(n+1)-pick(n))*ease((t-n-.864f)/.136f);
}
}

float blinkDelay(int n) {
    constexpr float delay[]{0,.136f,.240f,.320f,.380f,.424f,.456f};
    return delay[clamp(n,0,6)];
}
float eyeOpen(float seconds,int index,int count,float seed) {
    // Reconstruct the event from raid time instead of consuming a random
    // number each draw. Frames can be skipped and observers can join late.
    const float clock=seconds+seed*1.755f;
    const int epoch=int(std::floor(clock/3.85f));
    const float local=clock-epoch*3.85f;
    auto random=[&](int slot) {
        uint32_t x=uint32_t(epoch)*0x945abcd1u+uint32_t(int(seed*8671))*0x713b31afu+uint32_t(slot)*0x9311b62bu;
        x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; x^=x>>16;
        return float(x>>8)/16777216.f;
    };
    const int first=int(random(1)*count);
    const int cw=(index+count-first)%count;
    const int d=std::min(cw,count-cw);
    // Left and right fronts vary independently, but retain diminishing
    // gaps. The final eye waits for the slower neighbour on even rings.
    const float tempo=.78f+.61f*random(2);
    const float drift=.10f*(random(3)-.5f);
    const float offset=(2*cw==count ? std::abs(drift) : (cw*2<count?drift:-drift));
    const float age=local-(.12f+2.38f*random(4))-blinkDelay(d)*tempo*(1+offset);
    const float closing=.046f+.044f*random(10+index);
    const float release=closing+.01f+.034f*random(30+index);
    const float opening=.077f+.101f*random(50+index);
    const float seal=ease(age/closing)*(1-ease((age-release)/opening));
    // Sometimes a single eyelid tests the air, recovers incompletely
    // and twitches a second time. These never shut the full cluster.
    const float tic=local-3.52f*random(70+index);
    const float twitch=random(90+index)<.26f ?
        .65f*pulseAt(tic/.115f,.38f)+.23f*pulseAt((tic-.134f)/.126f,.24f) : 0.f;
    return 1-std::max(seal,twitch);
}

HollowRagdoll::Gait::Gait(const Actor &a,float t) {
    kind=hollow(a);
    bound=leap::pose(a);
    origin=a.view();
    seed=a.rhythm*.761f+kind*.899f;
    time=t;
    yaw=a.yaw;
    stride=gaitTable[kind].stride;
    phase=a.stride/64.f;
    const float foot=phase*2*pi;
    const float u=a.progress();
    const auto act=a.action();
    // Translation during a vault isn't walking. Keep all support legs
    // planted during compression and let the launch pose release them.
    speed=a.leap?bound.stride:clamp(a.speed/gaitTable[kind].chase,0.f,1.f);
    sag=(a.look&2) ? 1.f : 0;
    focus=(a.look&quarrySeen)?1.f:(a.look&orienting)?.69f:0.f;
    listen=act==Gesture::Listen?pulseAt(u,.21f):0;
    challenge=act==Gesture::Challenge?pulseAt(u,.43f):0;
    charge=act==Gesture::Coil ? ease(u) : act==Gesture::Strike ? ease(1-u*4.8f) : 0;
    if(kind==Rasp && act==Gesture::Coil)charge=ease(u*1.48f)*(1-.86f*ease((u-.81f)*5.26f));
    if(kind==Rasp && act==Gesture::Strike)charge*=.14f;
    forage=act==Gesture::Forage ? pulseAt(u,.35f) : 0;
    spring=act==Gesture::Strike && kind==Rasp ? pulseAt(u,.47f) : 0;
    airborne=a.jump;
    land=act==Gesture::Land ? pulseAt(u,.28f) : 0;
    snap=act==Gesture::Ram ? pulseAt(u,.17f) :
         act==Gesture::Strike ? (kind==Rasp ? spring : ease(u*4.6f)*ease((1-u)*1.78f)) : 0;
    float beat=t*array<float,4>{3.55f,2.83f,2.06f,1.94f}[kind]+seed;
    breath=std::sin(beat+.26f*std::sin(beat-.78f));
    pulse=std::sin(beat*2.17f+.3f*std::cos(beat)+.66f);
    // Tilt under load. Canker heaves from below, Halo rises clear of its
    // crown. Rasp shifts weight aft and Venin braces on the full side.
    const float carry=charge*array<float,4>{-.245f,-.097f,.164f,-.121f}[kind];
    const float motion=speed*(1-bound.fold)*(1-spring)*(act==Gesture::Strike ? .18f : 1.f);
    strain=0;
    if (kind==Canker && act==Gesture::Coil) {
        // The constrictions are keyed to the three glottal closures in
        // the Canker recording, including the shorter last recovery.
        for (float beatAt:{-.025f,.313f,.679f})
            strain+=pulseAt((u*tellTicks[kind]/60.f-beatAt)/.237f,.33f);
    }
    const float rock=.018f*breath+.077f*motion*std::sin(foot-.83f);
    sway=rock+.067f*listen-.062f*challenge+charge*(kind==Venin?.146f:-.053f)+.07f*strain;
    const float down=forage*.22f+sag*.205f+land*.19f;
    lift=.03f*breath+motion*.077f*std::sin(2*foot-.77f)+.083f*listen+.095f*challenge+
         carry-down+.091f*strain+.043f*snap;
    lunge=.18f*challenge-.125f*charge+.244f*snap-.066f*listen+.116f*forage+.014f*pulse;
    // A fence leap never borrows the attack telegraph. Drive the six
    // joints from the loaded side of each animal's own gait.
    const float load=bound.gather,thrust=bound.drive,catchStep=bound.land;
    const float pull=bound.fold,reach=bound.stretch;
    // Eye mass pitches only after the legs catch the weight. Large
    // animals have more overrun and less spring back to full height.
    const float drag=bound.follow,release=bound.rebound;
    float tilt=0;
    if(a.leap)switch(kind) {
    case Rasp:
        lift+=-.342f*load+.081f*thrust-.267f*catchStep+.067f*release;
        tilt=-.23f*thrust+.27f*reach+.17f*drag-.039f*release;
        break;
    case Venin:
        sway+=.156f*load-.17f*pull+.122f*drag-.044f*release;
        lift+=-.269f*load-.213f*catchStep+.052f*release;
        tilt=.13f*pull-.134f*load;
        break;
    case Halo:
        lift+=.064f*pull-.142f*load-.117f*catchStep+.043f*release;
        tilt=-.145f*pull+.097f*reach+.103f*drag;
        break;
    case Canker:
        lift+=-.436f*load-.351f*catchStep-.082f*drag+.085f*thrust+.034f*release;
        tilt=.16f*load-.155f*thrust+.232f*drag-.041f*release;
        break;
    }
    height=1.48f+lift+airborne;
    scan=a.glance/127.f;
    pitch=a.focusHeight/127.f;
    float lean=tilt+.09f*motion+.295f*forage+.21f*sag+.073f*land+.071f*snap-
               .154f*challenge-.229f*pitch-.22f*charge*(kind==Halo?1.f:-.5f)+.031f*breath;
    const float pan=focus*scan*.33f+(1-focus)*(.047f*pulse+.16f*forage*std::sin(beat*1.33f));
    const float bank=sway*1.42f+.053f*scan+.09f*sag*std::sin(beat*5);
    auto orient=[&](P axis) {
        const Vec f=front(yaw+pan), x=right(yaw+pan);
        const float dx=axis.x*std::cos(bank)-axis.y*std::sin(bank);
        const float dy=axis.y*std::cos(bank)+axis.x*std::sin(bank);
        const float dz=axis.z*std::cos(lean)+dy*std::sin(lean);
        return P{dx*x.x+dz*f.x,dy*std::cos(lean)-axis.z*std::sin(lean),dx*x.z+dz*f.z};
    };
    // A bound already moves the centre of mass. Adding a second lunge
    // here made a vertical jump drift and a flying body change speed.
    const Vec p=a.leap?origin:origin+right(yaw)*sway+front(yaw)*lunge;
    frame={{p.x,height,p.z},orient({1,0,0}),orient({0,1,0}),orient({0,0,1})};
}
P HollowRagdoll::Gait::local(P scene) const {
    const auto p=scene-frame.center;
    return {dot(p,frame.side),dot(p,frame.up),dot(p,frame.facing)};
}
P HollowRagdoll::Gait::socket(int j) const {
    const float theta=angle(j);
    float spread=1.f+.014f*breath+.116f*challenge-.086f*charge+.067f*snap-.044f*sag;
    return {.505f*std::cos(theta)*spread,.544f*std::sin(theta)*spread,0};
}
// Shared by the rendered anatomy and the authoritative shot trace.
float HollowRagdoll::Gait::toothLength(int j,float side) const {
    const float worn=.5f+.5f*std::sin(j*5.17f+side*1.24f);
    return .097f+.07f*worn+.034f*charge;
}
float HollowRagdoll::Gait::bladderPulse(float hand) const {
    return 1.f+.078f*std::sin(4*time+hand)+(.18f+.124f*hand)*charge-(.37f-.102f*hand)*snap;
}
P HollowRagdoll::Gait::sac(float hand,float size) const {
    return {hand*(.637f+.064f*charge),-.454f-.073f*size,.116f+.103f*snap};
}
float HollowRagdoll::Gait::vaneAngle(float u) const {
    return .18f+u*(1.267f+.088f*charge-.174f*snap);
}
P HollowRagdoll::Gait::vane(float hand,float u) const {
    const float theta=vaneAngle(u);
    return {hand*.966f*std::cos(theta),.33f+1.106f*std::sin(theta),
            .039f+.048f*std::sin(4*u)+u*(.174f*snap-.131f*charge)};
}
P HollowRagdoll::Gait::chin() const {
    return {0,-.918f+.049f*std::sin(time*2)-.108f*challenge+.118f*snap+.09f*strain,.165f+.088f*snap};
}
Vec HollowRagdoll::Gait::pupil(int j) const {
    const float look=1-focus;
    const float theta=angle(j);
    const float t=time*1.34f+seed-.032f*(j%4);
    const float x=scan*.89f-.12f*focus*std::cos(theta)+look*(.72f*glance(t,seed)+.17f*std::sin(j+t));
    const float y=pitch*.81f-.093f*focus*std::sin(theta)+look*(.44f*glance(t*.73f,seed+2)-.39f*forage);
    return {clamp(x,-1.f,1.f),clamp(y,-1.f,1.f)};
}
float HollowRagdoll::Gait::lid(int j) const {
    float blink=eyeOpen(time,j,rim,seed);
    blink+=ease(challenge*3)*(1-blink);
    return blink*(1-.73f*sag)*(.79f+.14f*focus+.07f*std::sin(j+time*2.f)+.2f*challenge);
}

array<P,HollowRagdoll::joints> HollowRagdoll::Gait::limb(int j) const {
    return plant(j,nullptr);
}
array<P,HollowRagdoll::joints> HollowRagdoll::Gait::plant(int j,const WorldState *world) const {
    const float sign=j%2 ? 1.f:-1.f;
    const float tier=j/2-1.f, outer=std::abs(tier);
    // Reciprocal tripods at speed. At a walk the rear foot releases
    // before the forefoot. The stance travels back exactly one world
    // metre per metre moved. Only the swing interpolates forward.
    float u=fract(phase+((j+j/2)%2)*.5f+.073f*tier*(1-speed));
    float swing=clamp((u-.592f)/.408f,0.f,1.f);
    float liftFoot=std::sin(pi*swing);
    liftFoot=liftFoot*liftFoot*clamp(speed*5,0.f,1.f);
    float travel=(.296f-u+ease(swing))*stride;
    float tuck=spring*(.72f+.28f*tier);
    // Lead and trailing tripods fold on different beats. Keep toe targets
    // in world space, then solve the real knee and ankle lengths below.
    // Front pair leaves first and probes for the floor while the rear
    // pair still trails. Venin bears weight on opposite sides instead.
    const float lead=kind==Venin?sign:tier;
    const float air=bound.fold;
    float rake=0;
    if(air>0)switch(kind) {
    case Rasp:
        tuck+=air*(.75f+.24f*tier);
        rake=-.31f*bound.drive+.236f*bound.stretch;
        break;
    case Venin:
        tuck+=air*(.77f+.21f*sign);
        rake=sign*.163f*air;
        break;
    case Halo:
        tuck+=air;
        rake=-.53f*tier*air;
        break;
    case Canker:
        tuck+=air*(.59f+.18f*tier);
        rake=-.18f*bound.drive+.19f*tier*bound.stretch;
        break;
    }
    // Fold the trailing feet directly under the abdomen until the rear
    // pair has cleared the fence. A wall allows a much longer stride.
    if(kind!=Halo) {
        // Open the leading claws while the hind pair is still sweeping
        // under. Keep the last pair back until it clears the top rail.
        rake+=(lead>0?.285f:.118f)*bound.stretch-(lead<0?.161f:.041f)*bound.drive;
        rake+=.083f*sign*(bound.drive-bound.stretch);
    }
    const float reach=(1.042f-.304f*outer)+.075f*liftFoot-.203f*tuck-.11f*bound.rail;
    const float step=tier*(.925f-.29f*bound.rail)+travel*(1-tuck)+.15f+.287f*tuck*tier+rake;
    Vec where=origin+right(yaw)*(reach*sign)+front(yaw)*step;
    float ground=0;
    if (world) ground=clamp(elevation(where,*world)-elevation(origin,*world),-.36f,.36f)*(1-air);
    const float lag=(kind==Halo?.039f:.125f)*std::max(0.f,-lead)*bound.stretch;
    const float fold=.24f*tuck*(1-.53f*std::max(0.f,lead)*bound.stretch)+
                     (.14f-.06f*tier)*bound.rail+lag;
    // Leave a short stagger between the leading and supporting contacts.
    const float catchLag=std::max(0.f,-lead)*.106f*bound.land*(1-bound.follow);
    P toe=local({where.x,ground+.021f+(.192f+speed*.115f)*liftFoot+airborne+fold+catchLag,where.z});
    const float flex=.7f*liftFoot-.5f*tuck;
    const Vec leading=front(yaw)*(.156f*std::cos(flex)-.14f*std::sin(flex))+right(yaw)*(.075f*sign);
    P ankleToToe{leading.x,-.14f*std::cos(flex)-.156f*std::sin(flex),leading.z};
    const P heel=toe-P{dot(ankleToToe,frame.side),dot(ankleToToe,frame.up),dot(ankleToToe,frame.facing)};
    const P shoulder{sign*(.387f-.046f*outer),-.325f+.041f*tier,.212f*tier-.051f};
    // Hip abduction uses a preferred outward pole. Clamp it to leave
    // a feasible reach for the reversed knee and short lower lever.
    const float femur=.615f+.083f*outer, shin=.583f+.041f*outer, foot=.592f+.047f*outer;
    const P direction=unit(heel-shoulder);
    auto bend=[](P axis,P pole,float cosine) {
        return axis*cosine + unit(pole-axis*dot(pole,axis))*std::sqrt(std::max(0.f,1-cosine*cosine));
    };
    auto cosine=[](float d,float a,float b) {
        return clamp((d*d+a*a-b*b)/(2*a*std::max(.001f,d)),-1.f,1.f);
    };
    float limit=cosine(span(heel-shoulder),femur,shin+foot-.022f);
    const P pole{sign*.81f,.56f+.085f*liftFoot,tier*.73f-.08f};
    const float preferred=.514f+.095f*outer-.112f*liftFoot+.025f*breath;
    const P knee=shoulder+bend(direction,pole,std::max(limit,preferred))*femur;
    const P axis=unit(heel-knee);
    const float hinge=cosine(span(heel-knee),shin,foot);
    const P ankle=knee+bend(axis,{sign*(.72f-.16f*outer),-.07f,-.77f+.23f*tier},hinge)*shin;
    return {shoulder,knee,ankle,heel,toe};
}

HollowRagdoll::Gait::Curl HollowRagdoll::Gait::feeler(int j) const {
    const float sign=j<2 ? -1.f : 1.f;
    const bool outer=j%2;
    const float bias=seed+2.7f*j;
    const float length=(outer ? 1.29f : 1.48f)/links;
    Curl chain{};
    chain[0]=socket(j==0?4:j==1?6:j==2?2:0)+P{0,0,-.074f};
    // Integrate a tangent instead of scaling the whole lash. Different
    // propagation speeds in roll and elevation let the tip overtake the
    // stem when the neck stops. Bone lengths never inherit the wave.
    for (int i=1;i<=links;++i) {
        const float u=(i-.5f)/links, t=time-u*(.51f+.08f*outer);
        const float driver=std::sin(t*2.81f+bias)+.37f*std::sin(5.61f*t+bias*.56f);
        const float unfurl=.54f*challenge+.75f*snap+.34f*listen+.13f*speed;
        const float curl=1.f-unfurl+.26f*charge+.119f*driver+.084f*strain;
        float theta=(outer ? .07f:.29f)+.228f*driver+(outer?1.f:.86f)*u*u*7.9f*curl+
                    .213f*std::sin(3.7f*t-bias+u*4.71f)+.33f*scan*sign;
        theta+=(outer?-.38f:.15f)*charge;
        theta=theta*(1-.85f*sag)-1.12f*sag;
        float z=.35f*std::sin(t*3.78f+u*5.16f+bias)+.126f*std::sin(11*t-bias)+
                .88f*challenge+.56f*listen+1.03f*snap-.37f*charge-.54f*speed;
        z+=.18f*sign*scan*focus+.66f*forage;
        const P tangent{sign*std::cos(theta)*std::cos(z),std::sin(theta)*std::cos(z),std::sin(z)};
        chain[i]=chain[i-1]+tangent*length;
    }
    return chain;
}
P HollowRagdoll::Gait::curl(int j,float u) const {
    const auto path=feeler(j);
    float t=clamp(u,0.f,1.f)*links;
    int i=std::min(links-1,int(t));
    return path[i]+(path[i+1]-path[i])*(t-i);
}
} // namespace dc
