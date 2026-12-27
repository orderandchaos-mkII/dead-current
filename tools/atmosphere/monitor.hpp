#pragma once
#include "atmosphere.hpp"
#include "audio.hpp"
#include <fstream>
namespace dc::lab {
// Stereo listening fx. It uses the game's mixer and wall paths. The
// ambient can spends at most one rolling voice and a brief contact voice.
struct Monitor {
    Mixer mixer;
    std::ofstream out;
    int previousStep=-1;
    Monitor(const string &assets,const string &path):mixer(assets,false),out(path,std::ios::binary){
        out.exceptions(std::ios::badbit|std::ios::failbit);
    }
    void mix(const Game &g,const Actor &beast,atmosphere::Scene &fx){
        const auto &ear=g.a[0];
        mixer.ambience(ear,g.p[0],g.time,0,g.bits,g.switchboard,&g);
        if(fx.directed){
            Vec wind=storm::sample(g.bits,g.time,ear.pos).wind;
            Vec side=right(ear.yaw);
            mixer.targetGust=fx.wind;
            mixer.targetCrosswind=-(wind.x*side.x+wind.z*side.z)*fx.wind;
        }
        for(const auto &e:g.events)mixer.sound(e,ear,0,g.bits,g.time);
        const int beat=beast.stride/32;
        if(beast.hp>0 && beat!=previousStep && previousStep>=0){
            Event e{beast.pos,.57f,Sound::Scrape,clients,ground(beast.pos,g.bits),0,0};
            e.tone=uint8_t(hollow(beast));e.take=uint8_t(g.time%4);
            mixer.sound(e,ear,0,g.bits,g.time);
        }
        previousStep=beast.hp>0?beat:-1;
        mixer.debris(ear,g.bits,fx);
        array<float,2*Mixer::hz/60> block;
        mixer.mix(block.data(),Mixer::hz/60);
        out.write(reinterpret_cast<const char*>(block.data()),sizeof(block));
    }
};
}
