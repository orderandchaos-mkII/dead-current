#pragma once
#include "audio.hpp"
#include "weather-fixture.hpp"
#include "acoustic-space.hpp"
#include <fstream>
#include <iostream>

namespace dc {
// Leave the west door of a Switchyard room, listen outside, then get
// inside and close it before the second discharge. The actual aperture
// and footfall surface follow the moving leaves and the listener.
inline void weatherGate(Game &g,Mixer &mix,std::ostream &audio) {
    g.bits.district=0;g.round=0;g.reset();
    g.a={};g.bits.doors=0;
    auto &eye=g.a[0];
    eye.hp=maxHealth;
    const auto &map=acoustic::plan(g.bits);
    auto gate=std::find_if(map.portals.begin(),map.portals.end(),[](auto &p){return p.gate==8;});
    if(gate==map.portals.end())throw std::runtime_error("Missing Switchyard gate");
    float yaw=std::atan2(gate->outward.x,-gate->outward.z);
    auto &listener=g.p[0];
    listener.walk=0;
    const auto c=weatherTest::squall(g.bits);
    const int start=weatherTest::first(g.bits,c.start).frame-4*60;
    constexpr int length=22*60;
    for(int i=0;i<length;i++){
        g.time=start+i;
        auto ease=[&](float from,float to){return storm::ease(from,to,i/60.f);};
        float at=-1.43f+4.12f*(ease(2.57f,5.10f)-ease(10.55f,13.08f));
        Vec before=eye.pos;
        eye.pos=gate->at+gate->outward*at;
        float travel=i?std::hypot(dist(before,eye.pos),elevation(before,g.bits)-elevation(eye.pos,g.bits)):0;
        eye.speed=travel/tick;
        listener.walk+=travel;
        eye.yaw=yaw+1.25f*(1-ease(.61f,1.65f))+1.88f*ease(5.16f,6.43f)
                +(pi-1.88f)*ease(9.21f,10.5f)-pi*ease(13.17f,14.28f);
        g.slideDoors();
        if(i==111 || i==875)g.shiftDoor(gate->gate);
        if(blocked(eye.pos,g.bits))throw std::runtime_error("Blocked weather walk");
        if(listener.footfall(eye,false))
            g.emit(Sound::Step,0,eye.pos,loud(listener,eye),listener.load());
        auto hit=storm::latest(g.bits,g.time);
        if(g.time==hit.frame)storm::discharge(g,hit);
        mix.ambience(eye,g.p[0],g.time,0,g.bits,g.switchboard,&g);
        for(auto &e:g.events)mix.sound(e,eye,0,g.bits,g.time);
        g.events.clear();
        array<float,1600> samples;
        mix.mix(samples.data(),800);
        for(int k=0;k<800;++k){
            float ramp=Haunting::curve(std::min(i*800+k,(length-i)*800-k-1)/24000.f);
            samples[2*k]*=ramp;samples[2*k+1]*=ramp;
        }
        audio.write(reinterpret_cast<const char *>(samples.data()),sizeof(samples));
    }
    if(!audio)throw std::runtime_error("Gate mix write failed");
}

// One camera track for the desktop survey and the headless stereo render.
// Simulate the listener at 60 Hz, including the ticks between video frames.
template<class Camera>
void weatherFilm(Game &g,Mixer &mix,std::ostream &audio,Camera camera) {
    if(!mix.stormAudio.ready())throw std::runtime_error("Missing weather recordings");
    constexpr int seconds[]={46,7,10,9};
    int count=0;
    for(int shot=0;shot<4;++shot) {
        int district=shot==0?0:shot==3?2:1;
        g.bits.district=district;g.round=0;g.reset();
        int start=0;
        storm::StormStrike crawler;
        if(shot==0) {
            auto c=weatherTest::squall(g.bits);
            start=weatherTest::first(g.bits,c.start).frame-28*60;
        } else if(shot==2) {
            crawler=weatherTest::crawler(g.bits);
            start=crawler.frame-3*60;
        } else weatherTest::opening(g.bits,shot==1?storm::Sky::Glass:storm::Sky::Aurora);
        int ticks=60*seconds[shot];
        g.a={};g.beacons={};g.night=false;
        auto &eye=g.a[0];eye.hp=maxHealth;
        eye.pos=shot==0?Vec{97.15f,-48}:shot==3?Vec{52,-158}:Vec{65,45};
        if(blocked(eye.pos,g.bits))throw std::runtime_error("Camera blocked");
        auto &p=g.p[0];p.torch=p.vision=0;
        auto target=crawler.origin;
        float angle=std::atan2(target.x-eye.pos.x,eye.pos.z-target.z);
        std::cout<<"Shot "<<shot<<" starts at "<<start<<" lasts "<<ticks<<" ticks"<<std::endl;
        for(int i=0;i<ticks;i++){
            g.time=start+i;
            float t=i/60.f,pan=Haunting::curve(float(i)/ticks);
            if(shot==0){
                eye.yaw=.556f+.183f*Haunting::curve((t-4)/22)-.061f*Haunting::curve((t-33)/11);
                eye.pitch=.144f+.154f*Haunting::curve((t-12)/14)-.098f*Haunting::curve((t-29)/6)+.108f*Haunting::curve((t-35)/4);
            }else if(shot==1){
                eye.yaw=.66f+.247f*pan;eye.pitch=.14f+.133f*pan;
            }else if(shot==2){
                eye.yaw=angle-.11f+.223f*pan;eye.pitch=.313f+.058f*pan;
            }else{
                eye.yaw=.222f+.26f*pan;eye.pitch=.156f+.232f*pan;
            }
            mix.ambience(eye,p,g.time,0,g.bits,g.switchboard,&g);
            const auto hit=storm::latest(g.bits,g.time);
            if(hit.frame==g.time){
                storm::discharge(g,hit);
                mix.sound(g.events.back(),eye,0,g.bits,g.time);
                g.events.clear();
                std::cout<<"strike "<<(count+i)/60.f<<" thunder "<<(count+i)/60.f+dist(hit.origin,eye.pos)/343.f<<std::endl;
            }
            array<float,1600> sound{};
            mix.mix(sound.data(),800);
            for(int k=0;k<800;k++){
                float cut=std::min(i*800+k,(ticks-i)*800-1-k);
                bool edge=(shot==0 && i<ticks/2) || (shot==3 && i>ticks/2);
                float ramp=Haunting::curve(cut/(edge?48000.f:5300.f));
                sound[2*k]*=ramp;sound[2*k+1]*=ramp;
            }
            audio.write(reinterpret_cast<char*>(sound.data()),sizeof(sound));
            if(!audio)throw std::runtime_error("Weather mix write failed");
            camera(eye, i%2==0);
        }
        count+=ticks;
    }
}
} // namespace dc
