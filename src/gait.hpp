#pragma once
#include "game.hpp"

namespace dc {
// First-person presentation only. The feet use the exact simulation
// stride, including slope, blocked steps, prediction and reconciliation.
// The springs run at presentation rate. They never steer the muzzle ray.
struct Gait {
    float scale=1, camera=.35f;
    float phase=0, move=0, run=0, side=0, impact=0, turn=0;
    float strength=0, rotation=0, lastYaw=0, drop=0, settle=0;
    bool active=false, airborne=false;

    void reset() {
        const float arms=scale,view=camera;
        *this={};
        scale=arms;
        camera=view;
    }
    void update(const Actor &a,const Player &p,const Input &in,float yaw,float dt,bool held=false) {
        if(held || a.fall.active() || a.hp<=0){reset();return;}
        if(dt<=0)return;
        const float travel=Player::stepLength(a);
        const float contact=pi*(p.leadFoot+clamp(p.walk/travel,0.f,1.f));
        if(!active) {
            phase=contact;
            lastYaw=yaw;
            active=true;
        }
        const float rotationRate=std::remainder(yaw-lastYaw,2*pi)/dt;
        lastYaw=yaw;
        const float speed=a.jump>0?0:std::min(a.speed,7.1f);
        const float target=speed<.02f?0:clamp(speed/3.4f,0.f,1.f);
        auto approach=[dt](float &n,float goal,float k) {
            n+=(goal-n)*(1-std::exp(-dt*k));
            if(std::abs(n-goal)<.0001f)n=goal;
        };
        // Free-running interpolation avoids a 60 Hz tick staircase. Correct
        // small errors along the shortest arc when the sprint length changes.
        if(speed>0)phase+=pi*speed*dt/travel;
        phase+=std::remainder(contact-phase,2*pi)*(1-std::exp(-dt*24));
        phase=std::fmod(phase+2*pi,2*pi);
        approach(strength,target, target>strength ? 16 : 14);
        approach(run,in.sprint && !in.ads && !a.pose && speed>4 ? 1.f:0.f,12);
        approach(side,speed>0?float(in.x)*(in.z?.7071f:1.f):0,14);
        approach(rotation,clamp(rotationRate/4.5f,-1.f,1.f),16);
        turn=rotation*scale;
        move=strength*scale;
        if(a.jump>0)drop=std::max(drop,-p.vy);
        if(airborne && !a.jump) {
            settle=clamp(drop/4.8f,.3f,1.f);
            drop=0;
        } else approach(settle,0,13);
        airborne=a.jump>0;
        impact=settle*scale;
    }
    float eye(float ads) const {
        // Keep the horizon level and the view stable at the sight. The
        // spring of the arms carries most of the effort of locomotion.
        float loose=1-clamp(ads,0.f,1.f);
        float lift=-(.013f+.012f*run)*std::cos(2*phase-.46f)+.002f*std::sin(phase);
        return camera*loose*loose*(strength*lift-.028f*settle);
    }
};
} // namespace dc
