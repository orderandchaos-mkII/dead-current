#pragma once
#include "game.hpp"
#include "gait.hpp"
#include "vec3.hpp"

namespace dc {
struct View;
V3 weaponPoint(const Player &p,const View &v,const Swing &motion,bool laser=false);
V3 casingPoint(const Player &p,const View &v,const Swing &motion,float hand);
struct Renderer;
struct LaserHit {
    V3 end{},normal{};
    bool contact=false;
};
LaserHit traceLaser(const Renderer &r,const Game &g,int owner,V3 start,V3 end);

// All moving pieces and the gloved hand share the drawing coordinates of
// the assembled device, in millimetres. Keep rotation about the actual pin.
struct WeaponJoint {
    V3 x{1,0,0}, y{0,1,0}, z{0,0,1}, origin{};
    V3 turn(V3 v) const { return x*v.x + y*v.y + z*v.z; }
    V3 at(V3 v) const { return origin + turn(v); }
    static WeaponJoint pose(V3 shift, float roll=0, float pitch=0, float yaw=0, V3 pin={}) {
        const float c=std::cos(roll), s=std::sin(roll);
        const float u=std::cos(pitch), v=std::sin(pitch);
        const float a=std::cos(yaw), b=std::sin(yaw);
        WeaponJoint q{{c*a+s*v*b,s*u,s*v*a-c*b},{-s*a+c*v*b,c*u,c*v*a+s*b},{u*b,-v,u*a}};
        q.origin=pin+shift-q.turn(pin);
        return q;
    }
};

// Sidearm cells slide on the same inclined axis as the hollow grip.
inline constexpr float cellPitch=.312f;
inline V3 feedTravel(Item frame) {
    return isSidearm(frame)?V3{0,-186*std::cos(cellPitch),-186*std::sin(cellPitch)}:V3{0,-139,0};
}

struct DevicePose {
    // impulse, recovery time and roll are specific to the balance and mass
    // of each frame. A short return stroke settles the sights at zero.
    struct Response { float rise, setback, recovery, twist; };
    static constexpr Response response[frameCount]={
        {.096f,42,.252f,.035f}, {.071f,29,.161f,-.052f}, {.206f,56,.292f,.076f},
        {.168f,76,.464f,-.045f}, {.062f,24,.113f,.048f}, {.291f,72,.372f,.093f},
        {.274f,95,.547f,-.097f}, {.335f,99,.349f,.128f}
    };
    static constexpr float breech=162;
    static constexpr V3 pin{0,-50,226};
    static float ease(float a,float b,float t) {
        const float u=std::clamp((t-a)/(b-a),0.f,1.f);
        return u*u*(3-2*u);
    }
    static float arc(float t,float a,float b,float c,float d) {
        return ease(a,b,t)-ease(c,d,t);
    }

    float time=0, lift=0, kick=0, rise=0, setback=0, twist=0;
    float slide=0, pump=0, open=0, draw=0, grasp=0, rack=0;
    float shell=0, press=0, spent=0, swing=0;
    int count=0, added=0;
    WeaponJoint pack, hinge;
    bool loading=false, fresh=false, pair=false, change=false;

    int display(const Kit &kit,int shots) const {
        // Reload cues count units entering the magazine. The instrument
        // counts whole discharges, including any energy already seated.
        const bool empty=change && time>=.24f;
        if(!added)return empty?0:shots;
        return ((empty?0:kit.availableTicks())+added*ticksPerUnit)/kit.winding().draw;
    }

    // Carrier rim in tube coordinates or offset from the paired chambers.
    V3 carrier() const {
        if(pair) {
            const float reach=1-press;
            // The rounds enter from the belt, behind the near cuff.
            const float belt=1-ease(.313f,.403f,time);
            const float side=ease(.47f,.92f,reach);
            return V3{-193*side,29*side,-202*reach}+V3{-114,-462,258}*belt;
        }
        const float belt=1-ease(0,.22f,shell)+ease(.78f,1,shell);
        const float line=ease(0,.46f,press),push=ease(.8f,1,press);
        return {112*(1-line)+197*belt,-215+167*ease(.23f,.79f,press)-23*belt,45+103*line+38*push-28*belt};
    }

    DevicePose() = default;
    explicit DevicePose(const Player &p)
        : DevicePose(p.kit(),p.shotAge,p.reload,p.reloadSpan,p.reloadCount,p.changeLoad) {}
    DevicePose(const Kit &k,float shotAge,float remaining,float duration,int rounds,bool swap=false) {
        const int f=k.frame;
        if(!isFrame(f))return;
        const auto &weight=response[frameIndex(f)];
        const float age=std::max(0.f,shotAge);
        const float u=age/std::min(weight.recovery,k.cooldown());
        const float peak=std::min(.19f,.042f/weight.recovery);
        kick=arc(u,-.028f,peak,peak,.82f)-.105f*arc(u,.42f,.73f,.73f,1);
        const float shove=arc(u,-.045f,peak*.61f,peak*.61f,.76f);
        const float torque=k.recoilScale();
        rise=weight.rise*kick*torque;
        setback=weight.setback*shove*torque;
        twist=weight.twist*kick;
        loading=remaining>0;
        if(loading) {
            change=swap;
            count=std::clamp(rounds ? rounds : k.capacity()-k.charge,1,k.capacity());
            const float span=duration>0 ? duration : k.reloadSeconds(count);
            time=std::clamp(1-remaining/span,0.f,1.f);
            lift=arc(time,0,.205f,.803f,1);
        }
        if(f==Breaker) {
            pump=arc(age,.155f,.307f,.339f,.485f);
            if(loading) {
                const float travel=(time-.16f)*count/.70f;
                added=std::clamp(int(travel+.5f),0,count);
                shell=travel-std::clamp(int(travel),0,count-1);
                press=arc(shell,0,.5f,.58f,1);
                grasp=arc(time,.039f,.16f,.86f,.985f);
            }
        } else if(f==Toll) {
            pair=true;
            open=arc(time,.08f,.26f,.704f,.84f);
            hinge=WeaponJoint::pose({},0,open*.977f,0,pin);
            grasp=arc(time,.18f,.299f,.674f,.807f);
            press=ease(.397f,.58f,time);
            spent=ease(.203f,.24f,time);
            if(time>=.58f) added=count;
        } else {
            // A straight-pull bolt, a pistol slide or the short return
            // carriage driven by the two resonator families.
            rack=arc(time,.745f,.816f,.823f,.873f);
            const float cycle=std::min(.142f,k.cooldown()*.86f);
            slide=std::max(rack, f==Keel ? arc(age,.15f,.288f,.31f,.43f)
                                          : arc(age,0,cycle*.27f,cycle*.34f,cycle));
            draw=arc(time,.216f,.425f,.47f,.67f);
            fresh=time>.448f;
            if(time>=.67f) added=count;
            const bool pistol=isSidearm(f);
            // Keep the feed lips on their rails until clear. The spent
            // cell goes down to the belt, a full one returns brass end up.
            const V3 path=feedTravel(k.frame);
            swing=ease(pistol?.83f:.36f,1,draw);
            const float swapAt=ease(.412f,.483f,time);
            const V3 belt=V3{-208,-461,-72}+V3{-36,0,126}*swapAt;
            pack=WeaponJoint::pose(path*draw+belt*swing,-.235f*swing,.277f*swing,
                             (.563f*swapAt-.261f)*swing,{0,-119,100});
        }
    }
};

// Hands lag the planted foot. The shoulder crosses the centre line once
// per stride, the arms compress twice, and the wrists catch up on each
// push-off. Quake III 25% step/stance secondary lag and crawl elbow tuck.
// The fingers on a grip never inherit elbow displacement.
struct HandTravel {
    float sway, swing, dip, push, move, run, side, land, turn, crawl, step, stance, lean, leanLag, weight;
    HandTravel(const Gait &g,float free) {
        float s=std::sin(g.phase),c=std::cos(g.phase);
        const float step2=c*c-s*s,through=2*s*c;
        sway=.91f*c+.41f*s;
        swing=.91f*s-.41f*c;
        dip=.75f*step2+.66f*through;
        push=.75f*through-.66f*step2;
        const float steady=1.f-.32f*g.crouch;
        move=g.move*free*steady;
        run=g.run*move;
        side=g.side*move;
        land=g.impact*free;
        turn=g.turn*free;
        crawl=g.crawl*g.move*free;
        step=g.stepLag*free;
        stance=g.stanceLag*free;
        lean=g.lean*free;
        leanLag=clamp(g.leanVel*.14f,-1.f,1.f)*free;
        weight=std::min(1.f,move+land+std::abs(turn)+crawl+std::abs(lean));
    }

    V3 shoulder(bool shortArm) const {
        // Lift the wrists to carry the gun across the chest when running.
        // Transfer 25% of step/stance deltas (Q3) + Arma/Tarkov lean shoulder shift & lag.
        return {(.033f*move+.025f*run+.018f*crawl)*sway-.009f*move*push-.031f*side-.047f*turn
                     -(shortArm?.038f:.075f)*run+.020f*lean-.016f*leanLag,
                .024f*move+.054f*run-(.021f*move+.015f*run)*dip+.008f*move*swing-.059f*land
                     +.25f*step+.14f*stance-.018f*crawl-.012f*std::abs(lean),
                .017f*move-.044f*run+.021f*move*push+.022f*run*swing-.029f*land+.026f*crawl*swing-.010f*std::abs(lean)};
    }
    V3 angles(bool shortArm) const {
        return {-.051f*move-.257f*run+(.072f*move+.062f*run+.055f*crawl)*swing+.121f*side+.101f*turn+.089f*land
                     +.135f*lean+.055f*leanLag,
                .032f*move+.171f*run-(.032f*move+.026f*run)*push+.014f*move*sway+.119f*land-.28f*stance,
                -.034f*move-(shortArm?.311f:.504f)*run-(.045f*move+.038f*crawl)*sway+.036f*run*dip
                       -.093f*turn+.052f*side-.032f*lean};
    }
    V3 elbow(float hand) const {
        return {(.064f*move+.054f*run)*swing+.044f*side-.061f*turn+hand*(.026f*land+.035f*crawl),
                (.024f*move+.021f*run)*(hand*sway-dip)-.046f*land+.18f*step-.022f*crawl,
                hand*(.054f*move+.065f*run+.045f*crawl)*sway+.035f*move*push-.023f*land};
    }
    V3 wrist(float hand) const {
        // In weapon space (millimetres), behind the knuckles.
        return {move*(17*swing-9*hand*dip)+12*side-18*turn+14*crawl*sway,
                (13*move+13*run)*(push+hand*.49f*sway)-21*land+42*step,
                hand*(16*move+14*run+18*crawl)*sway+7*move*dip};
    }
};
} // namespace dc
