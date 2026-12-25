#pragma once
#include "game.hpp"

namespace dc {
// First-person presentation only. The feet use the exact simulation
// stride, including slope, blocked steps, prediction and reconciliation.
// Quake III view smoothers (stepChange, duckChange, two-stage landChange),
// GoldSrc asymmetric bob & strafe roll, and Arma horizon-stable crawl surge.
// The springs run at presentation rate. They never steer the muzzle ray.
struct Gait {
    float scale=1, camera=.35f;
    float phase=0, move=0, run=0, side=0, impact=0, turn=0;
    float crouch=0, crawl=0, stepLag=0, stanceLag=0;
    float lean=0, leanVel=0;
    float over=0,plant=0,vaultBank=0;
    float strength=0, rotation=0, lastYaw=0, drop=0, settle=0;
    // Quake III style decoupled smoothers: instant physics, fluid camera.
    float lastEye=1.62f, stanceOffset=0, stanceRate=12.f;
    float lastGround=0, stepOffset=0;
    float landTime=1.f, landAmp=0;
    float bank=0;
    bool active=false, airborne=false;

    void reset() {
        const float arms=scale,view=camera;
        *this={};
        scale=arms;
        camera=view;
    }
    void update(const Actor &a,const Player &p,const Input &in,float yaw,float dt,bool held=false,float ground=0) {
        if(held || a.fall.active() || a.hp<=0){reset();return;}
        if(dt<=0)return;
        const float travel=Player::stepLength(a);
        const float contact=pi*(p.leadFoot+clamp(p.walk/travel,0.f,1.f));
        // Vault compression is already continuous and shared with hit
        // detection. Don't treat it as repeated stance changes or steps.
        over=a.vault.reach();
        plant=a.vault.plant();
        vaultBank=a.vault.bank();
        const float eyeNow=a.vault.active()?1.62f:a.eye()-a.jump;
        if(!active) {
            phase=contact;
            lastYaw=yaw;
            lastEye=eyeNow;
            lastGround=ground;
            crouch=a.pose==1?1.f:0.f;
            crawl=a.pose==2?1.f:0.f;
            active=true;
        }
        auto approach=[dt](float &n,float goal,float k) {
            n+=(goal-n)*(1-std::exp(-dt*k));
            if(std::abs(n-goal)<.0001f)n=goal;
        };
        // Smooth discrete stance eye snaps (Q3 duckChange + Arma prone cushion).
        const float eyeDelta=eyeNow-lastEye;
        if(std::abs(eyeDelta)>.015f) {
            stanceOffset=clamp(stanceOffset-eyeDelta,-1.35f,1.35f);
            stanceRate=std::abs(eyeDelta)>.8f ? 6.8f : 11.5f;
        }
        lastEye=eyeNow;
        approach(stanceOffset,0,stanceRate);
        // Smooth stair / curb elevation changes (Q3 CG_StepOffset over STEP_TIME).
        const float groundDelta=ground-lastGround;
        if(!airborne && !a.jump && std::abs(groundDelta)>.012f && std::abs(groundDelta)<.65f) {
            stepOffset=clamp(stepOffset-groundDelta,-.45f,.45f);
        }
        lastGround=ground;
        approach(stepOffset,0,18.f);

        const float rotationRate=std::remainder(yaw-lastYaw,2*pi)/dt;
        lastYaw=yaw;
        const float speed=a.jump>0?0:std::min(a.speed,7.1f);
        const float refSpeed=a.pose==2 ? 1.15f : a.pose==1 ? 2.1f : 3.5f;
        const float target=speed<.02f?0:clamp(speed/refSpeed,0.f,1.f);
        // Free-running interpolation avoids a 60 Hz tick staircase. Correct
        // small errors along the shortest arc when the sprint length changes.
        if(speed>0)phase+=pi*speed*dt/travel;
        phase+=std::remainder(contact-phase,2*pi)*(1-std::exp(-dt*20));
        phase=std::fmod(phase+2*pi,2*pi);
        approach(strength,target, target>strength ? 14 : 13);
        approach(run,in.sprint && !in.ads && !a.pose && speed>4 ? 1.f:0.f,11);
        approach(crouch,a.pose==1?1.f:0.f,10);
        approach(crawl,a.pose==2?1.f:0.f,7.5f);
        // Smooth presentation lean [-1, 1] + velocity for rifle inertia lag.
        const float prevLean=lean;
        const float leanGoal=clamp(a.lean/.29f,-1.f,1.f);
        approach(lean,leanGoal,22.f);
        const float instLeanVel=clamp((lean-prevLean)/std::max(.004f,dt),-8.f,8.f);
        approach(leanVel,instLeanVel,14.f);
        // Strafe velocity projection (GoldSrc V_CalcRoll): use actual velocity when available.
        const Vec rightDir=right(yaw);
        const float strafeVel=(p.velX*.001f)*rightDir.x+(p.velZ*.001f)*rightDir.z;
        const float strafeGoal=a.jump>0 ? 0.f : clamp(strafeVel/3.6f,-1.f,1.f);
        approach(side,strafeGoal,13);
        approach(bank,strafeGoal*(1.f-crawl),10);
        approach(rotation,clamp(rotationRate/4.5f,-1.f,1.f),15);
        turn=rotation*scale;
        move=strength*scale;
        // Two-stage Q3 landing deflection: fast compression (0.09s), slower spring return (0.26s).
        if(a.jump>0)drop=std::max(drop,-p.vy);
        if(airborne && !a.jump) {
            landAmp=clamp(drop/4.6f,.25f,1.f);
            landTime=0;
            drop=0;
        }
        airborne=a.jump>0;
        if(landTime<.35f) {
            landTime+=dt;
            if(landTime<.09f) settle=landAmp*(landTime/.09f);
            else if(landTime<.35f) {
                const float u=(landTime-.09f)/.26f;
                settle=landAmp*(1-u)*(1-u);
            } else settle=0;
        } else settle=0;
        impact=settle*scale;
        stepLag=clamp(stepOffset*scale,-.12f,.12f);
        stanceLag=clamp(stanceOffset*scale,-.22f,.22f);
    }
    float eye(float ads) const {
        // Arma HeadBobStraightHorizon philosophy: subtle vertical foot-plant (~1 cm walk /
        // ~2 cm sprint at default cameraBob=35) while keeping the horizon steady and ADS locked.
        const float loose=1-clamp(ads,0.f,1.f);
        const float stanceScale=1.f-.45f*crouch-.75f*crawl;
        const float plant=-std::cos(2*phase-.38f)-.20f*std::cos(4*phase-.76f);
        const float asym=clamp(plant,-1.25f,.80f);
        const float upright=(.024f+.024f*run)*asym;
        // Crawling uses a gentle low-amplitude forward pull instead of vertical bounce.
        const float crawlBob=.008f*std::sin(phase)-.004f*std::cos(2*phase);
        const float lift=upright*stanceScale+crawlBob*crawl;
        // Arma pelvis-pivoted lean arc: leaning sideways drops upright/crouch eye along a
        // circular arc, while prone rolling onto an elbow lifts the shoulder slightly.
        const float leanArc=(-.055f+.019f*crouch)*lean*lean*(1.f-crawl)+.048f*std::abs(lean)*crawl;
        return stanceOffset+stepOffset+leanArc+camera*loose*loose*(strength*lift-.085f*settle);
    }
    float pitch(float ads) const {
        // Very light heel-strike pulse + landing dip; zero oscillating horizon bounce.
        const float loose=1-clamp(ads,0.f,1.f);
        const float stanceScale=1.f-.55f*crouch-.80f*crawl;
        const float nod=-(.0028f+.0040f*run)*std::cos(2*phase-.42f)*stanceScale;
        return camera*loose*loose*(strength*nod-.024f*settle-.155f*plant);
    }
    float roll(float ads) const {
        // Keep walking horizon level (no oscillating step/crawl roll), while deliberate
        // Q/E leaning tilts the camera cleanly into the corner (Arma 3 / Tarkov ~7 deg).
        const float loose=1-clamp(ads,0.f,1.f);
        const float strafeBank=camera*loose*loose*bank*(.012f+.006f*run);
        const float adsDamp=1.f-.26f*clamp(ads,0.f,1.f);
        const float leanTilt=lean*(.122f+.060f*crawl)*adsDamp;
        return strafeBank+leanTilt-camera*loose*loose*.107f*vaultBank;
    }
};
} // namespace dc
