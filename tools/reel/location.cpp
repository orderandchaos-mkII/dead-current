// Print the production mixer's weather and spot effects separately for the film.
// Render in 1/4-frame blocks: an exact 500 samples at 48 kHz and 24 fps.
#include "audio.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace dc;

static void render(bool weather) {
    Mixer m("build/assets/");
    m.master=.84f;
    m.shelter=.22f;
    if(!weather)m.environment=0;
    std::ofstream out(weather?"captures/local/showreel/air.f32":"captures/local/showreel/spot.f32",std::ios::binary);
    for(int n=0;n<4*720;n++) {
        const int f=n/4;
        const bool silt=f<60 || (f>=345 && f<480) || (f>=555 && f<585);
        const WorldState world(0xffff,silt);
        Actor ear;
        ear.pos={1,73};
        if(f<60)ear.pos={-55,-38};
        else if(f>=480 && f<525)ear.pos={-1,6};
        else if(f>=525 && f<555)ear.pos={41,51};
        else if(f>=555 && f<585)ear.pos={49,65};
        else if(f>=390 && f<480)ear.pos={-4,49};
        else if(f>=300 && f<345)ear.pos={0,40};
        else if(f>=240 && f<300){ ear.pos={-43.5f,-6.8f}; ear.yaw=-2.76f; }
        else if(f>=210 && f<240)ear.pos={-3,48};
        else if(f>=165 && f<210)ear.pos={1,69};
        else if(f>=120 && f<165)ear.pos={11,-21};
        m.insideRoom=f<60 || (f>=210 && f<240) || (f>=390 && f<525);
        m.targetGust=(f>=80 && f<164) || (f>345 && f<393) || f>555 ? .91f : .36f;
        m.targetHum=m.insideRoom?.016f:.002f;
        if(weather) {
            if(n==4*84 || n==4*359)
                m.sound({ear.pos+Vec{f<300?-15.f:29.f,-25},.85f,Sound::Thunder,-1,Road,0,0,0,uint8_t(f>300?3:1)},ear,0,world);
        } else if(n%4==0) {
            auto cue=[&](Sound id,float volume,int take=0,Vec d={},int tone=0,int weight=0,Floor ground=Road) {
                Event e{ear.pos+d,volume,id,int8_t(d.len()>.001f?7:0),ground,uint8_t(weight),0,uint8_t(tone),uint8_t(take)};
                m.sound(e,ear,0,world);
            };
            auto step=[&](int take,Floor floor,float level,Vec offset={},int gait=0,int load=22) {
                cue(Sound::Step,level,take%4,offset,gait,load,floor);
            };
            if(f==17 || f==34)m.play(m.coatDrop,{-.5f,1,3800,0},.071f,f==17?1.08f:.92f);
            if(f==41)cue(Sound::Answer,.076f,0,{-1,-2});
            if(f>=62 && f<120 && (f-62)%8==0)
                step((f-62)/8,Road,.81f,{1.6f-(f-62)*.04f,-3},0,17);
            if(f==118)cue(Sound::BreathRasp,.51f,1,{4,-6});
            if(f==133 || f==141 || f==158)
                m.play(m.coatDrop,{.44f,1,5200,0},.1f,.8f+(f%7)*.08f);
            if(f==166 || f==184 || f==198)cue(Sound::Clink,.71f,f%4,{-.5f,-.2f});
            if(f==171)m.play(m.sampleFor({{},1,Sound::Door,0,Metal,0,0,0,1}),{.2f,1,3800,0},.295f,.87f);
            if(f==190)cue(Sound::Breath,.53f,1);
            if(f==213 || f==223)cue(Sound::Note,.45f,0,{.42f,-.12f},0,f==213?2:3);
            // Offset the three sets of feet in depth and across the stereo field.
            if(f>=240 && f<300){
                int i=f-240;
                if(i%9==2)step(i/9,Road,.93f,{1.6f,4.f-i*.044f},0,27);
                if(i%9==6)step(i/9+2,Metal,.82f,{-2.8f,6.f-i*.05f},0,20);
                if(i%11==0)step(i/11+1,Metal,.75f,{.1f,7.f-i*.04f},0,24);
            }
            if(f>=300 && f<345 && (f-300)%12==4)step((f-300)/12,Road,.85f);
            if(f==325)m.play(m.phoneRing,{.31f,1,3400,0},.155f,.89f);
            if(f==344)cue(Sound::Answer,.16f,0,{-2,-5});
            if(f==383)cue(Sound::Breath,.67f,3);
            if(f==397 || f==414 || f==432)step(f,Timber,.74f,{},1);
            if(f==416 || f==434 || f==446 || f==457) {
                const bool left=f==416 || f==446;
                cue(Sound::Choir,1.05f,0,{left?-1.75f:1.8f,-3.f},0,f==434?1:f==446?2:f==457?3:0);
            }
            if(f==473)cue(Sound::BreathHalo,.7f,2,{1,-3});
            if(f==481)cue(Sound::ArcTell,1.04f,2,{.3f,-4.6f});
            if(f==483 || f==495 || f==507 || f==519)step(f/12,Metal,.56f);
            if(f==490 || f==495 || f==500)cue(Sound::Pulse,.89f,(f-490)/5);
            if(f==492 || f==502)cue(Sound::HollowHit,.76f,0,{.2f,-4});
            if(f==515)cue(Sound::Dazed,.44f,0,{-1,-2});
            if(f==519)cue(Sound::Undertide,1.5f,1,{-1,-2});
            if(f==528 || f==533)step(f,Waterway,1.22f,{.3f,-2},4,30);
            if(f==552)cue(Sound::Breath,1.0f,2);
            if(f>=555 && f<585 && (f-555)%7==2)step(f/7,Timber,1.f,{},2,27);
            if(f==565)cue(Sound::BreathRasp,1.55f,2,{1,-4});
            if(f==597)cue(Sound::RushTell,1.78f,3,{0,-1});
            if(f>=585 && f<612 && (f-585)%5==1)
                cue(Sound::Scrape,.9f,f%4,{f%2?.5f:-.5f,-(613-f)*.19f});
        }
        float block[1000];
        m.mix(block,500);
        if(!out.write(reinterpret_cast<const char*>(block),sizeof(block)))
            throw std::runtime_error("Location sound write failed");
    }
}
int main(){render(true);render(false);}
