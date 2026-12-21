#pragma once
#include "storm.hpp"
namespace dc {
// Recreate the conditions that produced detached outlines in the fog.
// Use real street fixtures and standing space on the current raid plans.
inline void stormSurvey(App &app,const string &folder) {
    if(glGetUniformLocation(app.scene.program,"silhouettes")!=-1)
        throw std::runtime_error("Fog silhouette sampler still active");
    auto &g=app.game;
    constexpr int w=1280,h=720;
    Sheet frame(w,h);
    app.ui.w=w;
    for(int area=0;area<districtCount;++area) {
        const auto &m=trial::layout(area);
        g.bits.district=area;
        g.reset();
        g.round=1;
        g.a={};g.beacons={};
        app.pack().torch=app.pack().vision=0;
        Actor &eye=g.a[0],&other=g.a[clients];
        eye.hp=maxHealth;
        Vec camera{},subject{},flare{};
        bool found=false;
        for(auto i:m.streetlights) {
            Vec lamp=m.lamps.at(i);
            for(int j=0;j<16;j++) {
                float yaw=j*pi/8;
                Vec forward=front(yaw);
                subject=lamp+forward*2.25f;
                camera=subject+right(yaw)*3.75f-forward*2.2f;
                flare=subject-forward*1.55f;
                if(blocked(camera,g.bits,.5f) || blocked(subject,g.bits,.5f) ||
                   blocked(flare,g.bits,.3f) || sheltered(subject,g.bits) ||
                   !clear(camera,subject,g.bits) || !clear(camera,flare,g.bits) ||
                   !clear(flare,subject,g.bits))continue;
                other.pos=subject;other.yaw=yaw+.85f;
                found=true;break;
            }
            if(found)break;
        }
        if(!found)throw std::runtime_error("No clear lamp and actor view");
        auto strike=storm::latest(g.round,area,35*60);
        for(int quality:{View::Low,View::Ultra}) {
            const string key=folder+"YBM"[area]+(quality==View::Low?"-low-":"-ultra-");
            auto shoot=[&](const char *label,Vec from,Vec aim,float pitch,bool flashes=true){
                if(blocked(from,g.bits))throw std::runtime_error(key+label+" blocked");
                View v{};
                v.menu=false;v.cleanPlate=true;v.quality=quality;
                v.time=g.time*tick;v.lightning=flashes;
                eye.pos=from;
                v.pitch=eye.pitch=pitch;
                v.yaw=eye.yaw=std::atan2(aim.x-from.x,from.z-aim.z);
                app.scene.updateEffects(g,tick,0);
                app.scene.render(g,0,v,w,h);
                float exposure=-1;
                glGetUniformfv(app.scene.program,app.scene.u.flash,&exposure);
                const bool lit=flashes && storm::flash(strike,g.time)>0;
                if(lit ? !(exposure>0) : exposure!=0)throw std::runtime_error(key+label+" flash intensity");
                frame.take(0,0,w,h);
                frame.save(key+label);
            };
            g.time=431;g.night=false;
            other.hp=maxHealth;other.look=23;other.faction=1;
            shoot("lamp",camera,subject,-.102f);
            g.beacons[0]={flare,g.time+500,Flare};
            shoot("flare",camera,subject,-.102f);
            other.look=0;other.faction=2;
            g.beacons[0].kind=Glowstick;
            shoot("glowstick",camera,subject,-.102f);
            g.beacons={};
            g.time=strike.frame+6;
            shoot("street-flash",camera,subject,-.102f);
            g.night=true;
            shoot("night-flash",camera,subject,-.102f);
            shoot("night-off",camera,subject,-.102f,false);
            other.hp=0;
            shoot("lightning",camera,strike.origin,.355f);
        }
    }
}
}
