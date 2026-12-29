// Rejection is physical Foley. It travels with the raider's voice and face
// cover until the stream hits the ground. A moving raider leaves the hit behind.
#include "audio.hpp"
#include "spill.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(x) do {if(!(x))throw std::runtime_error(string(__func__)+":"+std::to_string(__LINE__)+" " #x);}while(0)

namespace {
Vec openPoint(WorldState bits) {
    for(auto p:world(bits).spawns)if(!blocked(p,bits,2.58f) && room(p,bits)<0)return p;
    throw std::runtime_error("Need open ground for the listening test");
}
void sequence() {
    auto game=std::make_unique<Game>(77);
    auto &g=*game;
    CHECK(g.command(0,{Action::Deploy}));
    auto &a=g.a[0];
    auto &kit=g.p[0].gear;
    kit.worn[Head-Head]=Visor;
    int lastTake=-1;
    array<int,2> lastFlight={100,100};
    for(int pose=0;pose<3;++pose) {
        a.pos=openPoint(g.bits);
        a.yaw=0;
        a.pose=pose;
        g.events.clear();
        for(int attempt=0;attempt<1000;++attempt) {
            auto copy=g.rng;
            if(std::uniform_int_distribution<int>(0,99)(copy)<g.user[0].tolerance.risk())break;
            g.rng();
        }
        CHECK(g.consumePart(0,HaloEye) && a.heave==1);
        CHECK(g.events.size()==1);
        const int take=g.events.front().take;
        CHECK(take!=lastTake && take/2==a.raider());
        lastTake=take;
        for(int burst:{0,1}) {
            const int start=burst?secondHeave:firstHeave;
            for(int n=0;a.heave<start && n<heaveFrames;++n)g.digest(0);
            CHECK(a.heave==start);
            const auto hit=spill::cast(a,g.bits,burst);
            CHECK(hit.flight<lastFlight[burst] && hit.flight>=4);
            lastFlight[burst]=hit.flight;
            a.yaw+=pi;
            a.pos.x+=.12f;
            for(int i=0;i<hit.flight;++i)g.digest(0);
            const auto &e=g.events.back();
            CHECK(e.tone==(burst?retch::Scatter:retch::Hit) && dist(e.pos,hit.point)<.001f);
        }
        for(int n=0;a.heave && n<heaveFrames;++n)g.digest(0);
        CHECK(!a.heave);
        CHECK(g.events.size()==retch::Count);
        for(int n=0;n<retch::Count;++n) {
            const auto &e=g.events[n];
            CHECK(retch::valid(e) && e.tone==n && e.take==take);
            CHECK(e.mass==((n==retch::Inhale || n==retch::Recover)?int(Cover::Pressure):0));
        }
    }
}

void recordings(Mixer &m) {
    array<bool,retch::clips> played{};
    Event e{{},1.f,Sound::Retch,0,Road,0,0};
    for(int role=0;role<raiderCount;++role)for(int take:{0,1}) {
        e.take=uint8_t(2*role+take);
        for(int phase=0;phase<retch::Count;++phase) {
            e.tone=uint8_t(phase);
            CHECK(retch::valid(e) && retch::rate(e)>.9f && retch::rate(e)<1.1f);
            const auto index=retch::clip(e);
            CHECK(index>=0 && index<retch::clips && &m.sampleFor(e)==&m.retches[index]);
            played[index]=true;
        }
    }
    for(int i=0;i<retch::clips;++i) {
        const auto &pcm=m.retches[i];
        CHECK(played[i] && pcm.size()>Mixer::hz/3 && pcm.size()<Mixer::hz*2);
        CHECK(!pcm.front() && !pcm.back());
        float peak=0;
        for(float x:pcm)peak=std::max(peak,std::abs(x));
        CHECK(peak>.12f && peak<.96f);
        for(int j=0;j<i;++j)CHECK(pcm!=m.retches[j]);
    }
}

// Compare the direct signal from one performance through a real gate.
// A mask darkens the voice but cannot muffle the separate splash.
void occlusion(Mixer &m) {
    m.environment=0;
    m.chat=0;
    for(int map:mapSize::rotation) {
        const auto &thresholds=trial::layout(map).thresholds;
        auto door=std::find_if(thresholds.begin(),thresholds.end(),[](const auto &d){return d.gate>=0;});
        CHECK(door!=thresholds.end());
        Actor ear{};
        ear.pos=door->at-door->out*.86f;
        ear.yaw=std::atan2(door->out.x,-door->out.z);
        const WorldState shut{0,uint8_t(map)},open{0x3fff,uint8_t(map)};
        auto measure=[&](WorldState bits, Cover mask, int phase) {
            m.voices={};
            m.reverb={};
            Event sound{door->at+door->out*.86f,1,Sound::Retch,0,Road,uint8_t(mask),0};
            sound.tone=uint8_t(phase);
            m.sound(sound,ear,1,bits);
            CHECK(m.voices[0].data && m.voices[0].cursor<0);
            struct Energy {double total=0,edges=0;} result;
            float before=0;
            std::array<float,1600> out{};
            for(int frame=0;frame<39;++frame) {
                m.mix(out.data(),800);
                for(int i=0;i<800;++i) {
                    const float v=out[2*i]+out[2*i+1];
                    result.total+=v*v;
                    result.edges+=(v-before)*(v-before);
                    before=v;
                }
            }
            CHECK(result.total>0);
            return result;
        };
        const auto clear=measure(open,Cover::Open,retch::First);
        const auto covered=measure(open,Cover::Pressure,retch::First);
        const auto muffled=measure(shut,Cover::Open,retch::First);
        CHECK(covered.edges<clear.edges && covered.total>clear.total*.4);
        CHECK(muffled.total<clear.total*.35 && muffled.edges<clear.edges*.15);
        CHECK(measure(shut,Cover::Open,retch::Hit).total<measure(open,Cover::Open,retch::Hit).total*.35);
    }
}

// The beginning of the gasp is behind the seal. The end of recovery is
// behind it again. Compare actual stereo output with the same open take.
void reseal(Mixer &m) {
    WorldState bits{};
    Actor ear{};
    ear.pos=openPoint(bits);
    constexpr int samples=Mixer::hz/60, frames=39;
    for(auto phase:{retch::Inhale,retch::Recover}) {
        auto render=[&](Cover cover) {
            m.voices={};
            m.reverb={};
            m.environment=m.chat=0;
            Event e{ear.pos,1.f,Sound::Retch,0,Road,uint8_t(cover),0};
            e.tone=phase;
            m.sound(e,ear,0,bits);
            CHECK(m.voices[0].data && m.voices[0].sealStart==retch::breathStart(phase));
            m.voices[0].send=0;
            vector<float> out(2*samples*frames);
            m.mix(out.data(),samples*frames);
            return out;
        };
        const auto dry=render(Cover::Open);
        for(auto cover:{Cover::Respirator,Cover::Pressure}) {
            const auto wet=render(cover);
            auto difference=[&](int from,int to) {
                double change=0;
                for(int i=from*2*samples;i<to*2*samples;++i)change+=std::abs(dry[i]-wet[i]);
                return change;
            };
            if(phase==retch::Inhale) {
                CHECK(difference(0,12)>.01);
                CHECK(difference(25,33)<.001);
            } else {
                CHECK(difference(0,5)<.001);
                CHECK(difference(28,38)>.01);
            }
        }
    }
    ear.outfit.set(wear::Mask,wear::Off);
    for(int frame:{1,40,90,135,168}) {
        ear.heave=frame;
        CHECK(dialogue::voiceCover(ear,None)==Cover::Open);
        CHECK(dialogue::voiceCover(ear,Shell)==Cover::Helmet);
        CHECK(dialogue::voiceCover(ear,Visor)==(frame==1 || frame==168?Cover::Pressure:Cover::Open));
    }
}

void listening(Mixer &m) {
    WorldState bits{};
    Actor ear;
    ear.pos=openPoint(bits);
    ear.yaw=0;
    Event e{ear.pos+Vec{1.8f,0},1.f,Sound::Retch,0,Road,uint8_t(Cover::Pressure),0};
    e.tone=retch::First;
    const auto &sample=m.sampleFor(e);
    m.environment=0;
    m.chat=0;
    m.sound(e,ear,0,bits);
    const auto &self=m.voices[0];
    CHECK(self.data==&sample && self.owner<0 && self.cursor==0 && self.l==self.r);
    CHECK(self.vocal.cover==Cover::Pressure);
    const float own=self.l;
    std::array<float,1600> out{};
    float peak=0;
    for(int i=0;i<60;++i) {
        m.mix(out.data(),800);
        for(float x:out)peak=std::max(peak,std::abs(x));
    }
    CHECK(peak>.05f && peak<.97f);
    m.voices={};
    CHECK(relaySound(e,ear.pos));
    m.sound(e,ear,1,bits);
    const auto &near=m.voices[0];
    CHECK(near.data==&sample && near.cursor<0 && near.r>near.l && near.r<own);
    CHECK(near.vocal.cover==Cover::Pressure);
    m.voices={};
    ear.pos.x-=15;
    CHECK(!relaySound(e,ear.pos));
    m.sound(e,ear,1,bits);
    CHECK(!m.voices[0].data);
    for(int bad=0;bad<4;++bad) {
        Event broken=e;
        if(bad==0)broken.take=raiderCount*2;
        if(bad==1)broken.tone=retch::Count;
        if(bad==2)broken.mass=255;
        if(bad==3)broken.who=-1;
        CHECK(!retch::valid(broken) && m.sampleFor(broken).empty());
        m.sound(broken,ear,0,bits);
        CHECK(!m.voices[0].data);
    }
}
} // namespace

int main(int argc,char **argv) {
    try {
        sequence();
        auto mix=std::make_unique<Mixer>(argc>1?argv[1]:"assets/");
        recordings(*mix);
        listening(*mix);
        occlusion(*mix);
        reseal(*mix);
        std::cout<<"Rejection audio passed for all raider voices, postures and both listeners.\n";
    } catch(std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
}
