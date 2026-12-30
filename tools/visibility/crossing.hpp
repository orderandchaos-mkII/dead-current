#pragma once
#include "app.hpp"
#include "foliage.hpp"
#include "storm.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>

namespace survey {
// Cross a real crown four times in rain. Keep the same player, weapon,
// weather and root through every turn. No teleport between passes.
template<class Shot> void crossing(dc::App &app,int area,const Shot &shot) {
    using namespace dc;
    auto &g=app.game;
    auto &me=g.a[0];
    auto &v=app.v;
    const bool city=area==mapSize::highcross;
    const Vec root=city?Vec{393.072f,350.186f}:Vec{-180.139f,-390.237f};
    const float yaw=city?3.944725f:6.03912f;
    const Vec dir=front(yaw);
    for(int i=1;i<actors;++i)g.a[i].hp=0;
    g.walking=true;
    g.night=false;
    g.time=500;
    g.events.clear();
    me.pos=root-dir*2.35f;
    me.yaw=yaw;
    me.pose=0;
    me.deck=me.jump=0;
    if(brushPace(me,g.bits,false)!=1.f || !standingRoom(me.pos,0,g.bits))
        throw std::runtime_error("Blocked start on the foliage route");
    for(int seed=0;seed<1024;++seed) {
        g.bits.weatherSeed=seed;
        const auto cell=storm::cell(g.bits,g.time);
        if(cell.sky==storm::Sky::Rain && cell.from==cell.sky && cell.end>g.time+1200)break;
        if(seed==1023)throw std::runtime_error("No settled rain for the crossing");
    }
    const auto advance=[&](const char *label,float heading,bool moving,bool sprint) {
        const auto start=std::chrono::steady_clock::now();
        v.yaw=heading;
        v.pitch=-.16f;
        const Input in{heading,v.pitch,0,int8_t(moving),0,uint8_t(sprint)};
        g.input[0]=in;
        g.step();
        int contact=-1;
        for(const auto &e:g.events)
            if(e.who==0 && e.kind==Sound::Foliage && e.tone==leafSound::Brush)contact=e.mass;
        // Feed the solo HUD, camera and mixer the step we just simulated.
        // Avoid a second step from SDL keyboard state.
        auto gait=v.gait;
        app.debt=-tick;
        app.update(tick);
        app.controls=in;
        gait.update(me,g.p[0],in,heading,tick,false,me.floor(g.bits));
        v.gait=gait;
        if(!app.alive || app.page!=Raid || storm::sample(g.bits,g.time,me.pos).rain<=0.f)
            throw std::runtime_error("Interrupted wet foliage route");
        shot(label,start);
        return contact;
    };
    for(int i=0;i<45;++i)advance("warmup",yaw,false,false);
    std::cerr<<"scene,"<<app.scene.width<<'x'<<app.scene.height<<'\n';
    struct Pass {const char *name;int pose;leafSound::Gait gait;};
    const Pass passes[]={{"walk",0,leafSound::Walk},{"crouch",1,leafSound::Sneak},
                         {"crawl",2,leafSound::Crawl},{"sprint",0,leafSound::Run}};
    for(int i=0;i<4;++i) {
        const auto &pass=passes[i];
        if(me.pose!=pass.pose && !g.command(0,{Action::Pose,pass.pose}))
            throw std::runtime_error("Could not change stance on the foliage route");
        const float heading=yaw+i*pi;
        if(i)for(int f=1;f<=42;++f)
            advance("turn",heading-pi*(1.f-f/42.f),false,false);
        int contacts=0;
        float nearest=10;
        bool crossed=false;
        for(int f=0;f<420;++f) {
            if(advance(pass.name,heading,true,pass.gait==leafSound::Run)==pass.gait)++contacts;
            const auto d=me.pos-root;
            nearest=std::min(nearest,d.len());
            if(d.len()<.45f) {
                const auto &touches=app.scene.brushTouches;
                if(std::none_of(touches.begin(),touches.end(),[&](const auto &touch) {
                    return dist(touch.root,root)<.003f && touch.packed>0;
                }))throw std::runtime_error("Missing branch movement during crossing");
            }
            if((d.x*dir.x+d.z*dir.z)*(i%2?-1:1)>2.1f) {
                crossed=true;
                break;
            }
        }
        if(!crossed || nearest>.12f || !contacts || me.pose!=pass.pose)
            throw std::runtime_error(std::string("Incomplete bush crossing on ")+pass.name);
        std::cerr<<"crossing,"<<pass.name<<','<<contacts<<','<<nearest<<'\n';
    }
}
}
