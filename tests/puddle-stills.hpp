#pragma once
#include "stills.hpp"
#include "puddles.hpp"
#include "weather-fixture.hpp"
#include <chrono>
namespace dc {
// Use fixed viewpoints so water coverage and lighting are repeatable across
// builds. 'bench' measures the whole Eco scene, with no PNG work in the loop.
inline void puddleStills(App &app,const string &folder,const string &study) {
    const bool bench=study=="bench";
    struct Pass {const char *name;int district;Vec at;float yaw,pitch;};
    constexpr Pass views[]={
        {"lane",0,{-3,65},-.11f,-.4f},
        {"forecourt",0,{9.14f,-18.9f},.68f,-.29f},
        {"yard",0,{-13,25},-.36f,-.38f},
        {"flood",0,{41,55},-.15f,-.44f},
        {"silt",1,{-3,65},.30f,-.47f}
    };
    auto &g=app.game;
    for (const auto &s:views) {
        if(bench && s.district)continue;
        if(!bench && study!="all" && study!=s.name)continue;
        g=Game(1986);
        if(!g.selectDistrict(s.district)||!g.command(0,{Action::Deploy}))
            throw std::runtime_error("Cannot deploy");
        const int peak=weatherTest::squall(g.bits).start+70*60;
        for(int i=clients;i<actors;++i)g.a[i]={};
        g.events.clear();g.night=false;
        auto &a=g.a[0];a.pos=s.at;
        View v{};v.menu=false;v.pitch=a.pitch=s.pitch;v.yaw=a.yaw=s.yaw;
        v.quality=0;v.lightning=false;
        if(blocked(s.at,g.bits))std::cerr<<"Blocked view "<<s.name<<"\n";
        if(bench) {
            constexpr int frames=24;
            using Clock=std::chrono::steady_clock;
            Clock::time_point start{};
            int draws=0,tris=0;
            for(int i=-6;i<frames;++i) {
                g.time=peak-20+i*4;v.time=tick*g.time;
                v.yaw=s.yaw+.23f*std::sin(i*2*pi/frames);
                if(!i){glFinish();start=Clock::now();}
                app.scene.render(g,0,v,768,432);
                if(i>=0){draws+=app.scene.draws;tris+=app.scene.tris;}
            }
            glFinish();
            const auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            std::cout<<s.name<<","<<frames<<","<<ms/frames<<","<<draws/frames<<","<<tris/frames<<std::endl;
            continue;
        }
        auto take=[&](int time,int quality,const char *tag) {
            g.time=time;v.time=g.time*tick;v.quality=quality;
            app.scene.render(g,0,v,1280,720);
            Sheet sheet(1280,720);sheet.take(0,0,1280,720);
            sheet.save(folder+"rain-"+s.name+"-"+tag);
        };
        take(128,2,"dry");
        take(peak,2,"storm");
        take(peak,0,"eco");
    }
}
} // namespace dc
