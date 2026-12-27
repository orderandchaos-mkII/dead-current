#pragma once
#include "scraps.hpp"
#include "dust.hpp"

namespace dc::atmosphere {
struct LitterPool : Scraps {
    YardDust dust{};
    Piece can;
    float roll=0,rest=0;
    // A dented red tin, turned on its side. The ridges and body get
    // different colours so rotation remains legible at typical distances.
    void tin(Stream &pen,Vec down,WorldState bits) {
        V3 p=mist::point(can.at,elevation(can.at,bits)+.042f+can.h);
        V3 axis{down.z,0,-down.x},up{0,1,0},f=mist::point(down,0);
        pen.quad(p-up*(.036f+can.h),axis*.13f,f*.097f,{.018f,.024f,.04f},.61f,2);
        constexpr int sides=10;
        auto rim=[&](int i){
            const float a=i*2*pi/sides+roll;
            return (f*std::sin(a)+up*std::cos(a))*(i==2?.033f:.04f);
        };
        for(int i=0;i<sides;i++){
            V3 a=rim(i),b=rim((i+1)%sides);
            V3 q=p+(a+b)*.5f,d=(b-a)*.5f;
            float k=clamp(.65f+(a.y+b.y)*5,.23f,1.f);
            V3 tin=V3{.7f,.72f,.75f}*k;
            const V3 normal=V3::unit(a+b);
            auto vertex=[&](float side,int end){
                const float u=.5f+.5f*side,v=float(i+end)/sides;
                return dc::Vertex{p+(end?b:a)+axis*(side*.065f),{u,v,.72f+.36f*k},
                                  normal,153,{u,v,32}};
            };
            for(auto v:{vertex(-1,0),vertex(1,0),vertex(1,1),vertex(-1,0),vertex(1,1),vertex(-1,1)})
                pen.solids.push_back(v);
            for(float side:{-1.f,1.f}){
                V3 end=q+axis*(side*.067f);
                V3 x=axis*.004f;
                for(auto v:{end-x-d,end+x-d,end+x+d,end-x-d,end+x+d,end-x+d})
                    pen.solids.push_back({v,tin,normal,3});
                V3 c=p+axis*(side*.071f);
                for(auto v:{c,c+a,c+b})pen.solids.push_back({v,tin,axis*side,3});
            }
        }
    }

    void beverage(Stream &pen,const Camera &cam,Vec wind,float gust,WorldState bits,float dt,Scene &fx){
        const Vec here=mist::xz(cam.eye);
        fx.rollSpeed=0;
        if(can.live && dist(can.at,here)>18){can={};fx.impact=0;}
        if(!can.live){
            if(fx.canShot){
                // Fixed mark in front of Parcel Exchange for the sound check.
                can.at=Vec{-115.36f,-6.37f}-wind*1.39f;
                can.live=legal(can.at,bits);
            }else if(!fx.directed){
                for(auto &tile:cells){
                    if(tile.canTaken || tile.seed%47)continue;
                    Vec at{(tile.x+.51f)*extent,(tile.z+.32f)*extent};
                    if(dist(at,here)>16 || ground(at,bits)!=Road || !legal(at,bits))continue;
                    can.at=at;can.live=true;tile.canTaken=true;
                    break;
                }
            }
            if(!can.live)return;
            roll=rest=0;
        }
        // Resolve contacts in small steps even when a render frame takes
        // 100 ms. Once at rest a dented rim needs a fresh gust to roll.
        while(dt>0){
            const float step=std::min(tick,dt);
            rollTin(wind,gust,bits,step,fx);
            dt-=step;
        }
        fx.can=can.at;
        fx.rollSpeed=can.vel.len()*(can.h>.004f?.13f:1.f);
        tin(pen,wind,bits);
    }
    void rollTin(Vec wind,float gust,WorldState bits,float dt,Scene &fx){
        const float speed=can.vel.len();
        const float push=gust<.41f && speed<.04f?0.f:std::max(0.f,gust-.31f);
        can.vel=can.vel+wind*(push*2.4f*dt)-can.vel*(dt*(push>0?.9f:1.8f));
        if(speed<.015f && push<=0)can.vel={};
        Vec next=can.at+can.vel*dt;
        rest-=dt;
        bool contact=speed>.01f && (!legal(next,bits,.084f) ||
              std::abs(elevation(next,bits)-elevation(can.at,bits))>.052f);
        auto hit=[&](float strength){
            fx.impact=std::max(fx.impact,strength);
            ++fx.contacts;
            rest=.16f;
        };
        if(contact) {
            if(rest<=0 && speed>.32f)hit(.62f*speed);
            can.vel=can.vel*-.48f;
            can.vy=.38f*speed;
        } else can.at=next;
        const float previous=roll;
        roll+=dt*(can.vel.x*wind.x+can.vel.z*wind.z)/.04f;
        // A dent lifts the rim once per revolution. Slow rolls
        // settle quietly. Never turn these local sounds into AI cues.
        if(speed>.68f && rest<=0 && int(previous/(2*pi))!=int(roll/(2*pi)) && can.h<=.002f){
            can.vy=.21f+.26f*std::min(speed,2.f);
            rest=.03f;
        }
        if(can.h<=0 && can.vy<=0)return;
        can.vy-=9.81f*dt;can.h+=can.vy*dt;
        if(can.h<=0) {
            can.h=0;
            if(can.vy<-.31f && rest<=0)hit(-can.vy*.68f);
            can.vy=can.vy<-.63f?-can.vy*.29f:0.f;
        }
    }
    static void disturb(Piece &s,Vec wind,float gust,float wet,WorldState bits,float dt,float seconds){
        if(dt<=0)return;
        float speed=s.vel.len();
        if(s.stuck && speed==0 && !s.h)return;
        const bool light=s.kind==Leaf || s.kind==Seed;
        const float phase=unit01(s.seed+8),t=seconds;
        const float local=s.at.x*wind.x+s.at.z*wind.z;
        const float swell=.77f+.23f*std::sin(2.7f*t-.51f*local+phase);
        const float lift=gust*(swell+.16f*gust)-s.weight-(light?.056f:.16f)*wet;
        const float push=s.stuck?0.f:std::max(0.f,lift);
        if(!s.h && !push && !speed)return;
        if(!s.h && push>.071f && std::sin(t*6.3f+phase*36)>.29f)
            s.vy=std::min(5.9f,(light?6.4f:5.9f)*push+1.32f*phase);
        s.vy-=dt*6.4f;
        s.h+=dt*s.vy;
        if(s.h<=0){s.h=0;s.vy=0;}
        const float along=s.stuck?0:s.h>0?.48f+gust*2.94f:push*3.1f;
        const float cross=std::sin(t*3.7f+phase*32)*.45f*along;
        const Vec target=wind*along+Vec{-wind.z,wind.x}*cross;
        s.vel=s.vel+(target-s.vel)*std::min(1.f,dt*(s.h>0?3.2f:8.6f));
        speed=s.vel.len();
        if(speed<.018f){s.vel={};return;}
        const Vec p=s.at+s.vel*dt;
        const float y=elevation(p,bits);
        if(dist(p,s.origin)>3.36f || std::abs(s.y-y)>.13f || !legal(p,bits,.095f)){
            s.vel={};s.stuck=true;s.vy=std::min(0.f,s.vy);
        } else {
            s.at=p;s.y=y;
            s.flip+=dt*(speed*1.47f+s.h*5.4f)*(phase<.5f?1:-1);
        }
    }
    void advance(Stream &pen,const Camera &cam,const storm::Weather &weather,float gust,
                 const Game &g,int id,float dt,Scene &fx) {
        const WorldState bits=g.bits;
        const Vec here=mist::xz(cam.eye),dir=mist::xz(cam.z);
        const auto &actor=g.a[id];
        const float wet=storm::ease(.14f,.78f,weather.level);
        const float light=(1-.17f*weather.cover-.12f*wet)*(g.night?.31f:1.f);
        if(district!=bits.district){
            can={};dust={};
        }
        locate(here,bits,fx.count);
        fx.settled=fx.moving=fx.organic=fx.loose=fx.dust=fx.visible=0;
        const Vec wind=weather.wind;
        const bool grounded=actor.hp>0 && actor.deck<.12f && actor.jump<.09f;
        dust.advance(pen,*this,cam,wind,gust,(1-wet)*(1-storm::ease(.02f,.26f,weather.rain)),
                     light,bits,dt,grounded,fx);
        beverage(pen,cam,wind,gust,bits,dt,fx);
        auto step=[&](Piece &s){
            if(!s.live)return;
            float was=s.h;
            disturb(s,wind,gust,wet,bits,dt,fx.seconds);
            if(!was && s.h>0 && s.vy>2.25f && wet<.03f && weather.rain<.02f
                    && dist(here,s.at)<10 && apron(s.at,bits))
                dust.lift(s.at,wind*gust,.62f,.34f,mill(s.at,bits),s.seed);
            if(s.h>0 || s.vel.len()>0)++fx.moving;
            else ++fx.settled;
            if(s.organic())++fx.organic;
            if(!s.stuck)++fx.loose;
            const Vec delta=s.at-here;
            const float range=delta.len();
            if(range>12.5f || delta.x*dir.x+delta.z*dir.z<-.5f)return;
            float a=1-storm::ease(9.3f,12.5f,range);
            ++fx.visible;
            draw(pen,s,here,a*.94f,bits);
        };
        for(int i=0;i<budget;i++){
            step(pieces[i]);
            step(neighbours[i]);
        }
    }
};
}
