// Listening fixtures use the actual event path and stereo device mixer.
#include "audio.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace dc;
namespace {
void encode(const string &path,const vector<int16_t> &out) {
    std::ofstream s(path,std::ios::binary);
    auto write=[&](uint32_t n,int bytes=4){for(int i=0;i<bytes;i++)s.put(char(n>>(i*8)));};
    s<<"RIFF";write(36+out.size()*2);s<<"WAVEfmt ";write(16);write(1,2);write(2,2);
    write(Mixer::hz);write(Mixer::hz*4);write(4,2);write(16,2);
    s<<"data";write(out.size()*2);
    for (auto x:out) write(uint16_t(x),2);
    if (!s) throw std::runtime_error("Cannot write "+path);
}
void render(const string &path,const string &reel) {
    // Run the footstep comparisons from the build directory to use the
    // exact same quantized bank as desktop and web. No optional cast needed.
    Mixer m(reel=="steps" || reel=="spatial" ? "assets/" : "",false);
    Game g(839);
    Actor ear{};
    ear.pos={0,73};
    Player listener{};
    listener.stam=100;
    WorldState state=0x3fff;
    // 10 ms blocks, 48 kHz. Use a steady rain bed at the same level across takes.
    int total=reel=="spatial"?1260 : reel=="steps"?1800 : reel=="pulses"?1600 : reel=="calls"?2000 :
              reel=="threshold"?1600 : reel=="contact"?1440 : reel=="compare"?1200 : reel=="gates"?1050 : reel=="swings"?1250 : 0;
    if (!total) throw std::runtime_error("Unknown listening reel "+reel);
    m.environment=reel=="threshold"?.94f:.49f;
    array<Event,4> matched{};
    if(reel=="spatial") {
        if(!g.selectDistrict(mapSize::highcross))throw std::runtime_error("Missing Highcross");
        g.bits={0x3fff,mapSize::highcross};
        m.environment=.1f;
    }
    float peak=0;
    double power=0;
    vector<int16_t> output;
    for(int i=0;i<total;i++) {
        const auto emit=[&](Sound kind,Vec pos,int tone,int take,float level=1,int who=7,
                            Floor floor=Road,int kg=0) {
            m.sound({pos,level,kind,int8_t(who),floor,uint8_t(kg),0,uint8_t(tone),uint8_t(take)},ear,0,state);
        };
        auto passage=[&](int opens,int closes) {
            const bool opening=i>=opens && i<closes;
            state=uint16_t(opening ? 0x3fff : 0x3ffd);
            if(i>=opens)
                state.position(1,std::max(0,WorldState::travel-(i-(opening?opens:closes))*60/100));
        };
        if(reel=="spatial") {
            // A walker crosses the Highcross union hall, doubles back
            // and passes behind us as we turn. Then the same four takes
            // at the stair lobby and on the deck above it. No pan automation.
            g.time=i*60/100;
            auto &walker=g.a[1];
            walker.speed=2.72f;
            bool contact=false;
            if(i<800) {
                ear.pos={-152,-285.75f};
                ear.yaw=pi*clamp((i-425)/52.f,0.f,1.f);
                const int k=(i-24)/45;
                contact=i>=24 && (i-24)%45==0 && k<=16;
                walker.pos={-152.f+(k<=8?k-4:12-k)*1.22f,-288};
            } else {
                const auto &s=trial::layout(g.bits.district).stairs.at(0);
                ear.pos=s.arrival();
                auto out=s.runs.empty()?s.axis*(-1.f):s.arrival()-s.point(s.runs.back().b);
                ear.yaw=std::atan2(out.x,-out.z);
                walker.pos=ear.pos+out;
                walker.deck=i<1030 ? 0 : s.height(1)-elevation(walker.pos,g.bits);
                contact=i>=820 && (i-820)%53==0 && (i-820)/53<8;
            }
            m.ambience(ear,listener,g.time,0,g.bits);
            if(contact) {
                g.emit(Sound::Step,1,walker.pos,1,17);
                Event e=g.events.back();
                if(i>=820) {
                    const int k=(i-820)/53;
                    if(k<4)matched[k]=e;
                    else {
                        e.take=matched[k-4].take;
                        e.pitchDraw=matched[k-4].pitchDraw;
                    }
                }
                m.sound(e,ear,0,g.bits,g.time);
            }
        } else if(reel=="swings") {
            // Each pair is a miss, then a contact. End in the relay with
            // six material responses heard from alternating sides.
            const int beat=i/100, t=i%100;
            if(beat<12) {
                int arm=beat<6 ? beat/2 : 2;
                bool close=beat<6;
                ear.pos=close ? Vec{9.14f,-18.9f} : Vec{-3,54};
                m.insideRoom=!close;
                Vec source=ear.pos+Vec{close?0.f:(beat%2?1.56f:-1.56f),close?0.f:-1.13f};
                if(t==21)emit(Sound::Swipe,source,arm,beat%4,.82f,close?0:1);
                if((!close || beat%2) && t==21+int(std::round(100*swings[arm].air/60.f))) {
                    constexpr ContactSound materials[]{ContactSound::Hard,ContactSound::Metal,ContactSound::Wood,
                                                       ContactSound::Dirt,ContactSound::Water,ContactSound::Horror};
                    auto kind=close ? ContactSound(arm) : materials[beat-6];
                    emit(Sound::Contact,source+Vec{0,-.84f},int(kind),(beat/2)%4,1,close?0:1);
                }
            }
        } else if(reel=="gates") {
            // Listen from inside the relay. Alternate a full cycle with
            // a reversal under load. Use the same emitted events as play.
            ear.pos={-3,54};ear.yaw=pi; m.insideRoom=true;
            if(i==0) {
                for(auto &a:g.a) a.hp=0;
                g.bits=0x3ffd;
            }
            if(i*60/100>g.time) {++g.time;g.slideDoors();}
            if (i==70 || i==287 || i==460 || i==486 || i==677 || i==880)
                g.shiftDoor(1);
            state=g.bits;
            for(const auto &e:g.events) m.sound(e,ear,0,state);
            g.events.clear();
            m.lastBeat=g.time/38;
            m.ambience(ear,listener,g.time,0,state);
            if(i>=13 && i<975 && (i-13)%53==0)
                emit(Sound::Step,{-6.f+(i/53%5),59},0,(i/53)%4,.93f,7,Road,24);
        } else if(reel=="steps") {
            // Four heel-to-toe contacts per surface. End with a quiet walk,
            // fast heavy steps, a landing and a crawl on loose ground.
            int n=i/235,t=i%235;
            m.insideRoom=n==1;
            if (n<5 && t>=20 && (t-20)%53==0 && t<205) {
                int k=(t-20)/53;
                emit(Sound::Step,ear.pos,0,k,1,0,Floor(n),13);
            }
            int age=i-1200;
            if (age>=0 && age<180 && age%60==0)
                emit(Sound::Step,ear.pos,1,age/60,.53f,0,Earth,8);
            if(age>=184 && age<365 && (age-184)%29==0)
                emit(Sound::Step,ear.pos,2,((age-184)/29)%4,1.4f,0,Earth,31);
            if(age==397) emit(Sound::Step,ear.pos,4,2,1.5f,0,Earth,31);
            if(age>=466 && (age-466)%53==0) emit(Sound::Step,ear.pos,3,(age-466)/53,.41f,0,Earth,15);
        } else if(reel=="pulses") {
            int voice=i/400,t=i%400;
            ear.pos=t<112 ? Vec{0,73} : Vec{0,50};
            m.insideRoom=t>=112;
            if(t==21 || t==151) emit(Sound::Pulse,ear.pos,voice,0,1,0);
            if(t==251 || t==284 || t==317) {
                int k=(t-251)/33;
                emit(Sound::Pulse,Vec{float(4-4*k),48},voice,k+1,.9f);
            }
        } else if(reel=="calls") {
            int species=i/500,t=i%500;
            ear.pos={-66,-62};
            Vec direction=(species%2)?Vec{-.86f,-.51f}:Vec{.86f,-.51f};
            if(t==9) emit(Sound(int(Sound::BreathRasp)+species),ear.pos+direction*21,0,0,1.1f);
            if(t==192 || t==262)
                emit(Sound::Scrape,ear.pos+direction*(t==192?9:5),species,t==192?1:2,.96f);
            if(t==307) emit(Sound(int(Sound::RushTell)+species),ear.pos+direction*4,0,0,1.29f);
        } else if(reel=="contact") {
            // A scripted listening test at the Relay. Feed the live mixer
            // the same short-lived strikes and moving bolts the game sends.
            ear.pos={-4,52}; ear.yaw=pi;
            g.time=i*60/100;
            passage(227,1172);
            g.bits=state;
            m.lastBeat=g.time/38;
            m.ambience(ear,listener,g.time,0,state);
            g.effects.clear();
            const Vec outside{-4,60},inside{-3,54};
            if (i==12) emit(Sound::BreathVenin,outside,0,1,1.2f);
            if (i>=36 && i<=193 && (i-36)%52==0)
                emit(Sound::Step,{-2.5f-((i-36)/52),60},0,(i-36)/52,1.12f,9,Road,24);
            if (i==227 || i==1172) emit(Sound::Door,world(state).doors[1],0,i==227?1:2,1,-1);
            if (i==288 || i==341) emit(Sound::Step,inside,0,i==288?0:1,.96f,9,Metal,27);
            if (i==416 || i==447 || i==503) {
                Vec launch{i<500?-5.2f:-2.7f,55};
                emit(Sound::Pulse,launch,3,i==416?0:i==447?1:2,.96f,9);
                g.trace(9,{launch,{launch.x,31},1.6f,1.4f},false,state);
            }
            if (i==596) emit(Sound::VenomTell,outside,0,3,1.21f);
            if (i==685) g.bolts[0]={outside,{-3,49},1.49f,1.21f,g.time,g.time+53,0,8,Venin};
            if (i==774) {
                g.bolts[0].impact=g.time;
                emit(Sound::HollowHit,g.bolts[0].end,0,1,.84f);
            }
            if (i==815 || i==861) emit(Sound::Scrape,inside,1,i==815?0:3,1);
            if (i==921 || i==962) {
                emit(Sound::Pulse,ear.pos,0,i==921?1:3,1,0);
                g.trace(0,{ear.pos,inside,1.65f,1.24f},true,state);
            }
            if (i==962) {
                Strike s{};
                s.kind=Fx::Fall;s.body.faction=2;s.frame=g.time;s.round=g.round;
                s.owner=8;s.from=ear.pos;s.to=inside;s.seed=8120;
                g.effects.push_back(s);
            }
            if (i>1172 && i<1325 && i%43==0)
                emit(Sound::Step,ear.pos,0,(i/43)%4,.86f,0,Metal,17);
            if (i==1240) emit(Sound::Breath,ear.pos,0,2,1,0);
            m.impactsFor(g,ear,0);
        } else if(reel=="threshold") {
            // Same sequence beyond the Relay entrance. Then one rotation
            // mid-cry while the door closes. No scripted pan or fake filter.
            int t=i%520;
            ear.pos={-8,45};
            ear.yaw=i<1040 ? pi : pi+pi*clamp((t-140)/130.f,0.f,1.f);
            passage(477,1330);
            if(i<1560) {
                m.lastBeat=i*60/100/38;
                m.ambience(ear,listener,i*60/100,0,state);
                if(t==20 || t==78 || t==136)
                    emit(Sound::Step,{-7,60},0,(t-20)/58,1.32f,7,Road,27);
                if(t==182) emit(Sound::BreathRasp,{-7,60},0,0,1.1f);
                if(t==374) emit(Sound::Pulse,{-7,60},3,0,1);
                if(i==477 || i==1330) emit(Sound::Door,world(state).doors[1],0,0,1.f,-1);
            }
        } else {
            if(i>=25 && i<425 && (i-25)%50==0) {
                int k=(i-25)/50;
                emit(Sound::Step,ear.pos,0,k%4,1,0,k<4?Earth:Metal,16);
            }
            if(i==470) emit(Sound::Pulse,ear.pos,0,0,1,0);
            if(i==580 || i==607) emit(Sound::Pulse,{3,72},1,(i-580)/27,.94f);
            if(i==704) emit(Sound::BreathRasp,{-6,72},0,0,1.1f);
            if(i==903 || i==966) emit(Sound::Scrape,{-3,71},0,i==903?0:1,.92f);
            if(i==1028) emit(Sound::RushTell,{-2,72},0,0,1.29f);
        }
        float buf[960];
        m.mix(buf,480);
        for(float value:buf) {
            if(!std::isfinite(value) || std::abs(value)>=1) throw std::runtime_error("Invalid stereo sample");
            peak=std::max(peak,std::abs(value));
            power+=value*value;
            float fade=std::min({1.f,float(i+1)/12,(total-i)/32.f});
            output.push_back(int16_t(32767*fade*value));
        }
    }
    std::cout<<reel<<" / "<<total/100<<" s / peak "<<peak<<" / RMS "<<std::sqrt(power/output.size())<<"\n";
    if(peak<.038f) throw std::runtime_error("Fixture is silent");
    encode(path,output);
}
}
int main(int argc,char **argv) try {
    if(argc<2 || argc>3) throw std::runtime_error("field-audio folder [compare|steps|spatial|pulses|calls|threshold|contact|gates|swings]");
    if(argc==3) render(string(argv[1])+"/"+argv[2]+".wav",argv[2]);
    else for(auto name:{"compare","steps","spatial","pulses","calls","threshold","contact","gates","swings"}) render(string(argv[1])+"/"+name+".wav",name);
} catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
