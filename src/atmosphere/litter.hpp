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
    static void travel(Piece &s,WorldState bits,float dt){
        auto clear=[&](Vec p){
            float y=elevation(p,bits);
            if(std::abs(s.y-y)>.13f || !legal(p,bits,.095f))return false;
            s.at=p;s.y=y;
            return true;
        };
        Vec next=s.at+s.vel*dt;
        if(clear(next))return;
        // Catch against a real edge. Keep the motion along the wall and
        // let the airborne piece finish turning and descending on its own.
        s.stuck=true;
        if(!s.h){s.vel={};return;}
        if(std::abs(s.vel.x)>.01f && clear({next.x,s.at.z}))
            s.vel={s.vel.x*.82f,-s.vel.z*.21f};
        else if(std::abs(s.vel.z)>.01f && clear({s.at.x,next.z}))
            s.vel={-s.vel.x*.21f,s.vel.z*.82f};
        else s.vel=s.vel*-.21f;
    }
    static void drift(Piece &s,Vec wind,float gust,float wet,WorldState bits,float dt,float t){
        const bool light=s.kind==Leaf || s.kind==Seed;
        const float phase=unit01(s.seed+8);
        float push=0;
        if(!s.h && !s.stuck){
            const float local=s.at.x*wind.x+s.at.z*wind.z;
            const float swell=.77f+.23f*std::sin(2.7f*t-.51f*local+phase);
            const float lift=gust*(swell+.16f*gust)-s.weight-(light?.056f:.16f)*wet;
            // Only the loose patch on the ground can feed another lift.
            // The distance to the patch never constrains a flight.
            if(lift>0){
                float reach=1.8f+2.1f*unit01(s.seed+27);
                push=lift*(1-storm::ease(reach*.54f,reach,dist(s.at,s.origin)));
            }
            if(push>.071f && std::sin(t*6.3f+phase*36)>.29f)
                s.vy=std::min(5.9f,(light?6.4f:5.9f)*push+1.32f*phase);
        }
        const bool airborne=s.h>0 || s.vy>0;
        if(!airborne && !push && !s.vel.x && !s.vel.z)return;
        float along=push*3.1f,drag=7.6f+wet*2.4f,slip=0;
        if(airborne){
            // The broad face brakes a fall. A leaf flutters more slowly
            // to earth than a stiff ticket or a sodden wrapper.
            const float wave=std::sin((4.4f+2.6f*phase)*t+phase*37);
            const float terminal=(light?1.03f:1.36f)+s.weight+.58f*wet+.23f*wave;
            s.vy-=dt*(6.4f+s.vy*(s.vy>0?.43f:6.4f/terminal));
            s.h+=dt*s.vy;
            if(s.h<=0){s.h=0;s.vy=0;}
            // Carry momentum beyond the gust. As the scrap banks,
            // some of its fall becomes a sideways glide.
            const float air=s.stuck?0:gust;
            along=3.38f*air;
            drag=1.24f+1.96f*air;
            if(!s.stuck)slip=wave*(light?3.7f:2.75f)*clamp(-s.vy,0.f,1.f);
        }
        const float cross=std::sin(t*3.7f+phase*32)*.45f*along;
        s.vel=s.vel+(wind*along-s.vel)*(dt*drag)+Vec{-wind.z,wind.x}*(dt*(cross*drag+slip));
        float speed=s.vel.len();
        if(!s.h && speed<.018f){s.vel={};return;}
        s.flip+=dt*(speed*1.47f+s.h*4.6f+std::min(1.f,s.h*9))*(phase<.5f?1:-1);
        travel(s,bits,dt);
    }
    static void disturb(Piece &s,Vec wind,float gust,float wet,WorldState bits,float dt,float seconds){
        if(dt<=0 || (!s.h && !s.vel.x && !s.vel.z && (s.stuck || gust*(1+.16f*gust)<=s.weight)))return;
        // Bound collision travel and resolve the gust tail even at 10 fps.
        while(dt>0){
            const float step=std::min(tick,dt);
            dt-=step;
            drift(s,wind,gust,wet,bits,step,seconds-dt);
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
            const Vec delta=s.at-here,bed=s.origin-here;
            const float range=delta.len(),source=bed.len();
            const bool inView=range<12.5f && delta.x*dir.x+delta.z*dir.z>=-.5f;
            // A departing leaf must not take the stationary bed with it.
            if(!inView && (!s.bed || source>=11.6f || bed.x*dir.x+bed.z*dir.z<-1.f))return;
            float a=inView?(1-storm::ease(9.3f,12.5f,range))*sourceFade(source):0.f;
            ++fx.visible;
            draw(pen,s,source,a*.94f,bits);
        };
        for(int i=0;i<budget;i++){
            step(pieces[i]);
            step(neighbours[i]);
        }
    }
};
}
