#pragma once
#include <fstream>
#include "weather-fixture.hpp"

// The guide and its walk use the same player, light, surfaces, lens and gear
// as a raid. Remove the other actors and let the streets speak for themselves.
namespace dc {
inline void highcrossStart(App &app) {
    app.ui.w=stillWidth;
    auto &g=app.game;
    g.bits.district=mapSize::highcross;
    g.reset();
    if(!g.command(0,{Action::Deploy}))throw std::runtime_error("No survey loadout");
    for(int i=1;i<actors;++i)g.a[i]={};
    g.bits.doors=0x3fff;
    app.pack().vision=app.pack().torch=0;
    g.events.clear();
}

// Probe the actual footprint and support plane, including on upper floors.
inline void highcrossFooting(Actor &eye,Vec at,float height,WorldState bits,const string &id) {
    eye.deck=height;
    if(!standingRoom(at,height,bits))
        throw std::runtime_error("No footing "+id);
    eye.pos=at;
}

inline void highcrossSurvey(App &app,const string &folder,const string &path,int w=stillWidth) {
    const int h=w*9/16;
    Sheet frame(w,h);
    highcrossStart(app);
    auto &g=app.game;
    auto &eye=app.me();
    string id;
    Vec at,aim;
    float pitch,height;
    int weather,night,time,gun,count=0;
    std::ifstream in(path);
    while(in>>id) {
        if(id.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-")!=string::npos ||
           !(in>>at.x>>at.z>>aim.x>>aim.z>>pitch>>weather>>night>>time>>height>>gun) ||
           weather<0 || weather>int(storm::Sky::Aurora) || !dist(aim,at) || height<0)
            throw std::runtime_error("Invalid Highcross view "+id);
        g.night=bool(night);
        weatherTest::opening(g.bits,storm::Sky(weather));
        highcrossFooting(eye,at,height,g.bits,id);
        g.time=time;
        View v{};
        v.menu=false;
        ultraStill(v,!gun);
        v.time=g.time*tick;
        v.pitch=eye.pitch=pitch;
        v.yaw=eye.yaw=std::atan2(aim.x-at.x,at.z-aim.z);
        app.scene.updateEffects(g,tick,0);
        app.scene.render(g,0,v,w,h);
        frame.take(0,0,w,h);
        if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("Cannot render Highcross view "+id);
        frame.save(folder+id);
        count++;
    }
    if(!count || !in.eof())throw std::runtime_error("Cannot read Highcross camera file");
}

// walk.txt: name, ticks, from/to, corresponding aim points and pitches,
// forecast, night, deck, show weapon, start tick. Coordinates in metres.
template<class Frame>
void highcrossWalk(App &app,const string &plan,std::ostream &audio,Frame frame) {
    highcrossStart(app);
    auto &g=app.game;
    auto &eye=app.me();
    auto &pack=app.pack();
    auto &mix=app.audio.mixer;
    if(!mix.stormAudio.ready())throw std::runtime_error("Missing weather recordings");
    std::ifstream in(plan);
    string id;
    Vec a,b,u,v;
    int ticks,weather,night,weapon,start,shots=0;
    float left,right,height;
    while(in>>id) {
        if(!(in>>ticks>>a.x>>a.z>>b.x>>b.z>>u.x>>u.z>>v.x>>v.z>>
                left>>right>>weather>>night>>height>>weapon>>start) ||
           ticks<2 || ticks%2 || weather<0 || weather>int(storm::Sky::Aurora) ||
           !dist(a,u) || !dist(b,v) || height<0 || start<0)
            throw std::runtime_error("Bad walk "+id);
        g.night=night;
        weatherTest::opening(g.bits,storm::Sky(weather));
        View view{};
        view.menu=false;
        ultraStill(view,!weapon);
        pack.walk=0;
        float angle=std::atan2(u.x-a.x,a.z-u.z);
        float turn=std::remainder(std::atan2(v.x-b.x,b.z-v.z)-angle,2*pi);
        std::cout<<id<<" / "<<ticks<<" ticks"<<std::endl;
        for(int i=0;i<ticks;++i){
            g.time=start+i;
            float t=float(i)/(ticks-1),ease=Haunting::curve(t);
            Vec before=eye.pos;
            highcrossFooting(eye,a+(b-a)*(.8f*t+.2f*ease),height,g.bits,id);
            view.time=g.time*tick;
            view.yaw=eye.yaw=angle+turn*ease;
            view.pitch=eye.pitch=left+(right-left)*ease;
            float travel=i?std::hypot(dist(before,eye.pos),elevation(before,g.bits)-elevation(eye.pos,g.bits)):0;
            eye.speed=travel/tick;
            pack.walk+=travel;
            gaitPhase(eye,travel);
            if(pack.footfall(eye,false))
                g.emit(Sound::Step,0,eye.pos,loud(pack,eye),pack.load());
            view.gait.update(eye,pack,Input{},eye.yaw,tick,false,eye.floor(g.bits));
            auto hit=storm::latest(g.bits,g.time);
            if(hit.frame==g.time)storm::discharge(g,hit);
            mix.ambience(eye,pack,g.time,0,g.bits,g.switchboard,&g);
            for(const auto &e:g.events)mix.sound(e,eye,0,g.bits,g.time);
            g.events.clear();
            constexpr int samples=Mixer::hz/60;
            array<float,2*samples> sound{};
            mix.mix(sound.data(),samples);
            for(int k=0;k<samples;++k){
                int cut=std::min(i*samples+k,(ticks-i)*samples-k-1);
                float ramp=Haunting::curve(cut/2400.f);
                sound[2*k]*=ramp;
                sound[2*k+1]*=ramp;
            }
            audio.write(reinterpret_cast<const char*>(sound.data()),sizeof(sound));
            if(!audio)throw std::runtime_error("Cannot save walk recording");
            frame(view,i%2==0);
        }
        ++shots;
    }
    if(!shots || !in.eof())throw std::runtime_error("Cannot read Highcross walk");
}
} // namespace dc
