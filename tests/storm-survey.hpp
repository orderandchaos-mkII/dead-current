#pragma once
#include "puddles.hpp"
#include "weather-fixture.hpp"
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
        const auto squall=weatherTest::squall(g.bits);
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
        auto strike=weatherTest::first(g.bits,squall.start);
        for(int quality:{View::Low,View::Ultra}) {
            const string key=folder+"YBMH"[area]+(quality==View::Low?"-low-":"-ultra-");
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

// Sample the street and floor below the horizon. A sky-only colour change
// cannot satisfy the exterior check, nor can a screen fade pass the indoor one.
inline void weatherStudy(App &app,const string &folder) {
#ifdef DC_OFFSCREEN
    constexpr int w=1280,h=720;
#else
    constexpr int w=stillWidth,h=stillHeight;
#endif
    Sheet frame(w,h);
    auto &g=app.game;
    auto camera=[&](int district,Vec at,float yaw,float pitch){
        g.bits.district=district;
        g.round=0;
        g.reset();
        g.night=false;g.a={};g.beacons={};
        g.p[0].torch=g.p[0].vision=0;
        auto &eye=g.a[0];
        eye.hp=maxHealth;eye.pos=at;eye.yaw=yaw;eye.pitch=pitch;
        if(blocked(at,g.bits))throw std::runtime_error("Weather camera inside geometry");
        return weatherTest::squall(g.bits);
    };
    auto take=[&](const char *name,int time,bool flashes=true){
        g.time=time;
        View v;
        ultraStill(v);
        v.menu=false;v.time=g.time*tick;v.lightning=flashes;
        v.pitch=g.a[0].pitch;v.yaw=g.a[0].yaw;
        app.scene.updateEffects(g,tick,0);
        app.scene.render(g,0,v,w,h);
        frame.take(0,0,w,h);
        if(name)frame.save(folder+name);
        double sum=0;
        for(int y=h/10;y<h/3;++y)for(int x=w/8;x<w*7/8;++x){
            auto rgb=&frame.pixels[(y*w+x)*4];
            sum+=.2126*rgb[0]+.7152*rgb[1]+.0722*rgb[2];
        }
        return sum/((h/3-h/10)*(w*3/4));
    };
    auto y=camera(0,{97.15f,-48},.69f,.155f);
    double fair=take("clear",y.start-60);
    take("shelf",y.start+5*60);
    double dark=take("shadow",y.start+13*60);
    int strike=weatherTest::first(g.bits,y.start).frame+12;
    double lit=take("rubine",strike),off=take("no-flash",strike,false);
    take("rain",y.start+29*60);
    double returnLight=take("breaking",y.end+int(60*(y.next().change+32)));
    // Same street at deployment, with no preceding frames to warm up
    // the renderer or fill puddles. Check both channels sent to the GPU.
    auto opening=[&](storm::Sky sky,const char *name,bool wet) {
        weatherTest::opening(g.bits,sky);
        const double light=take(name,0);
        float water[2]{};
        glGetUniformfv(app.scene.program,app.scene.u.rainfallState,water);
        const auto air=storm::sample(g.bits,0,g.a[0].pos);
        if(water[0]!=rainfall::threshold(air.level) || water[1]!=air.rain || (water[1]>0)!=wet)
            throw std::runtime_error("Incorrect water or rain at deployment");
        return light;
    };
    double grey=opening(storm::Sky::Overcast,"overcast",false);
    opening(storm::Sky::Rain,"steady-rain",true);
    opening(storm::Sky::Rubine,"storm-start",true);
    camera(1,{65,45},.73f,.26f);
    weatherTest::opening(g.bits,storm::Sky::Glass);
    take("glass",16*60);
    const auto crawler=weatherTest::crawler(g.bits);
    auto target=crawler.origin-g.a[0].pos;
    g.a[0].yaw=std::atan2(target.x,-target.z);g.a[0].pitch=.31f;
    take("crawler",crawler.frame+19);
    camera(2,{52,-158},.36f,.185f);
    weatherTest::opening(g.bits,storm::Sky::Aurora);
    // At Luna Car Lift the moving hem crosses the lit top floor of
    // the tower. Both frames have the same exposure and no lightning.
    take(nullptr,10*60);
    const auto earlier=frame.pixels;
    take("aurora",13*60);
    auto motion=[&](int top){
        double sum=0;
        int n=0;
        // The readback is bottom-up. Use the same strip on either side
        // of the roofline, clear of the foreground lamp and cables.
        for(int y=top*h/100;y<(top+4)*h/100;++y)
            for(int x=39*w/100;x<46*w/100;++x)for(int c=0;c<3;++c){
                int at=((h-1-y)*w+x)*4+c;
                sum+=std::abs(int(frame.pixels[at])-int(earlier[at]));
                ++n;
            }
        return sum/n;
    };
    double sky=motion(16),tower=motion(30);
    std::cout<<"Meridian sky change "<<sky<<", tower "<<tower<<std::endl;
    if(!(sky>4 && tower<sky*.35))
        throw std::runtime_error("Moving sky must stop at the Meridian roofline");
    auto m=camera(2,{16.99f,-38.42f},-2.27759f,-.058f);
    double room=take("inside",40);
    double roomDark=take("shelter",m.start+32*60);
    std::cout<<"Street "<<fair<<" / "<<dark<<" / "<<returnLight<<", flash "<<lit
             <<" vs "<<off<<", room "<<room<<" / "<<roomDark<<std::endl;
    if(!(dark<fair*.91 && grey<fair*.94 && returnLight>dark*1.09 && lit>off*1.09 &&
          roomDark>room*.89 && roomDark<room*1.11))
        throw std::runtime_error("Sky exposure, flash controls or indoor light changed");
}
}
