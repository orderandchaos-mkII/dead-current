// Record the game's mixer to separate stems. Quarter-frame blocks at 48 kHz
// let the outer and inner performances line up at the instant of the cut.
#include "audio.hpp"
#include "impacts_audio.hpp"
#include "edit.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace dc;
using namespace dc::showreel;

namespace {
enum Track { Weather, Effects, Voices, Throat };

void line(Mixer &m,const Actor &ear,WorldState world,const char *key,int role,
          Vec offset,bool trapped=false,bool inside=false) {
    Event e{};
    e.kind=Sound::Dialogue;
    e.volume=trapped ? 1.23f : 1.f;
    e.who=inside ? 0 : 7;
    e.pos=ear.pos+offset;
    e.take=uint8_t(role);
    e.mass=uint8_t(dialogue::covers[role]);
    e.swallowed=trapped;
    e.tone=trapped ? dialogue::Panic : dialogue::Quiet;
    if(m.cast) {
        const auto &book=m.cast->entries;
        auto pick=std::find_if(book.begin(),book.end(),[&](auto &t){return t.id==key;});
        if(pick==book.end()) {
            std::cerr<<"Reel take is disabled, leaving room tone for "<<key<<'\n';
            return;
        }
        e.recording=pick->key;
        e.tone=pick->tone;
        if(!m.cast->matches(e))throw std::runtime_error(string("Reel cast mismatch at ")+key);
    }
    std::cout<<(m.cast?key:"pilot")<<(inside?" (inside)":"")<<'\n';
    m.sound(e,ear,0,world);
}

void render(Track track) {
    Mixer m("build/assets/");
    m.master=.84f;
    m.shelter=.22f;
    if(track!=Weather)m.environment=0;
    constexpr const char *names[]={"air","spot","voices","throat"};
    std::ofstream out(string("captures/local/showreel/")+names[track]+".f32",std::ios::binary);
    for(int n=0;n<4*edges[showreel::End];n++) {
        const int f=n/4;
        const auto shot=at(f);
        const int age=f-edges[shot];
        const WorldState world(0xffff,showreel::silt(shot));
        Actor ear;
        ear.pos={1,73};
        if(shot==Receiver)ear.pos={-55,-38};
        else if(shot==Arc)ear.pos={-1,6};
        else if(tide(shot))ear.pos={59,47};
        else if(shot==Choir)ear.pos={-4,46};
        else if(shot==Street)ear.pos={0,40};
        else if(shot==Watch || shot==Fall){ ear.pos={-44.5f,-6.8f}; ear.yaw=-2.76f; }
        else if(shot==Search)ear.pos={1,69};
        else if(shot==Forecourt)ear.pos={11,-21};
        m.insideRoom=shot==Receiver || shot==Choir || shot==Arc;
        m.reverb.select(ear.pos,world);
        m.targetGust=(shot==Relay || shot==Chapel || shot==Breach) ? .91f : .36f;
        m.targetHum=m.insideRoom?.016f:.002f;
        if(track==Weather) {
            if(n==4*76 || n==4*349)
                m.sound({ear.pos+Vec{f<300?-15.f:29.f,-25},.85f,Sound::Thunder,-1,Road,0,0,0,uint8_t(f>300?3:1)},ear,0,world);
        } else if(track==Voices || track==Throat) {
            if(track==Voices && n==4*145)
                line(m,ear,world,"mire-heard-00",dialogue::Mire,{-.87f,-1.57f});
            if(track==Voices && n==4*210)
                line(m,ear,world,"warden-heard-00",dialogue::Veteran,{-1.16f,2.62f});
            if(n==4*572)
                line(m,ear,world,"mire-terror-01",dialogue::Mire,{-.81f,-2.3f},true,track==Throat);
        } else if(n%4==0) {
            auto cue=[&](Sound id,float volume,int take=0,Vec d={},int tone=0,int weight=0,Floor ground=Road) {
                Event e{ear.pos+d,volume,id,int8_t(d.len()>.001f?7:0),ground,uint8_t(weight),0,uint8_t(tone),uint8_t(take)};
                m.sound(e,ear,0,world);
            };
            auto step=[&](int take,Floor floor,float level,Vec offset={},int gait=0,int load=22) {
                cue(Sound::Step,level,take%4,offset,gait,load,floor);
            };
            using impacts::Kind;
            auto strike=[&](Kind k,float gain,float pan,float pitch=1.f) {
                m.play(impacts::clip(k,f*93u),{pan,1,6800,.012f},gain,pitch);
            };
            if(f==12 || f==30)m.play(m.coatDrop,{-.5f,1,3800,0},.071f,f==12?1.08f:.92f);
            if(f==35)cue(Sound::Answer,.076f,0,{-1,-2});
            if(shot==Relay && age%7==2)
                step(age/7,Road,.81f,{1.6f-age*.04f,-3},0,17);
            if(f==103)cue(Sound::BreathRasp,.51f,1,{4,-6});
            if(f==113 || f==121 || f==129)
                m.play(m.coatDrop,{.44f,1,5200,0},.1f,.8f+(f%7)*.08f);
            if(f==136 || f==148 || f==169)cue(Sound::Clink,.71f,f%4,{-.5f,-.2f});
            if(f==142)m.play(m.sampleFor({{},1,Sound::Door,0,Metal,0,0,0,1}),{.2f,1,3800,0},.295f,.87f);
            if(shot==Street && age%12==4)step(age/12,Road,.75f);
            if(f==202)m.play(m.phoneRing,{.31f,1,3400,0},.155f,.89f);
            if(f>=210 && f<300) {
                int i=f-210;
                if(f<collapse && i%14==2)step(i/14,Road,.93f,{-1.6f,4.f-i*.032f},1,27);
                if(i%16==6)step(i/16+2,Metal,.82f,{-.1f,6.f-i*.024f},1,20);
            }
            if(f==knock || f==collapse) {
                cue(Sound::Pulse,.92f,f%4,{1.32f,-1.51f});
                strike(Kind::Flyby,.45f,-.21f);
                strike(Kind::Spurt,.64f,.23f);
            }
            if(f==knock+1)cue(Sound::Hurt,.86f,1,{-1.35f,1.62f});
            if(f==collapse+7)strike(Kind::Fall,.88f,.14f);
            if(f==collapse+9)cue(Sound::Clink,.87f,1,{-1.28f,1.89f});
            if(f==292)cue(Sound::BreathRasp,1.42f,2,{1,-4});
            if(f==310)cue(Sound::RushTell,1.55f,3,{0,-1});
            if(shot==Rush && age%5==1)
                cue(Sound::Scrape,.85f,f%4,{f%2?.5f:-.5f,-(330-f)*.19f});
            if(f==352)cue(Sound::Breath,.63f,3);
            if(f==363 || f==377 || f==390)step(f,Timber,.69f,{},1);
            if(f==362 || f==377 || f==392 || f==407) {
                const bool left=f==362 || f==392;
                cue(Sound::Choir,1.05f,0,{left?-1.75f:1.8f,-3.f},0,f==377?1:f==392?2:f==407?3:0);
            }
            if(f==413)cue(Sound::BreathHalo,.8f,2,{1,-3});
            if(f==421)cue(Sound::ArcTell,1.04f,2,{.3f,-4.6f});
            if(shot==Arc && age%12==3)step(age/12,Metal,.56f);
            if(f==430 || f==435 || f==440)cue(Sound::Pulse,.89f,(f-430)/5);
            if(f==431 || f==436 || f==441)strike(Kind::Spurt,.6f,.04f,.848f);
            if(f==432 || f==442)cue(Sound::HollowHit,.76f,0,{.2f,-4});
            if(f==release)strike(Kind::Halo,.73f,-.19f);
            if(f==461)cue(Sound::Dazed,.44f,0,{-1,-2});
            if(f==463)cue(Sound::Undertide,1.5f,1,{1,-2});
            if(f==484 || f==489)step(f,Waterway,1.22f,{.3f,-2},4,30);
            if(f==507 || f==542)cue(Sound::Undertide,1.07f,2,{-.18f,-3},1);
            if(f==526 || f==561) {
                cue(Sound::Undertide,1.18f,1,{0,-1.29f},2);
                strike(Kind::Spurt,.59f,.08f,.78f);
            }
            if(f==547)cue(Sound::RushTell,.93f,2,{.67f,-3.f});
            if(f==562)strike(Kind::Collapse,.83f,-.16f);
            if(f==576 || f==599)cue(Sound::Undertide,1.02f,3,{},3);
            if(f==593 || f==607)strike(Kind::Spurt,.44f,f==593?-.38f:.38f,.64f);
        }
        float block[1000];
        m.mix(block,500);
        if(!out.write(reinterpret_cast<const char*>(block),sizeof(block)))
            throw std::runtime_error("Location sound write failed");
    }
}
} // namespace
int main(){for(auto t:{Weather,Effects,Voices,Throat})render(t);}
