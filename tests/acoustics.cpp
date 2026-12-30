#include "audio.hpp"
#include "acoustic-space.hpp"
#include "impacts_audio.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>

using namespace dc;
using Kind=impacts::Kind;
#define CHECK(expr) do { if (!(expr)) throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#expr); } while (false)
namespace {
#ifdef DC_FULL_DISTRICTS
Paths reciprocal(Vec a,Vec b,WorldState bits) {
    auto f=acoustics(a,0,b,bits),r=acoustics(b,pi,a,bits);
    CHECK(f.count==r.count && f.count>=1 && f.count<=2);
    for(int i=0;i<f.count;i++) {
        CHECK(f.route[i].gain==r.route[i].gain && f.route[i].delay==r.route[i].delay);
        CHECK(f.route[i].gain>0 && std::isfinite(f.route[i].pan));
        CHECK(f.route[i].delay>=f.route[0].delay-.00001f);
    }
    return f;
}
void districtPortals(int district) {
    WorldState closed{0,uint8_t(district)},open{0x3fff,uint8_t(district)};
    open.unlatched=7;
    auto &m=trial::layout(district);
    int gates=0,around=0,rooms=0,alternate=0,returns=0;
    RoomTail rt;
    for(int id=0;id<int(m.interiors.size());id++) {
        auto &r=m.interiors[id];
        bool routed=false;
        for(int i=0;i<r.doors;i++) {
            auto &door=m.thresholds[r.first+i];
            auto ear=door.at-door.out*.86f, street=door.at+door.out*.86f;
            if(acoustic::roomAt(ear,open)!=id||acoustic::roomAt(street,open)==id)
                std::cerr<<"Mismatch "<<id<<" "<<i<<" at "<<door.at.x<<" "<<door.at.z<<" in/out "<<acoustic::roomAt(ear,open)<<" "<<acoustic::roomAt(street,open)<<"\n";
            CHECK(acoustic::roomAt(ear,open)==id && acoustic::roomAt(street,open)!=id);
            rt.select(ear,closed);float rt60=rt.rt60;
            rt.select(ear,open);CHECK(rt.rt60>=.48f && rt.rt60<=rt60 && rt60<=1.75f);
            auto echoes=earlyReturns(ear,0,ear,open,Sound::Pulse);
            bool ceiling=false;
            for(int j=0;j<echoes.count;j++) {
                auto &e=echoes.echo[j];
                CHECK(e.gain>0 && e.delay>0 && e.delay<.2f);
                if(e.ceiling) {
                    CHECK(std::abs(e.delay*343-(2*r.ceiling-2.93f))<.0001f);
                    ceiling=true;
                } else ++returns;
            }
            CHECK(ceiling && !earlyReturns(ear,0,street,open,Sound::Pulse).count);
            auto direct=reciprocal(ear,street,open);
            auto shut=reciprocal(ear,street,closed);
            if(direct.count!=1 || direct.route[0].gain<=.8f)
                std::cout<<"Portal "<<id<<" "<<i<<" at "<<door.at.x<<" "<<door.at.z
                         <<" x"<<direct.count<<" gain "<<direct.route[0].gain<<" height "<<elevation(ear,open)<<"-"<<elevation(street,open)<<std::endl;
            CHECK(direct.count==1 && direct.route[0].gain>.8f);
            if(door.gate>=0) {
                WorldState moving=open;
                moving.position(door.gate,15);
                auto half=reciprocal(ear,street,moving);
                CHECK(shut.route[0].gain<half.route[0].gain && half.route[0].gain<direct.route[0].gain);
                ++gates;
            } else CHECK(shut.route[0].gain==direct.route[0].gain);
            // Move across the street until the direct ray hits the jamb.
            // A diffracted return must come from the physical threshold.
            Vec tangent{door.out.z,-door.out.x};
            bool found=false;
            // Projecting entrances need a second line of samples beyond the reveal.
            for(float depth:{.86f,.61f,.47f,1.03f,1.4f,2.04f,2.6f}) {
              for(float scale:{1.5f,-1.5f,1.9f,-1.9f,1.22f,-1.22f,2.41f,-2.41f,1.02f,-1.02f,.88f,-.88f}) {
                Vec source=door.at+door.out*depth+tangent*(door.width*scale);
                if(blocked(source,open,.3f))continue;
                auto indirect=reciprocal(ear,source,open);
                if(indirect.count!=2 || dist(indirect.route[1].apparent,door.at)>.002f)continue;
                CHECK(indirect.route[1].gain>indirect.route[0].gain);
                auto rev=acoustics(source,0,ear,open);
                CHECK(dist(rev.route[1].apparent,door.at)<.002f);
                auto other=reciprocal(ear,source,closed);
                if(door.gate>=0)CHECK(other.count==1 || dist(other.route[1].apparent,door.at)>.002f);
                else CHECK(other.count==2);
                ++around;
                alternate+=i>=2;
                found=routed=true;
                break;
              }
              if(found)break;
            }
            if(!found)std::cout<<"No open corner at "<<id<<" / "<<door.at.x<<","<<door.at.z<<"\n";
        }
        rooms+=routed;
    }
    std::cout<<world(open).name<<": "<<rooms<<"/"<<m.interiors.size()<<" spaces, "<<around
             <<"/"<<m.thresholds.size()<<" indirect routes ("<<alternate<<" third doors), "
             <<gates<<" sliding gates, "<<returns<<" wall returns\n";
    // A pair of outdoor checkpoints shares the shutter controller.
    int checkpoints=0;
    for(const auto &door:m.doors)checkpoints+=door.width>3.6f;
    CHECK(checkpoints==2 && gates+checkpoints==WorldState::gates+2*WorldState::locks &&
          alternate>0 && returns>int(m.interiors.size()));
    CHECK(rooms==int(m.interiors.size()) && around==int(m.thresholds.size()));
}
void indexedWalls(int district) {
    WorldState bits{0,uint8_t(district)};
    std::mt19937 random(307);
    auto sample=[&] {return float(int(random()%1025)-512);};
    auto &m=trial::layout(district);
    for(int i=0;i<1024;i++) {
        auto &t=m.thresholds[i%m.thresholds.size()];
        Vec a=i%4==0 ? Vec{sample(),sample()} : t.at-t.out*.7f;
        Vec b{sample(),sample()};
        if(i%4==1)b.z=a.z;
        if(i%4==2)b.x=a.x;
        if(i%4==3)b=a+front(sample())*float(i%86);
        auto ray=acoustic::segment(a,b,bits);
        int walls=0;
        float lo,hi;
        for(auto &block:m.blocks)if(ray.intersectWorld(block,bits,lo,hi))++walls;
        if(ray.intersectWorld(bits.shutter(),bits,lo,hi))++walls;
        CHECK(acoustic::structures(ray,bits)==walls);
        CHECK(bool(acoustic::structures(ray,bits,true))==bool(walls));
        reciprocal(a,b,bits);
    }
}
void neighbouringRooms(int district) {
    WorldState bits{0x3fff,uint8_t(district)};
    auto &m=trial::layout(district);
    auto via=[&](int room,Vec apparent) {
        auto &r=m.interiors[room];
        for(int i=0;i<r.doors;i++)if(dist(m.thresholds[r.first+i].at,apparent)<.002f)return true;
        return false;
    };
    int pairs=0;
    for(auto &a:m.thresholds)for(auto &b:m.thresholds) {
        if(a.at.x>=b.at.x || dist(a.at,b.at)>45)continue;
        auto ear=a.at-a.out*.86f,source=b.at-b.out*.86f;
        auto left=acoustic::roomAt(ear,bits),right=acoustic::roomAt(source,bits);
        if(left==right)continue;
        auto paths=reciprocal(ear,source,bits);
        if(paths.count<2)continue;
        CHECK(via(left,paths.route[1].apparent));
        CHECK(via(right,acoustics(source,0,ear,bits).route[1].apparent));
        ++pairs;
    }
    CHECK(pairs>0);
    std::cout<<pairs<<" neighbouring room paths with distinct apparent origins\n";
}
#else
void reflections() {
    int arrivals=0;
    for(int area:dc::mapSize::rotation) {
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

void muzzleReports(Mixer &m) {
    // Compare the very same recorded take at each perspective. Difference
    // energy measures the bite of the high end even at equal mastered gain.
    struct Read {double level,edge;};
    auto measure=[&](float metres,Item muzzle,Item coil=None) {
        Kit k{Vesper};
        k.parts[2]=muzzle;
        k.parts[coilSlot]=coil;
        CHECK(k.valid());
        Event shot{{},k.reportGain(),Sound::Pulse,0,Road,0,0,1};
        shot.timbre=k.reportTone();
        shot.muzzle=muzzle;
        const auto &clip=m.sampleFor(shot);
        ShotColour voice;
        voice.set(shot,metres,true);
        double power=0,difference=0,last=0;
        for(int i=0;i<int(clip.size());i++) {
            const double x=voice.sample(clip[i],i);
            power+=x*x;
            difference+=(x-last)*(x-last);
            last=x;
        }
        CHECK(power>0 && std::isfinite(power));
        return Read{std::sqrt(power/clip.size())*shot.volume,difference/power};
    };
    for(float metres:{5.f,35.f,90.f}) {
        auto bare=measure(metres,None),hush=measure(metres,Hush),veil=measure(metres,Veil);
        auto night=measure(metres,Hush,DuskCoil),boost=measure(metres,Surge,RedlineCoil);
        CHECK(bare.level>hush.level && hush.level>veil.level && boost.level>bare.level);
        CHECK(bare.edge>hush.edge && hush.edge>veil.edge);
        // Dusk with Hush and standard with Veil have nearly the same
        // nominal gain. They must still sound different.
        CHECK(night.edge>veil.edge*1.05);
    }
    Event shot{{},1,Sound::Pulse,0,Road};
    shot.timbre=4; shot.muzzle=Hush;
    CHECK(relaySound(shot,{125,0}));
    shot.muzzle=Veil;
    CHECK(!relaySound(shot,{125,0}) && relaySound(shot,{90,0}));
}
void automaticFire(Mixer &m) {
    Actor ear{};
    ear.pos={0,73};
    Event shot{ear.pos,1,Sound::Pulse,0,Road,0,0,1};
    for(int tone:{1,5})for(int mode=0;mode<3;++mode) {
        shot.tone=tone;
        shot.timbre=mode;
        ShotColour direct,indirect;
        direct.set(shot,0,true);
        indirect.set(shot,0);
        CHECK(direct.drive && !indirect.drive && direct.shooter==shot.who);
        // Listen to the drive in isolation. It bridges the interval between
        // the first two reports and releases before the sample ends.
        const auto &motor=*direct.drive;
        auto power=[&](int from,int to) {
            double sum=0;
            for(int i=from*48;i<to*48;++i)sum+=motor.at(i)*motor.at(i);
            return sum/((to-from)*48);
        };
        CHECK(!motor.front() && motor.size()<406*48);
        CHECK(power(34,95)>.001 && power(360,390)<power(34,95)*.01);
        CHECK(power(34,95)<.06);
    }
    m.voices={};
    shot.tone=1;
    shot.timbre=0;
    m.sound(shot,ear,0,{});
    shot.who=1;
    m.sound(shot,ear,0,{});
    float samples[2*4800];
    m.mix(samples,4800);
    shot.who=0;
    shot.take=1;
    m.sound(shot,ear,0,{});
    int first=0,next=0,other=0;
    for(auto &v:m.voices)if(v.data && v.shot.drive) {
        if(v.shot.shooter==1) {
            CHECK(v.shot.cut==Mixer::hz);
            ++other;
        } else if(v.cursor>0) {
            CHECK(std::abs(v.shot.cut-4800)<2);
            ++first;
        } else {
            CHECK(v.shot.cut==Mixer::hz);
            ++next;
        }
    }
    CHECK(first==1 && next==1 && other==1);
    m.mix(samples,4800);
    for(float x:samples)CHECK(std::isfinite(x) && std::abs(x)<=1.f);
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
    g.effects.assign(8,s);
    m.impactsFor(g,ear,0);
    CHECK(has(Kind::Stone)==2);
    g.effects.front().owner=3;
    m.voices={};
    m.impactsFor(g,ear,0);
    CHECK(has(Kind::Stone)==3);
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
#endif
}
int main() try {
#ifdef DC_FULL_DISTRICTS
    for(int area:dc::mapSize::rotation) {
        districtPortals(area);
        indexedWalls(area);
        neighbouringRooms(area);
    }
#else
    reflections();feedback();
    Mixer mixer;
    movingPortal(mixer);muzzleReports(mixer);automaticFire(mixer);hits(mixer);stress(mixer);
#endif
} catch(const std::exception &e) {std::cerr<<e.what()<<"\n";return 1;}
