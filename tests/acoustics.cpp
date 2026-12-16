#include "audio.hpp"
#include "impacts_audio.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>

using namespace dc;
using Kind=impacts::Kind;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#expr); } while (false)
namespace {
void reflections() {
    int arrivals=0;
    for (int area=0;area<districtCount;area++) {
        WorldState bits{0,uint8_t(area)};
        const auto &d=world(bits);
        for (int i=0;i<int(d.rooms.size());i++) {
            const Vec at=d.rooms[i];
            auto echoes=earlyReturns(at,0,at,bits,Sound::Pulse);
            bool left=false,right=false,ceiling=false;
            for (int j=0;j<echoes.count;j++) {
                const auto &e=echoes.echo[j];
                CHECK(e.delay>.001f && e.delay<.2f && e.gain>0 && e.gain<1);
                CHECK(std::abs(e.pan)<=1 && e.cutoff>0);
                if(e.ceiling) ceiling=true;
                else if(e.pan<0) left=true;
                else right=true;
                ++arrivals;
            }
            CHECK(ceiling && right && left);
            CHECK(!earlyReturns(at,0,d.rooms[(i+1)%d.rooms.size()],bits,Sound::Step).count);
            RoomTail rt;
            rt.select(at,bits);
            const float closed=rt.rt60;
            CHECK(closed>=.48f && closed<=1.75f);
            rt.select(at,WorldState{0x3fff,uint8_t(area)});
            CHECK(rt.rt60<=closed);
        }
        for(auto &door:d.doors) {
            Vec near=door+Vec{0,2.1f};
            auto a=acoustics(near,0,door,bits),b=acoustics(door,pi,near,bits);
            CHECK(std::abs(a.route[0].gain-b.route[0].gain)<.00001f);
        }
    }
    std::cout<<arrivals<<" early wall and ceiling returns checked\n";
}

void feedback() {
    // The effect, voice and rainfall returns must not share gain controls.
    using Tail=RoomTail;
    for (int bus=0;bus<Tail::Buses;bus++) {
        Tail tail;
        tail.configure(1.5f,5500.f);
        array<float,Tail::Buses> gain{1,1,1},input{};
        array<double,6> window{};
        int arrival=-1;
        for(int sample=0;sample<3*Mixer::hz;sample++) {
            input[bus]=sample==0;
            auto y=tail.render(input,gain);
            const float energy=y[0]*y[0]+y[1]*y[1];
            CHECK(std::isfinite(energy) && energy<1);
            if(arrival<0 && energy>0) arrival=sample;
            window[sample/(Mixer::hz/2)]+=energy;
        }
        CHECK(arrival==Tail::length[0] && window[0]>.05 && window[0]<8);
        CHECK(window[1]<window[0]*.03 && window[3]<window[0]*.00001);
        CHECK(window[5]<window[0]*1e-9);
        gain[bus]=0;
        for(int i=0;i<48000;i++) {
            input[bus]=std::sin(i*.016f);
            auto y=tail.render(input,gain);
            CHECK(y[0]==0 && y[1]==0);
        }
    }
}

void movingPortal(Mixer &m) {
    m.voices={};m.reverb={};m.environment=0;
    Actor ear{};ear.pos={-8,45};ear.yaw=pi;
    const Vec at{-7,60};
    constexpr WorldState closed{0x3ffd},open{0x3fff};
    auto dry=acoustics(ear.pos,ear.yaw,at,closed);
    auto indirect=acoustics(ear.pos,ear.yaw,at,open);
    CHECK(dry.count==1 && indirect.count==2 && indirect.route[1].gain>dry.route[0].gain);
    const auto &call=m.bank[int(Sound::ArcTell)];
    Player p{};
    m.ambience(ear,p,100,0,closed);
    m.sound({at,1,Sound::ArcTell,7,Metal},ear,0,closed);
    auto voices=[&](int route) {
        int n=0;
        for(auto &v:m.voices) if(v.data==&call && v.route==route) ++n;
        return n;
    };
    CHECK(voices(0)==1 && !voices(1));
    float buf[9600];
    m.mix(buf,4800);
    m.ambience(ear,p,106,0,open);
    CHECK(voices(0)==1 && voices(1)==1);
    for (auto &v:m.voices) if (v.data==&call) {
        float position=4800-indirect.route[v.route].delay*Mixer::hz;
        CHECK(std::abs(position-v.cursor)<.02f && v.cursor>0);
    }
    for(int j=0;j<4;j++) {
        m.mix(buf,960);
        m.ambience(ear,p,110+2*j,0,j%2?open:closed);
        CHECK(voices(0)==1 && voices(1)==1);
        for(auto &v:m.voices) if (v.data==&call && v.route==1) {
            if (j%2) CHECK(v.toL>0 && v.toR>0);
            else CHECK(v.toL==0 && v.toR==0);
        }
    }
    for(int i=0;i<14;i++) m.mix(buf,4800);
    CHECK(!voices(0) && !voices(1));
}

void hits(Mixer &m) {
    Game g;
    g.time=600;
    Actor ear{};
    ear.pos={0,73};
    m.voices={};
    auto has=[&](Kind type) {
        int count=0;
        for(auto &v:m.voices) if(v.data)
            for(int i=0;i<impacts::takes;i++) count+=v.data==&impacts::clip(type,i);
        return count;
    };
    Strike s{};
    s.owner=2;s.frame=g.time;s.round=g.round;s.kind=Fx::Flight;
    s.from={1,78};s.to={1,69};s.h=s.y=ear.eye(g.bits);
    g.effects={s};
    m.impactsFor(g,ear,2);
    CHECK(!has(Kind::Flyby));
    m.impactsFor(g,ear,0);
    CHECK(has(Kind::Flyby)==1);
    m.voices={};
    s.to={1,76};
    s.normal={0,1};
    s.kind=Fx::Surface;
    g.effects={s};
    m.impactsFor(g,ear,0);
    CHECK(!has(Kind::Flyby) && has(Kind::Stone));
    m.voices={};
    g.events={{s.to,1,Sound::PlateHit,1,Metal}};
    s.kind=Fx::Contact;g.effects={s};
    m.impactsFor(g,ear,0);
    CHECK(!has(Kind::Contact));
    g.events.clear();
    m.impactsFor(g,ear,0);
    CHECK(has(Kind::Contact)==1 && !has(Kind::Spurt));
    s.kind=Fx::Blood;
    g.effects={s};m.impactsFor(g,ear,0);
    CHECK(has(Kind::Spurt)==1);
    m.voices={};
    s.kind=Fx::Fall;
    s.body.faction=2;
    g.effects={s};m.impactsFor(g,ear,0);
    CHECK(has(Kind::Collapse)==1 && has(Kind::Spurt)==1);
    s.body.faction=1;g.effects={s};m.impactsFor(g,ear,0);
    CHECK(has(Kind::Fall)==1);
    g.effects.clear();
    m.voices={};
    for (int j=0;j<3;j++) {
        g.bolts[4]={ear.pos+Vec{-3,0},ear.pos+Vec{3,0},s.y,s.y,
                    580+j,620+j,0,int8_t(clients+1),Hollow(Venin+j)};
        m.impactsFor(g,ear,0);
        std::swap(g.bolts[0],g.bolts[4]);
        m.impactsFor(g,ear,0);
        CHECK(has(Kind(int(Kind::Venin)+j))==1);
        g.bolts={};
    }
}

void stress(Mixer &m) {
    m.environment=1;
    m.insideRoom=true;
    m.reverb.select({0,50},{0});
    m.voices={};
    const auto &clip=m.bank[int(Sound::ArcTell)];
    for(int j=0;j<48;j++) m.play(clip,{j/24.f-1,.8f,3800,.0004f*j},.4f,1.f,-1,j%2);
    float data[960];
    const auto before=std::chrono::steady_clock::now();
    double energy=0;
    for(int j=0;j<100;j++) {
        m.mix(data,480);
        for(auto v:data) {
            CHECK(std::isfinite(v) && std::abs(v)<1);
            energy+=v*v;
        }
    }
    double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-before).count();
    CHECK(energy>1);
    std::cout<<"48 tracked voices, weather and reverb / 1 second in "<<ms<<" ms\n";
    m.effects=m.environment=m.chat=0;
    m.mix(data,480);
    for (auto v:data) CHECK(v==0);
}
}
int main() try {
    reflections();feedback();
    Mixer mixer;
    movingPortal(mixer);hits(mixer);stress(mixer);
} catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
