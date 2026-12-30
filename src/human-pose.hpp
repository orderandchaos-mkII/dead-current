#pragma once
#include "vec3.hpp"
#include "mask-pose.hpp"
#include "creep.hpp"
#include "actor-rig.hpp"

namespace dc {
// Joint centres shared by the drawn actor and the first frame of a fall.
// Coordinates are metres, X to the wearer's right and Z forward.
struct HumanPose {
    struct Leg { V3 socket, knee, foot; };
    struct Arm { V3 shoulder, elbow, glove; };
    Creep creep;
    HeavePose heave;
    WeaponJoint filter{};
    bool near, crawl, low, cautious, patrol;
    float eye, width, walk, run, swing, lift, breath, tucked, pitch;
    float struggle=0, kick=0, phone=-1;
    bool ready=false;
    // A detailed weapon supplies both glove meshes and wrist targets.
    bool handling=false,fitting=false,gloved=false;
    float sighted=0;
    V3 guide{},triggerWrist{},edge{},lip{};
    bool approaching=false;
    float plant=0,over=0,passing=0;
    bool climbing=false,sideVault=false;
    float bank=0,leadSweep=0,trailSweep=0,exitStep=0,liftOffset=0;
    float lateral=0, advance=1, duck=0;
    float leftPain=0, rightPain=0, phase01=0, limpWalk=0;
    // Continuous third-person locomotion state (populated from ActorRig when live,
    // or synthesized cleanly from Actor when stateless for ragdolls/stills/tests).
    float crouchFrac=0, proneFrac=0, dropPulse=0;
    float legsYawDelta=0, headYawDelta=0;
    float turnPhase=0, turnSide=1, turnAmp=0;
    float leanFwd=0, leanBank=0, slopePitch=0, slopeRoll=0, bodyLean=0;
    float gaitPhase01=0;
    bool hasRig=false;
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
    float bodyYaw(const Actor &a,const ActorRig *rig) const {
        return a.vault.active()?a.travelYaw():hasRig && rig?rig->torsoYaw:a.yaw;
    }
    HumanPose(const Actor &a, float time, bool close, float held=0, Vec flinch={}, const ActorRig *rig=nullptr)
        : creep(a.creeping() ? Creep(a,time) : Creep{}), near(close),
          crawl(rig && rig->active ? rig->prone>.5f : a.pose==2),
          low(rig && rig->active ? (rig->prone<=.5f && rig->crouch>.5f) : a.pose==1),
          cautious(a.creeping()), patrol(a.faction==1) {
        struggle=held;
        hasRig=rig && rig->active && held<=0;
        sighted=hasRig?rig->sighted:float(a.weapon.raised);
        crouchFrac=hasRig ? rig->crouch : (a.pose==2 ? 0.f : a.crouch());
        proneFrac=hasRig ? rig->prone : (a.pose==2 ? 1.f : 0.f);
        dropPulse=hasRig ? rig->dropPulse : 0.f;
        legsYawDelta=hasRig ? rig->legsYawDelta() : 0.f;
        headYawDelta=hasRig ? rig->headYawDelta() : 0.f;
        turnPhase=hasRig ? rig->turnPhase : 0.f;
        turnSide=hasRig ? rig->turnSide : 1.f;
        turnAmp=hasRig ? rig->turnAmp : 0.f;
        leanFwd=hasRig ? rig->leanForward : clamp((a.speed-2.6f)/3.4f,0.f,1.f)*(1.f-proneFrac);
        leanBank=hasRig ? rig->leanBank : 0.f;
        slopePitch=hasRig ? rig->slopePitch : 0.f;
        slopeRoll=hasRig ? rig->slopeRoll : 0.f;
        bodyLean=hasRig ? rig->lean : a.lean;

        if(a.vault.active()) {
            const auto &v=a.vault;
            plant=v.plant();
            over=v.reach();
            passing=clamp(float(int(v.frame)-v.rise)/v.cross,0.f,1.f);
            climbing=v.climb();
            sideVault=v.sideVault();
            if(sideVault) {
                bank=v.bank();
                // With the gun in the right hand, launch from the left
                // foot. The right leg cuts out first, away from the palm.
                leadSweep=smoothstep01(v.frame/(.96f*v.rise))*
                    (1-smoothstep01((v.frame-v.rise-.33f*v.cross)/(.67f*v.cross+.76f*v.drop)));
                trailSweep=smoothstep01((v.frame-.22f*v.rise)/(.78f*v.rise+.39f*v.cross))*
                    (1-smoothstep01((v.frame-v.rise-.67f*v.cross)/(.33f*v.cross+.69f*v.drop)));
                exitStep=smoothstep01((v.frame-v.rise-.29f*v.cross)/(.71f*v.cross+.28f*v.drop));
                low=crawl=cautious=false;
                proneFrac=0;
            }
            float feet;
            v.at(v.frame,feet);
            approaching=sideVault && v.frame<=v.rise;
            if(approaching) {
                liftOffset=v.liftAt(float(v.frame)/v.rise)-feet;
                lip={0,v.lipY-feet,v.near+.356f-dist(v.origin,a.pos)};
            }
            const Vec d=v.hand-a.pos,r=dc::right(a.travelYaw()),f=dc::front(a.travelYaw());
            edge={d.x*r.x+d.z*r.z,v.handY+(sideVault?.077f:.048f)-feet,d.x*f.x+d.z*f.z};
            crouchFrac=v.tuck();
            legsYawDelta=dropPulse=turnAmp=bodyLean=0;
            headYawDelta=clamp(std::remainder(a.yaw-a.travelYaw(),2*pi),-.75f,.75f);
        }
        ready=a.braced && proneFrac<.2f && !cautious && !held;
        duck=crouchFrac;
        if (ready) {
            lateral=std::sin(a.bearing*pi/127);
            advance=std::cos(a.bearing*pi/127);
        } else if (hasRig) {
            lateral=rig->moveRight;
            advance=rig->moveForward;
        }
        if (held>0) kick=time*14.1f+std::sin(time*6.47f)*.94f;
        const unsigned variant=(a.look>>4)&3;
        const bool warden=patrol && (variant==0 || variant==3), marsh=patrol && variant==2;
        const bool electrician=a.faction==scavFaction && variant==0, mire=a.faction==scavFaction && variant==1;

        // Smooth eye height across staged Stand <-> Crouch <-> Prone transitions.
        const float standEye=cautious ? 1.39f : 1.62f;
        const float crouchEye=1.04f;
        const float proneEye=.39f;
        const float uprightEye=standEye*(1.f-crouchFrac)+crouchEye*crouchFrac;
        eye=hasRig ? (uprightEye*(1.f-proneFrac)+proneEye*proneFrac) : (a.eye()-a.jump);

        width=warden?.235f:marsh?.216f:mire?.191f:.186f;
        const float effSpeed=hasRig ? rig->speed : a.speed;
        const float walkRef=proneFrac>.5f ? 1.05f : crouchFrac>.5f ? 1.8f : 2.1f;
        walk=clamp(effSpeed/walkRef,0.f,1.f);
        run=clamp((effSpeed-3.5f)*.38f,0.f,1.f)*(1.f-proneFrac)*(1.f-crouchFrac*.7f);

        walk*=1-over;
        run*=1-over;
        // Distance-locked cycle phase [0, 1) when live; clean fallback for stateless previews.
        if (hasRig) {
            gaitPhase01=rig->stridePhase;
        } else if (ready) {
            gaitPhase01=a.stride/64.f;
        } else {
            const float freq=proneFrac>.5f ? .82f : crouchFrac>.5f ? 1.12f : 1.25f+.45f*run;
            const float offset=patrol ? .25f : 0.f;
            gaitPhase01=std::fmod(std::max(0.f,time*freq+offset),1.f);
        }
        const float phase=gaitPhase01*2*pi;
        swing=cautious ? creep.swing*.47f : std::sin(phase)*walk;
        lift=std::cos(phase)*walk;
        breath=.009f*std::sin(time*2.8f)+.013f*std::abs(swing);
        tucked=sideVault?0:std::min(1.f,a.jump*3.f);

        // Inverted-pendulum hip vault: lowest at heel-strike / double-support (t=0, 0.5),
        // rising smoothly over the planted leg at mid-stance (t=0.25, 0.75).
        // Athletic forward trunk lean during walking (11 deg) and sprinting (21 deg) so backs
        // never look ramrod-upright.
        const float vault=(.015f+.018f*run)*(.5f+.5f*std::cos(2*phase))*walk;
        const float hipShift=(.020f+.010f*run)*std::sin(phase)*walk*(1.f-proneFrac);
        const float walkLean=walk*(1.f-proneFrac)*(1.f-crouchFrac);
        const V3 standHip{hipShift, .900f+.014f*walkLean-vault-.024f*run, -.068f-.040f*walkLean-.050f*run};
        const V3 crouchHip{hipShift*.65f, .475f-.012f*(.5f+.5f*std::cos(2*phase))*walk, -.305f};
        const V3 uprightHip=standHip*(1.f-crouchFrac)+crouchHip*crouchFrac;
        const float crawlSway=.036f*std::sin(phase)*walk;
        const V3 proneHip{-crawlSway, .224f+.011f*std::abs(swing), -.766f+.024f*std::cos(2*phase)*walk};

        const V3 standNeck{hipShift*.30f+leanBank*.044f, standEye-.204f+breath-vault*.85f-.014f*walkLean-.042f*run,
                           -.034f+.046f*walkLean+.056f*run+.035f*leanFwd};
        const V3 crouchNeck{hipShift*.24f+leanBank*.030f, crouchEye-.204f+breath-.010f*(.5f+.5f*std::cos(2*phase))*walk, -.075f+.032f*walk};
        const V3 uprightNeck=standNeck*(1.f-crouchFrac)+crouchNeck*crouchFrac;
        const V3 proneNeck{crawlSway*.85f, .305f+breath+.018f*std::abs(swing), -.202f+.022f*std::cos(phase)*walk};
        const float bounce=vault;

        // Mid-transition crouch/prone dive dips hip slightly back over knees for realistic weight.
        const V3 transitionHip{0, -.045f*dropPulse*(1.f-proneFrac), -.065f*dropPulse*(1.f-proneFrac)};
        const V3 transitionNeck{0, -.035f*dropPulse*(1.f-proneFrac), .055f*dropPulse*(1.f-proneFrac)};

        if (cautious && proneFrac<.05f) {
            hip=V3{creep.shift,.815f-creep.sink,-.195f};
            neck=V3{creep.shift*.58f,eye-.184f+breath-.61f*creep.sink,.035f};
        } else {
            hip=uprightHip*(1.f-proneFrac)+proneHip*proneFrac+transitionHip;
            neck=uprightNeck*(1.f-proneFrac)+proneNeck*proneFrac+transitionNeck;
        }
        if (ready) {
            hip.y=.892f-.405f*duck-vault;
            hip.x=-lateral*.036f*walk-.018f*swing;
            hip.z=-.105f-.205f*duck-.048f*walk-.058f*std::max(0.f,advance)*run;
            neck.y=(standEye*(1.f-duck)+crouchEye*duck)-.204f+breath-vault*.85f-.018f*walk-.042f*run;
            neck.z=.012f-.075f*duck+.058f*walk+.082f*std::max(0.f,advance)*run;
            neck.x=hip.x*.32f+leanBank*.035f;
        }
        if (a.limp && proneFrac<.5f && held<=0 && a.jump<=0) {
            phase01=a.stride/64.f;
            leftPain=load(a.limp);
            rightPain=load(a.limp>>2);
            limpWalk=clamp(effSpeed*1.8f,0.f,1.f);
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
        // an armed human carries an idle grip override. Captives keep struggling.
        const bool usingGrip=!held && (!a.faction || isFrame(a.weapon.frame) || a.swing.frame);
        if(usingGrip) {
            grip=a.swing.grip;
            melee=a.swing.pose();
            const float torque=melee.drive+.5f*melee.follow-.52f*melee.prepare;
            neck.x-=.048f*torque;
            neck.z+=(crawl?.045f:.123f)*torque;
            if(!crawl)neck.y-=.046f*melee.drive;
        }
        if(sideVault) {
            // Roll the trunk towards the left hand. The pelvis passes
            // outside the shoulder line while the eyes stay on the exit.
            eye=a.eye()-a.jump;
            hip.y+=liftOffset;
            neck.y+=liftOffset;
            hip=hip*(1-over)+V3{.224f*bank,eye-.72f+.24f*bank,-.075f+.106f*bank}*over;
            neck=neck*(1-over)+V3{-.136f*bank,eye-.194f,.086f+.193f*bank}*over;
            if(approaching) {
                const float brace=smoothstep01((lip.y+.23f-hip.y)*3.1f)*
                                  smoothstep01((.59f-lip.z)*3.3f);
                hip.z-=.133f*brace;
                neck.z-=.088f*brace;
            }
        } else if(over>0) {
            // Shift weight over the planted left arm and make room for
            // the leading knee as the hips pass the front edge.
            eye=a.eye()-a.jump;
            hip=hip+V3{.101f*plant,.055f*over,.118f*over};
            neck=neck+V3{-.061f*plant,-.34f*plant,.311f*plant+.07f*over};
        }
        neck=neck+V3{flinch.x,0,flinch.z}*(crawl?.27f:1.f);
        up=V3::unit(neck-hip);
        front=V3::unit(V3::cross({1,0,0},up));
        const float headZ=cautious ? .055f : (near && !crawl ? .018f : 0.f) + .048f*walkLean + .075f*run + .035f*leanFwd;
        head=cautious ? V3{neck.x+.024f*creep.scan,eye+breath-.61f*creep.sink,headZ}
             : near ? V3{neck.x+(electrician?-.013f:mire?.011f:0),eye+breath-(warden?.013f:.007f)-bounce*.7f-.012f*walkLean-.035f*run,headZ}
             : V3{neck.x,eye+breath-bounce*.7f-.012f*walkLean-.035f*run,headZ};
        if (leftPain || rightPain) {
            head.x+=neck.x-(cautious ? creep.shift*.58f:0);
            head.y=neck.y+.197f;
            head.z+=.037f*std::max(leftPain,rightPain);
        }
        head.z+=sideVault?.293f*bank:.237f*plant;
        head=head+V3{flinch.x,0,flinch.z}*(crawl?.4f:1.4f);
        pitch=cautious ? creep.nod : clamp(a.pitch-flinch.z*1.59f,-.62f,.64f);
        // Sprinting lowers the muzzle slightly across the chest; prone keeps aim level forward.
        const V3 uprightAim=V3::unit({-.74f-.08f*run,std::sin(pitch)-.29f-.11f*run,.56f});
        const V3 proneAim=V3::unit({-.14f,.34f*std::sin(pitch),1.f});
        aim=cautious ? V3::unit({-.58f+.25f*creep.scan,std::sin(pitch)-(patrol?.10f:.27f),.72f})
           : V3::unit(uprightAim*(1.f-proneFrac)+proneAim*proneFrac);
        const V3 uprightHand=neck+V3{.121f-.025f*run, (near?(warden?-.279f:-.253f):-.228f)-.04f*run, .311f-.03f*run};
        const V3 proneHand=neck+V3{.121f, -.093f, .294f};
        hand=cautious ? neck+V3{.116f+.048f*creep.scan,(patrol?-.201f:-.263f)+.009f*creep.swing,.338f}
            : uprightHand*(1.f-proneFrac)+proneHand*proneFrac;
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
        if(over>0)carryWeapon(hand,aim);
        if(a.heave && !held) {
            heave=HeavePose(float(a.heave),!a.faction && !a.outfit.off(wear::Mask));
            const float bend=heave.bend, brace=heave.brace, cough=heave.squeeze;
            const float weight=1.f-proneFrac;
            const float angle=weight*(.63f*bend+.11f*cough-.085f*heave.breath);
            const float c=std::cos(angle),s=std::sin(angle);
            // Bend from the pelvis. Move the mass back over the heels and
            // flex both knees. Prone players push into their elbows instead.
            const V3 spine=neck-hip;
            hip=hip+V3{.039f*brace,-.082f*bend-.034f*cough,-.123f*bend}*weight;
            neck=hip+V3{spine.x-.068f*brace,c*spine.y-s*spine.z-.03f*cough,
                        s*spine.y+c*spine.z};
            up=V3::unit(neck-hip);
            front=V3::unit(V3::cross({1,0,0},up));
            const V3 nod=neck+V3{-.032f-.016f*cough,.155f-.071f*bend-.022f*cough,
                                  (.036f+.136f*bend)*weight+.055f*proneFrac};
            head=head*(1-brace)+nod*brace;
            if(crawl)head.y=std::max(.31f,head.y);
            headYawDelta*=1-std::max(brace,heave.reach);
            bodyLean*=1-brace;
            pitch+=(-.83f-.39f*bend-.15f*cough-pitch)*brace;
            if(heave.masked)filter=maskPose::field(heave,head,neck,pitch,crawl);
            sighted*=1-brace;
            if(grip==Grip::Fists)hand=hand*(1-brace)+
                (neck+V3{.31f,crawl?-.08f:-.39f,.19f})*brace;
        }
    }
    // The jet follows the exposed lower lip.
    V3 mouth() const {
        const float t=pitch*.78f;
        const V3 sight{0,std::sin(t),std::cos(t)};
        const auto m=head+sight*.125f-V3::cross(sight,{1,0,0})*(.08f+.009f*heave.gape);
        return leanPoint(m,m,bodyLean);
    }
    V3 bracingWrist() const {
        if(heave.masked)return filter.at(maskPose::wrist);
        return neck+V3{-.289f-.056f*heave.squeeze,crawl?-.122f:-.185f-.241f*heave.bend,
                        .254f+.079f*heave.squeeze};
    }
    // A kneecap, coat hem or sole can sit several centimetres outside
    // the solved limb. Roll its contact around the top corner during
    // the approach only. The articulated limb owns the actual sweep.
    void clearTrim(V3 &p) const {
        if(!approaching || p.y>lip.y+.008f || p.z<lip.z-.006f)return;
        const float raise=lip.y+.008f-p.y,back=p.z-lip.z+.006f;
        p.z-=back*smoothstep01(1+(raise-back)*24);
        p.y+=raise*smoothstep01(1+(back-raise)*24);
    }
    void carryWeapon(V3 &at,V3 &axis) const {
        // Bring the barrel across the open side on approach. It must
        // clear a high wall before the left hand has reached the top.
        const V3 handle=sideVault ? V3{.31f+.16f*bank,-.13f+.035f*bank,.085f}
                                  : V3{.31f,-.29f,.19f};
        const V3 direction=sideVault ? V3{.73f-.46f*bank,.48f-.61f*bank,.44f+.46f*bank}
                                     : V3{.21f,-.56f,.81f};
        const float fold=approaching?std::max(over,smoothstep01((1.03f-lip.z)*1.75f)):over;
        at=at*(1-fold)+(neck+handle)*fold;
        axis=V3::unit(axis*(1-fold)+direction*fold);
        if(approaching && at.y<lip.y+.18f) {
            at.z=std::min(at.z,lip.z-.164f);
            axis=V3::unit({axis.x,std::max(.56f,axis.y),std::min(.16f,axis.z)});
        }
    }
    static float smoothstep01(float x) {
        const float t = clamp(x, 0.f, 1.f);
        return t * t * (3.f - 2.f * t);
    }
    // Heel-strike (negative = toe up) -> flat mid-stance -> toe push-off (positive = heel up)
    // -> relaxed swing. Eliminates flat-boot stomping on players and humanoid AI.
    float bootPitch(float side) const {
        if(sideVault)return side>0?-.23f*leadSweep:.32f*trailSweep;
        if (struggle > 0 || proneFrac > .5f || tucked > .15f || (leftPain || rightPain)) return 0.f;
        if (cautious) {
            const float t = std::fmod(creep.u + (side < 0 ? .5f : 0.f), 1.f);
            const float u = clamp((t - .56f) / .44f, 0.f, 1.f);
            const float deg = -7.f * (1.f - smoothstep01(t / .14f))
                            + 16.f * smoothstep01((t - .44f) / .14f)
                            - 23.f * smoothstep01(u);
            return deg * (pi / 180.f) * clamp(walk * 2.5f, 0.f, 1.f);
        }
        if (walk < .04f) {
            if (turnAmp > .02f) {
                const float tt = std::fmod(turnPhase + (side * turnSide > 0 ? 0.f : .5f), 1.f);
                const float tu = clamp((tt - .48f) / .52f, 0.f, 1.f);
                return (10.f * smoothstep01((tt - .38f) / .12f) - 10.f * smoothstep01(tu)) * (pi / 180.f) * turnAmp;
            }
            return 0.f;
        }
        const float t = std::fmod(gaitPhase01 + (side < 0 ? .5f : 0.f), 1.f);
        const float u = clamp((t - .58f) / .42f, 0.f, 1.f);
        const float strike = 12.f + 6.f * run - 4.f * crouchFrac;
        const float push = 22.f + 11.f * run - 7.f * crouchFrac;
        const float deg = -strike * (1.f - smoothstep01(t / .13f))
                        + push * smoothstep01((t - .42f) / .16f)
                        - (strike + push) * smoothstep01(u);
        return deg * (pi / 180.f) * walk * (1.f - proneFrac);
    }
    float bootYaw(float side) const {
        if(sideVault)return side>0?.86f*leadSweep:.53f*trailSweep;
        if (struggle > 0 || proneFrac > .5f) return 0.f;
        return hasRig ? legsYawDelta : 0.f;
    }
    static float pivotLift(float pitch) {
        if (std::abs(pitch) < 1e-4f) return 0.f;
        const float pivotZ = pitch >= 0.f ? .168f : .085f;
        return .104f * (std::cos(pitch) - 1.f) + pivotZ * std::abs(std::sin(pitch));
    }
    static V3 twistAround(V3 p, V3 pivot, float yaw) {
        if (std::abs(yaw) < 1e-4f) return p;
        const float c = std::cos(yaw), s = std::sin(yaw);
        const V3 r = p - pivot;
        return pivot + V3{r.x * c + r.z * s, r.y, r.z * c - r.x * s};
    }
    Leg leg(float side) const {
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
        // Contralateral infantry crawl target (opposite knee + elbow pull, ground-locked push).
        const float ct=std::fmod(gaitPhase01+(side<0?.5f:0.f),1.f);
        const float cu=clamp((ct-.55f)/.45f,0.f,1.f);
        const float cLift=16.f*cu*cu*(1.f-cu)*(1.f-cu);
        const float cTravel=(.275f-ct+cu*cu*(3.f-2.f*cu))*walk;
        // Prone turn-in-place alternating knee/boot scoot.
        const float pt=std::fmod(turnPhase+(side*turnSide>0?0.f:.5f),1.f);
        const float pu=clamp((pt-.45f)/.55f,0.f,1.f);
        const float pScoot=4.f*pu*(1.f-pu)*turnAmp;
        V3 proneKnee{side*(.225f+.115f*cLift*walk+.055f*pScoot),
                     .126f+.058f*cLift*walk+.042f*pScoot,
                     -1.138f+.145f*cTravel+.06f*pScoot};
        V3 proneFoot{side*(.195f+.055f*cTravel+.045f*pScoot),
                     .104f+.024f*pScoot,
                     -1.545f+.155f*cTravel+.04f*pScoot};
        if (hasRig && proneFrac>.02f) {
            // Chest-anchored prone pivot so legs sweep behind the sternum instead of spinning around origin.
            const V3 chestPivot{0, 0, -.24f};
            proneKnee=twistAround(proneKnee, chestPivot, legsYawDelta);
            proneFoot=twistAround(proneFoot, chestPivot, legsYawDelta);
        }
        if (proneFrac>.98f) return {socket, proneKnee, proneFoot};

        // Distance-locked 58% stance / 42% swing foot curve.
        // Trailing heel-fold peak occurs EARLY in swing (u ~ 0.22, BEHIND the hip), then the
        // foot skims low forward into an almost-straight heel strike — prevents 90-deg marching knees!
        const float t=std::fmod(gaitPhase01+(side<0?.5f:0.f),1.f);
        const float u=clamp((t-.58f)/.42f,0.f,1.f);
        // Strongly rear-skewed lift bell: peaks at u=0.22 (behind hip), near zero by u=0.75 (in front).
        const float backLift=std::pow(u, .55f) * std::pow(1.f - u, 2.35f) * 4.35f;
        const float strideSpan=(.48f+.26f*run-.16f*crouchFrac);
        // Bias stride rearward (-0.06 m) so push-off extends behind hips rather than kicking high in front.
        const float strideBias=(-.055f-.055f*run)*walk*(1.f-crouchFrac);
        float zTravel=strideBias+(.29f-t+u*u*(3.f-2.f*u))*strideSpan*walk;
        const float liftScale=walk*(.4f+.6f*walk);
        float footLift=backLift*(.032f+.078f*run-.012f*crouchFrac)*liftScale;

        // Arma-style turn-in-place step pivot when stationary and rotating past deadzone.
        if (turnAmp>.01f && walk<.2f) {
            const float tt=std::fmod(turnPhase+(side*turnSide>0?0.f:.5f),1.f);
            const float tu=clamp((tt-.48f)/.52f,0.f,1.f);
            const float tArc=4.f*tu*(1.f-tu)*turnAmp;
            footLift=std::max(footLift, tArc*(.042f-.014f*crouchFrac));
            zTravel+=side*turnSide*(.055f*(2.f*tu-1.f))*turnAmp;
        }

        // Exact heel/toe pivot lift keeps the rolling sole kissing y=0 instead of clipping.
        const float rollLift=pivotLift(bootPitch(side));

        // Supporting stance weight shift when leaning (Arma/Tarkov outer-foot brace).
        const float leanNorm=clamp(bodyLean/.29f,-1.f,1.f)*(1.f-proneFrac);
        const float leanSpread=std::abs(leanNorm)*.038f;
        const float stagger=side*(.045f+.055f*crouchFrac+.045f*dropPulse);
        V3 foot{side*(width*.72f+.018f*walk+(near?.018f:0.f)+.028f*crouchFrac+leanSpread)+bodyLean*.08f*(1.f-proneFrac),
                .104f+footLift+rollLift+tucked*(side>0?.19f:.06f),
                stagger+zTravel-tucked*.116f};
        if (cautious) {
            const auto contact=creep.boot(side,walk>.035f*.48f);
            foot={side*(width*.55f+.025f),.104f+contact.lift+rollLift,contact.z};
        }
        if (leftPain || rightPain) {
            const float pain=side>0 ? rightPain:leftPain;
            const float lt=legTime(side), plant=stance(side);
            const float lu=clamp((lt-plant)/(1-plant),0.f,1.f);
            const float swingArc=4*lu*(1-lu);
            const float length=low?.78f:cautious?creep.length:1.16f;
            // The planted foot recedes by actual distance travelled. A
            // broken leg skims the ground and arcs out from the hip.
            foot.z=(low?-.13f:-.065f)+length*(plant*.5f-lt+lu*lu*(3-2*lu))*limpWalk;
            foot.y=.104f+swingArc*swingArc*((low?.059f:.106f)*(1-.78f*pain))*limpWalk;
            foot.x+=side*pain*(.021f+.047f*swingArc*limpWalk);
        }
        if (ready && !(leftPain || rightPain)) {
            // Project the same smooth distance-locked stride along combat strafe/advance bearing.
            foot.x+=side*std::max(-.085f,lateral*zTravel*side*.73f);
            foot.z=side*.055f-.11f*duck+advance*zTravel;
        } else if (ready) {
            float travel=foot.z+(low?.13f:.065f);
            foot.x+=side*std::max(-.085f,lateral*travel*side*.73f);
            foot.z=side*.055f-.11f*duck+advance*travel;
        }
        if(sideVault) {
            const bool lead=side>0;
            const float sweep=lead?leadSweep:trailSweep;
            socket=socket+V3{-.041f,.087f,.032f}*(side*bank);
            // Move the feet together to the free side, with the rear
            // heel behind the pelvis until the support hand releases.
            const V3 clear=socket+(lead ? V3{.683f,-.115f,.246f+.161f*passing} :
                                           V3{.611f,-.054f,-.375f+.29f*exitStep});
            foot.y+=liftOffset;
            const V3 stride{side*.132f,.116f+.07f*(lead?exitStep:1-exitStep)+liftOffset,
                            lead?.086f-.405f*exitStep:-.318f+.61f*exitStep};
            const V3 goal=stride*(1-sweep)+clear*sweep;
            foot=foot*(1-over)+goal*over;
            if(approaching) {
                // Peel the boot up the near face before sweeping across.
                // The toe extends 20 cm beyond the ankle at heel strike.
                float under=smoothstep01((lip.y+.241f-foot.y)/.113f);
                foot.z-=std::max(0.f,foot.z-lip.z+.217f)*under;
            }
            // Solve the two links in a rotating knee plane. The former
            // upright pole would fold a sideways shin back on itself.
            const V3 delta=foot-socket;
            const float reach=clamp(std::sqrt(delta.x*delta.x+delta.y*delta.y+delta.z*delta.z),.07f,.834f);
            const auto axis=V3::unit(delta);
            const V3 pole{.14f*side+.14f*sweep,.64f*sweep,1};
            const auto bend=V3::unit(V3::cross(axis,V3::cross(pole,axis)));
            const auto mid=socket+axis*(.5f*reach);
            const float radius=std::sqrt(.418f*.418f-.25f*reach*reach);
            auto joint=mid+bend*radius;
            if(approaching && joint.y<lip.y+.174f && joint.z>lip.z-.17f) {
                // Rotate the knee around the hip-to-ankle line, preserving
                // both bone lengths. Choose the outboard part of this circle.
                const V3 front=V3::unit(V3::cross(axis,V3::cross({0,0,1},axis)));
                auto out=V3::cross(axis,front);
                if(bend.x*out.x+bend.y*out.y+bend.z*out.z<0)out=out*-1;
                const float limit=clamp((lip.z-.17f-mid.z)/std::max(.0001f,radius*front.z),-.98f,1.f);
                const float cosine=clamp(std::min(limit,bend.x*front.x+bend.y*front.y+bend.z*front.z),-1.f,1.f);
                joint=mid+(front*cosine+out*std::sqrt(std::max(0.f,1-cosine*cosine)))*radius;
            }
            return {socket,joint,socket+axis*reach};
        }
        if(over>0) {
            const bool lead=side>0;
            const float trailing=smoothstep01(passing*1.6f);
            const float land=climbing && lead?smoothstep01((passing-.42f)*1.9f):0;
            const V3 tuckedFoot{lead?.233f:-.11f,
                .11f+(lead?.205f*(1-land):.12f+.08f*trailing),
                lead?.133f+.085f*passing:-.306f+.176f*trailing};
            foot=foot*(1-over)+tuckedFoot*over;
        }
        // Apply Quake III lower-body yaw offset relative to torso around hip pivot.
        if (hasRig && std::abs(legsYawDelta)>.005f) {
            foot=twistAround(foot, {hip.x, foot.y, hip.z}, legsYawDelta);
            socket=twistAround(socket, hip, legsYawDelta*.55f);
        }
        const V3 d=socket-foot;
        const float flex=std::sqrt(std::max(.0025f,.418f*.418f-.25f*(d.z*d.z+d.y*d.y+d.x*d.x)));
        const V3 kneePole=twistAround(V3::unit({0,-d.z,d.y}), {}, hasRig ? legsYawDelta*.35f : 0.f);
        const float outFlare=cautious ? .047f : .018f+.068f*crouchFrac+.032f*dropPulse;
        V3 knee=socket+d*(-.5f)+kneePole*flex+V3{side*outFlare, -(.045f*dropPulse*(side>0?1.f:.25f)), 0};
        if (ready) {
            knee.x+=lateral*.042f*walk;
        }
        if (proneFrac>.02f) {
            // Blend smoothly across Crouch <-> Prone transition with grounded knee sweep.
            const float p=proneFrac*proneFrac*(3.f-2.f*proneFrac);
            knee=knee*(1.f-p)+proneKnee*p;
            foot=foot*(1.f-p)+proneFoot*p;
        }
        return {socket,knee,foot};
    }
    Arm arm(float side) const {
        const V3 across{side,0,0};
        // Subtle shoulder counter-rotation opposite leg swing during walk/run.
        const float counter=side*swing*(.028f+.032f*run)*(1.f-proneFrac);
        V3 shoulder=neck+up*-.051f+across*width+V3{0,0,-counter};
        shoulder=shoulder+V3{-.075f,.15f,.025f}*(side*bank);
        if (near && !crawl) shoulder=shoulder+up*(side*.018f)+front*(side*-.014f);
        if(fitting) {
            const auto elbow=shoulder+V3{side*.093f,-.306f,-.039f+.012f*side};
            return {shoulder,elbow,elbow+V3{side*.033f,-.289f,.124f+.031f*side}};
        }

        // Contralateral crawl elbow drive: opposite phase to same-side knee.
        const float et=std::fmod(gaitPhase01+(side>0?.5f:0.f),1.f);
        const float eu=clamp((et-.55f)/.45f,0.f,1.f);
        const float eLift=16.f*eu*eu*(1.f-eu)*(1.f-eu)*walk;
        const float eTravel=(.275f-et+eu*eu*(3.f-2.f*eu))*walk;
        const V3 crawlElbow{side*(.325f+.055f*eLift), .132f+.048f*eLift, -.052f+.145f*eTravel};
        V3 uprightElbow{side*(width+.101f), neck.y-.338f+side*swing*(.035f+.032f*run),
                        neck.z+.094f-counter*1.6f};
        V3 elbow=uprightElbow*(1.f-proneFrac)+crawlElbow*proneFrac;

        if (cautious) {
            shoulder.z-=side*(.026f*creep.swing+.049f*creep.scan);
            elbow.x+=neck.x-side*.027f;
            elbow.z+=.043f-side*.033f*creep.swing;
        }
        if (ready) elbow=neck+V3{side*(width+.055f),-.285f-.049f*run,side>0?.036f:.218f};
        V3 glove=hand+aim*(side>0?-.035f:.274f)+across*.037f;
        // Support hand reaches downward toward floor mid prone-transition (Arma knee/hand brace).
        const float brace=4.f*proneFrac*(1.f-proneFrac);
        if (side<0 && brace>.08f && !handling && phone<0 && !melee.prepare && !melee.drive) {
            const V3 floorBrace{neck.x-.24f, std::max(.09f, neck.y-.34f), neck.z+.22f};
            glove=glove*(1.f-brace*.75f)+floorBrace*(brace*.75f);
        }
        if(over>0 || handling || phone>=0 || (side<0 && heave.reach>0) || grip!=Grip::Long || melee.prepare || melee.drive || melee.follow || (side<0 && brace>.08f)) {
            const float turn=melee.drive-.52f*melee.prepare;
            shoulder.z+=side*.079f*turn;
            if(grip!=Grip::Long) {
                glove=side>0 ? hand : neck+V3{-.236f,-.045f+.082f*melee.prepare,
                                              .341f+.065f*melee.prepare-.142f*melee.drive};
            }
            if(handling)glove=side>0 ? (gloved?triggerWrist:hand) : guide;
            if(side<0 && heave.reach>0 && !gloved)
                glove=glove*(1-heave.reach)+bracingWrist()*heave.reach;
            if(over>0 && side<0) {
                const V3 loose=neck+(sideVault ? V3{-.31f,-.214f,.113f} : V3{-.29f,-.283f,.327f});
                glove=glove*(1-over)+(loose*(1-plant)+edge*plant)*over;
                shoulder.z+=.074f*plant;
                shoulder.y-=.06f*plant;
            }
            if(phone>=0) {
                const V3 ear=head+V3{.212f,-.112f,.055f};
                const V3 reach=shoulder+V3{-.058f,-.088f,.559f};
                glove=side>0?reach*(1-phone)+ear*phone:shoulder+V3{-.085f,-.54f,.137f};
            }
            if(approaching && glove.y<lip.y+.08f && plant<.96f)
                glove.z=std::min(glove.z,lip.z-.119f);
            // Two bones, one wrist target. The elbow travels in the outward
            // plane, including when a miss carries the hand across the chest.
            V3 d=glove-shoulder;
            float length=std::sqrt(d.x*d.x+d.y*d.y+d.z*d.z);
            V3 axis=V3::unit(d);
            // A long pump or vertical grip needs a little reach from
            // the shoulder. Keep the wrist seated and both bones rigid.
            if(gloved && length>.642f) {
                const float roll=std::min(.106f,length-.642f);
                shoulder=shoulder+axis*roll;
                length-=roll;
            }
            if(sideVault && side<0 && length>.642f) {
                // Roll the supporting shoulder down to reach a low rail.
                // Keep the arm links the same length through contact.
                const float roll=std::min(.146f,length-.642f)*plant;
                shoulder=shoulder+axis*roll;
                length-=roll;
            }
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
    // Arma/Tarkov circular spine arc (upright/crouch) and elbow-roll (prone),
    // replacing flat horizontal X-shear.
    float leanAngle(V3 anchor, float lean) const {
        if (std::abs(lean) < 1e-4f) return 0.f;
        const float t = bend(anchor);
        if (crawl) return clamp(lean * 1.45f, -.48f, .48f) * t;
        const float span = std::max(.32f, eye - hip.y);
        const float full = std::asin(clamp(lean / span, -.58f, .58f));
        return full * t;
    }
    V3 leanPoint(V3 p, V3 anchor, float lean) const {
        if (std::abs(lean) < 1e-4f) return p;
        const float t = bend(anchor);
        if (t <= 1e-4f) return p;
        const float a = leanAngle(anchor, lean);
        const float c = std::cos(a), s = std::sin(a);
        if (crawl) {
            const V3 pivot{0, .15f, hip.z};
            const V3 r = p - pivot;
            // Roll up onto the opposite elbow with slight shoulder lift.
            return pivot + V3{r.x * c + r.y * s + lean * .52f * t,
                              r.y * c - r.x * s + std::abs(lean) * .16f * t, r.z};
        }
        // Circular rotation around pelvis + tiny hip weight transfer so eye shifts by ~lean
        // while shoulders, chest, weapon and head arc naturally downward and tilt.
        const V3 r = p - hip;
        return hip + V3{r.x * c + r.y * s + lean * .10f * t, r.y * c - r.x * s, r.z};
    }
    V3 leanNormal(V3 n, V3 anchor, float lean) const {
        if (std::abs(lean) < 1e-4f) return n;
        const float a = leanAngle(anchor, lean);
        if (std::abs(a) < 1e-4f) return n;
        const float c = std::cos(a), s = std::sin(a);
        return {n.x * c + n.y * s, n.y * c - n.x * s, n.z};
    }
    static float searchTime(int frame,int id) { return 1.4f+.55f*std::sin(frame*.077f+id*1.73f); }
};
} // namespace dc
