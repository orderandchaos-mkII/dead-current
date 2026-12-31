#include "audio.hpp"
#include "acoustic-space.hpp"
#include "net.hpp"
#include <iostream>
#include <stdexcept>

using namespace dc;
#define CHECK(x) do { if(!(x)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" " #x); } while(false)

namespace {
void distribution() {
    constexpr int count=65536;
    int sum=0,middle=0;
    for(int i=0;i<count;++i) {
        int value=pitch::draw(i);
        CHECK(std::abs(value)<=127);
        sum+=value;
        middle+=std::abs(value)<=63;
    }
    CHECK(std::abs(sum)<count && middle>.74*count && middle<.76*count);
    for(int max:{19,33,14,10}) {
        CHECK(pitch::rate(0,max)==1 && pitch::rate(-128,max)==1);
        CHECK(std::abs(pitch::rate(-127,max)*pitch::rate(127,max)-1)<1e-6f);
        CHECK(std::abs(1200*std::log2(pitch::rate(127,max))-max)<.001f);
    }
}

void contacts() {
    static_assert(sizeof(Event)==28 && offsetof(Event,recording)==24);
    auto g=std::make_unique<Game>(186);
    const auto before=g->rng;
    for(auto kind:{Sound::Step,Sound::Pulse}) {
        int seen=0,previous=-1;
        int up[4]{},down[4]{};
        for(int n=0;n<256;++n) {
            g->emit(Sound::Clink,0,{},.4f);
            g->emit(kind,0,{},.9f,8);
            auto e=g->events.back();
            CHECK(e.take<4 && (previous<0 || ((previous^e.take)&1)));
            CHECK(e.pitchDraw==pitch::contact(g->raidSeed,0,kind==Sound::Pulse,n));
            previous=e.take;
            seen|=1<<e.take;
            if(n%4==3){CHECK(seen==15);seen=0;}
            up[e.take]+=e.pitchDraw>0;
            down[e.take]+=e.pitchDraw<0;
            Packet m(Type::Event);
            m.put(e);
            Event received{};
            Type type;
            CHECK(m.size==29 && m.read(type) && type==Type::Event && m.read(received) && !m.left());
            CHECK(e.pitchDraw==received.pitchDraw && e.take==received.take);
        }
        for(int t=0;t<4;++t)CHECK(up[t]>10 && down[t]>10);
    }
    CHECK(before==g->rng);
}

void menu(Mixer &m) {
    auto seed=m.seed;
    bool up=false,down=false;
    for(int i=0;i<32;++i) {
        m.voices={};
        m.chime(false);
        auto &v=m.voices[0];
        CHECK(v.data && !m.voices[1].data);
        CHECK(std::abs(1200*std::log2(v.rate/1.6f))<=19.001f);
        up|=v.rate>1.6f;
        down|=v.rate<1.6f;
        auto count=m.clicks;
        m.voices={};
        m.chime(true);
        CHECK(m.voices[0].rate==1.6f && m.voices[1].rate==1.5f && m.clicks==count);
    }
    CHECK(up && down && seed==m.seed);
}

// Verify every packed movement at both extremes, including sub-sample
// reads on delayed paths. Outside the isolated windows the delta is zero.
void reports(const foley::Bank &bank) {
    using namespace foley;
    CHECK(bank.movements.size()==stopSamples);
    for(int tone=0;tone<=frameCount;++tone)for(int t=0;t<takes;++t)for(int draw:{-127,127}) {
        Event e{};
        e.kind=Sound::Pulse;e.tone=tone;e.take=t;e.pitchDraw=draw;
        auto action=ShotStops::forEvent(e,bank);
        const int cents=tone==2 || tone==6 ? 14 : tone==1 || tone==3 || tone==5 ? 10 : 0;
        CHECK(bool(action.samples)==(cents>0));
        CHECK(action.speed==pitch::rate(draw,cents));
        if(!cents)continue;
        int cursor=0;
        for(auto &stop:stops)if(stop.tone==tone) {
            const int start=stop.start(t);
            while(cursor<start) {
                CHECK(action.change(cursor,.99f)==0);
                ++cursor;
            }
            double energy=0;
            for(;cursor<start+Stop::length;++cursor) {
                float delta=action.change(cursor,.99f);
                CHECK(std::isfinite(delta) && std::abs(delta)<2);
                energy+=delta*delta;
            }
            CHECK(energy>1e-8);
        }
        CHECK(action.change(cursor,0)==0 && !action.samples);
        e.pitchDraw=0;
        CHECK(!ShotStops::forEvent(e,bank).samples);
    }
}

void breathing(Mixer &m) {
    const auto &takes=m.originals->clips[foley::fatigue];
    CHECK(takes[3].size()>takes[2].size() && takes[2].size()>takes[0].size());
    Actor ear{};
    ear.hp=100;
    ear.outfit.uncover();
    Player p{};
    p.gear.worn[0]=None;
    m.voices={};
    auto breathe=[&](int time,float stamina) {
        p.stam=stamina;
        m.breathing(ear,p,time,0);
        return std::count_if(m.voices.begin(),m.voices.end(),[](const auto &v){return v.data;});
    };
    CHECK(!breathe(0,35));
    CHECK(breathe(1,25)==1 && m.breath.take==2);
    const auto &voice=m.voices.front();
    CHECK(voice.data==&takes[2] && voice.l==voice.r && voice.send==0 && voice.vocal.cover==Cover::Open);
    const float light=voice.volume;
    int due=m.breath.next;
    CHECK(breathe(1,0)==1 && breathe(due,0)==1 && m.breath.last==1);
    m.voices={};
    p.gear.worn[0]=Visor;
    CHECK(!breathe(due-1,0) && breathe(due,0)==1);
    CHECK(voice.volume>light && voice.vocal.cover==Cover::Pressure);
    CHECK(m.breath.take==0 && m.breath.next-due>int(takes[0].size()*60/Mixer::hz));
    m.voices={};
    CHECK(breathe(m.breath.next,3)==1 && m.breath.take==1);
    m.voices={};
    CHECK(breathe(m.breath.next,30)==1 && m.breath.take==3 && voice.volume<light);
    m.voices={};
    CHECK(!breathe(m.breath.next,34) && !breathe(m.breath.next+60,100));
    CHECK(breathe(1,5)==1); // Fresh raid.
    ear.heave=1;
    CHECK(breathe(2,2)==1 && voice.fade && m.breath.take<0);
    m.voices={};
    CHECK(!breathe(120,0));
    ear.heave=0;
    ear.hp=0;
    CHECK(!breathe(180,0));
    ear.hp=100;
    for(auto &v:m.voices)v.data=&takes[0];
    CHECK(breathe(240,0)==int(m.voices.size()) && m.breath.take<0);
    m.voices={};
}

void playback(Mixer &m) {
    Actor ear{};
    WorldState bits{};
#ifdef DC_FULL_DISTRICTS
    bits={0x3fff,mapSize::highcross,186};
    const auto &map=trial::layout(bits.district);
    const auto &door=map.thresholds[map.interiors.front().first];
    ear.pos=door.at-door.out*.86f;
#else
    ear.pos={0,73};
#endif
    m.environment=0;
    Event e{};
    e.volume=.9f;e.pos=ear.pos;
    for(int draw:{-127,0,127}) {
        e.pitchDraw=draw;
        e.kind=Sound::Step;
        for(int take=0;take<4;++take)for(int kg:{8,34}) {
            m.voices={};
            e.mass=kg;e.take=take;
            m.sound(e,ear,0,bits);
            auto &first=m.voices[0];
            CHECK(first.data && (first.r>first.l)==bool(take&1));
            for(auto &v:m.voices)if(v.data) {
                const float rate=(kg==8 ? 1.f : .949f)*pitch::rate(draw,33);
                CHECK(std::abs(v.rate-rate)<1e-6f);
            }
        }
        for(int f=0;f<frameCount;++f)for(auto kind:{Sound::Mag,Sound::Handling}) {
            e.kind=kind;
            auto frame=frames[f];
            e.tone=kind==Sound::Mag ? f : handlingTone(frame,isShotgun(frame)?Handle::Feed:Handle::Seat);
            const int cents=isSidearm(frame)?14:frame==Shrike || frame==Vesper ? 10:0;
            m.voices={};
            m.sound(e,ear,0,bits);
            CHECK(m.voices[0].data && m.voices[0].rate==pitch::rate(draw,cents));
        }
        e.kind=Sound::Pulse;e.tone=1;e.timbre=2;
        m.voices={};
        m.sound(e,ear,0,bits);
        auto &first=m.voices[0].shot;
        CHECK(first.field && first.drive && first.coil);
        int paths=0;
        for(auto &v:m.voices)if(v.data && v.shot.field) {
            CHECK(v.rate==1 && v.shot.stops.speed==pitch::rate(draw,10));
            CHECK(v.shot.stops.samples==first.stops.samples && v.shot.coil==first.coil);
            ++paths;
        }
#ifdef DC_FULL_DISTRICTS
        CHECK(paths>1);
#else
        CHECK(paths>=1);
#endif
        float peak=0;
        for(int block=0;block<36;++block) {
            float stereo[2*480];
            m.mix(stereo,480);
            for(float x:stereo) {
                CHECK(std::isfinite(x));
                peak=std::max(peak,std::abs(x));
            }
        }
        CHECK(peak>.01f && peak<1);
        e.tone=e.timbre=0;
    }
}
} // namespace

int main(int argc,char **argv) try {
    CHECK(argc==2);
    distribution();
    contacts();
    auto mixer=std::make_unique<Mixer>(argv[1],false);
    menu(*mixer);
    reports(*mixer->originals);
    breathing(*mixer);
    playback(*mixer);
    std::cout<<"Centred variation, replicated contacts, isolated mechanisms and shared reflections passed\n";
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
