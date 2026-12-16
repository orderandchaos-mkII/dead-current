#include "audio.hpp"
#include "net.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#x); } while (false)
namespace {
constexpr int travel=WorldState::travel;
void widths(int area) {
    WorldState state{0,uint8_t(area)};
    const auto &doors=world(state).doors;
    CHECK(int(doors.size())==WorldState::gates);
    for (int i=0;i<int(doors.size());++i) {
        const auto &d=doors[i];
        const Vec ear{d.x,d.z+1}, far{d.x,d.z-1};
        float lastCut=0,lastGain=0;
        state.reverse(i);
        for(int k=0;k<=travel;++k) {
            state.position(i,travel-k);
            const float gap=state.aperture(i);
            CHECK(gap>=0 && gap<=1);
            CHECK((gap==0)==(k==0) && (gap==1)==(k==travel));
            const auto saved=state;
            state.reverse(i);
            CHECK(!open(state,i) && state.remaining(i)==k && state.aperture(i)==gap);
            state.reverse(i);
            CHECK(state.rails==saved.rails && state.doors==saved.doors);
            float span=0;
            gateContact(state,i,d,[&](const Block &b) {
                CHECK(b.w>0 && b.z==d.z);
                span+=b.w;
                return false;
            });
            CHECK(std::abs(span-d.shape().w*(1-gap))<.0001f);
            CHECK(blocked(d,state)==(gap*d.shape().w<.72f));
            CHECK(clear(ear,far,state)==(k>0));
            const Path path=acoustics(ear,0,far,state).route[0];
            CHECK(path.cutoff>lastCut && path.gain>lastGain);
            lastCut=path.cutoff;
            lastGain=path.gain;
            if(k>2 && k<travel-2) {
                Vec edge{(1+gap)*.8f,0};
                CHECK(!clear(ear+edge,far+edge,state));
                CHECK(!clear(ear-edge,far-edge,state));
            }
        }
        CHECK(lastCut>16000 && !state.moving());
    }
}
void messages(Game &g) {
    const auto rest=g.bits;
    const auto idle=encodeSnapshot(g,0);
    for(int i=0;i<WorldState::gates;++i) g.bits.position(i,1+(i*17)%travel);
    Snapshot s;
    auto motion=encodeSnapshot(g,0);
    CHECK(motion.size==idle.size+12 && decodeSnapshot(motion,s));
    CHECK(s.bits.rails==g.bits.rails && s.bits.doors==g.bits.doors && s.bits.district==g.bits.district);
    for(unsigned i=0;i<3;++i) {
        g.bits.rails[i]|=1u<<31;
        CHECK(!decodeSnapshot(encodeSnapshot(g,0),s));
        g.bits.rails[i]&=~(1u<<31);
    }
    CHECK(decodeSnapshot(idle,s) && !s.bits.moving());
    g.bits=rest;
}
void encounter(int area) {
    Game g;
    CHECK(g.selectDistrict(area) && g.command(0,{Action::Deploy}));
    messages(g);
    for(int i=clients;i<actors;++i) g.a[i].hp=0;
    const int i=1;
    const auto &d=world(g.bits).doors[i];
    g.a[0].pos={d.x,d.z+1};
    CHECK(!open(g.bits,i) && g.command(0,{Action::Door,i}));
    CHECK(!g.command(0,{Action::Door,i}) && g.bits.aperture(i)==0);
    for(int j=0;j<7;++j) g.step();
    auto progress=g.bits.aperture(i);
    CHECK(progress>0 && progress<.5f && g.command(0,{Action::Door,i}));
    CHECK(g.bits.aperture(i)==progress && g.bits.remaining(i)==7);
    CHECK(g.events.back().kind==Sound::Door && g.events.back().tone==travel-7);
    for(int j=0;j<7;++j) g.step();
    CHECK(!g.bits.moving() && !open(g.bits,i));
    for(int actor:{0,clients,actors-1}) {
        g.bits={uint16_t(1<<i),uint8_t(area)};
        CHECK(g.command(0,{Action::Door,i}));
        for(int j=0;j<5;++j) g.slideDoors();
        g.a[actor].hp=80;
        g.a[actor].pos=d;
        for(int j=0;j<travel;++j) {
            g.slideDoors();
            CHECK(!blocked(d,g.bits));
        }
        CHECK(open(g.bits,i) && g.bits.aperture(i)>.80f);
        CHECK(g.events.back().kind==Sound::Door && g.events.back().tone>0);
        while(g.bits.moving()) g.slideDoors();
        CHECK(!g.command(0,{Action::Door,i}));
        if(actor!=0) g.a[actor].hp=0;
        g.a[0].pos={d.x,d.z+1};
    }
    g.shiftDoor(i);
    CHECK(g.bits.moving());
    g.reset();
    CHECK(!g.bits.moving() && !open(g.bits,i));
}
void sound() {
    Mixer mx("assets/",false);
    Game g;
    const auto &d=world(g.bits).doors[1];
    Actor ear{};
    ear.pos={d.x,d.z+1};
    g.shiftDoor(1);
    mx.sound(g.events.back(),ear,0,g.bits);
    vector<float> pcm(Mixer::hz*2);
    mx.mix(pcm.data(),11*Mixer::hz/60);
    for(int j=0;j<11;++j) g.slideDoors();
    g.shiftDoor(1);
    mx.sound(g.events.back(),ear,0,g.bits);
    int previous=0,current=0;
    for(auto &voice:mx.voices) if(voice.data && voice.rail>=0) {
        CHECK(voice.rate==1);
        if(voice.fade) ++previous;
        else { CHECK(voice.rail==(travel-11)*Mixer::hz/60);++current; }
    }
    CHECK(previous && current);
    mx.mix(pcm.data(),Mixer::hz/10);
    for(auto &voice:mx.voices) if(voice.data && voice.rail>=0) CHECK(voice.rail>0);
    float peak=0;
    mx.mix(pcm.data(),Mixer::hz);
    for(float sample:pcm) {CHECK(std::isfinite(sample));peak=std::max(peak,std::abs(sample));}
    CHECK(peak>.02f && peak<=1);
    for(auto &voice:mx.voices) CHECK(!voice.data || voice.rail<0);
}
}
int main() {
    try {
        for(int area=0;area<districtCount;++area) {widths(area);encounter(area);}
        sound();
        std::cout<<"All gate clearances, occlusion, obstruction, reversal, motor timing and snapshots passed\n";
    } catch(const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
}
