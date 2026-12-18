#pragma once
#include "storm.hpp"
#include "mist.hpp"
namespace dc {
// Paired native scene views, including the accessibility setting. Look up
// the actual emitting vertices in the district instead of adding test lights.
template<class Shoot> void stormSurvey(App &app,const string &key,Shoot shoot) {
    auto &g=app.game;
    auto &v=app.v;
    const int area=g.bits.district;
    const auto &sources=trial::layout(area).sources;
    auto lamp=std::find_if(sources.begin(),sources.end(),[](auto &s){return s.kind==6;});
    if(lamp==sources.end())throw std::runtime_error("Missing work lamp");
    const int round=g.round;
    const bool flashes=v.lightning,night=g.night;
    g.round=1;g.time=431;g.night=false;
    v.lightning=true;v.flash=0;
    auto aim=[&](Vec camera,Vec target,float height){
        Vec d=target-camera;
        if(blocked(camera,g.bits))throw std::runtime_error("Storm camera obstructed");
        app.goTo(camera,std::atan2(d.x,-d.z),std::atan2(height-1.62f-elevation(camera,g.bits),d.len()),"");
    };
    auto shadow=[&](const char *label) {
        shoot(key+label);
        if(app.scene.veils.empty())throw std::runtime_error(key+label+" missing projected silhouette");
    };
    float yaw=(area?1:19)*pi/12;
    Vec p=lamp->pos,axis=front(yaw),side=right(yaw),subject=p+axis*2.45f;
    aim(subject,p+axis*9,2.3f);
    shadow("-lamp-self");
    Actor &other=g.a[clients];
    other={};other.hp=100;other.pos=subject;other.look=23;other.yaw=yaw+1.16f;
    bool found=false;
    for(float offset:{2.48f,2.14f,3.1f,-2.48f}) {
        Vec camera=p+side*offset-axis*.5f;
        if(blocked(camera,g.bits,.43f) || !clear(camera,subject,g.bits))continue;
        aim(camera,p+axis*4,1.6f);
        found=true;
        break;
    }
    if(!found)throw std::runtime_error("No clear view of lamp and actor");
    shadow("-lamp-raider");
    other.faction=2;other.look=0;other.speed=1;
    shadow("-lamp-hollow");
    other.hp=0;
    Vec from=world(g.bits).spawns[area?2:0];
    auto strike=storm::latest(g.round,area,35*60);
    g.time=strike.frame+6;
    aim(from,strike.origin,0);v.pitch=.265f;
    shoot(key+"-lightning");
    g.night=true;
    shoot(key+"-lightning-night");
    v.lightning=false;
    shoot(key+"-lightning-off");
    float exposure=-1;
    glGetUniformfv(app.scene.program,app.scene.u.flash,&exposure);
    if(exposure!=0)throw std::runtime_error("Disabled lightning emitted light");
    v.lightning=true;
    aim(from,from+(from-strike.origin),0);v.pitch=.019f;
    shadow("-lightning-shadow");
    g.time+=180;
    found=false;
    for(auto &s:sources)if(s.kind==7 && s.height>18 && !found) {
        for(float a=0;a<2*pi;a+=.21f) {
            Vec camera=s.pos+front(a)*124;
            if(blocked(camera,g.bits,.55f) || sheltered(camera,g.bits) || std::abs(camera.x)>200)continue;
            if(!mist::exposed(mist::point(camera,elevation(camera,g.bits)+1.62f),mist::point(s.pos,s.height),g.bits))continue;
            aim(camera,s.pos,s.height);
            shoot(key+"-beacon");
            found=true;
            break;
        }
    }
    if(!found)throw std::runtime_error("Missing long-range beacon");
    g.round=round;g.night=night;v.lightning=flashes;
}
}
