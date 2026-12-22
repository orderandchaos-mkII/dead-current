#include "audio.hpp"
#include "acoustic-space.hpp"
#include "weather-film.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace dc;
using foley::StormAudio;
namespace {
#define CHECK(test) do {if(!(test))throw std::runtime_error(std::to_string(__LINE__)+" " #test);}while(false)
constexpr int hz=Mixer::hz;
using Stereo=array<float,2>;

struct Meter {
    double l=0,r=0,lr=0,high=0;
    float peak=0,last=0;
    int n=0;
    void add(Stereo sample) {
        auto [a,b]=sample;
        CHECK(std::isfinite(a+b));
        peak=std::max({peak,std::abs(a),std::abs(b)});
        l+=a*a;r+=b*b;lr+=a*b;
        high+=(a-last)*(a-last);
        last=a;++n;
    }
    double power() const {return (l+r)/(2*n);}
    double rms() const {return std::sqrt(power());}
    double width() const {return 1-lr/std::sqrt(l*r);}
};

Meter bed(StormAudio &field,float shelter,float rain=1,float foreground=0){
    field.reset();
    Meter out;
    for(int i=0;i<5*hz;++i){
        Stereo frame{};
        field.mix(frame,shelter,.54f,rain,.15f,0,foreground);
        if(i>=hz/2)out.add(frame);
    }
    return out;
}

void shelter(StormAudio &field){
    auto yard=bed(field,1),awning=bed(field,.61f),room=bed(field,.22f);
    auto ducked=bed(field,1,1,.19f);
    std::cout<<"Street, canopy, room, speech RMS "<<yard.rms()<<" "<<awning.rms()
             <<" "<<room.rms()<<" "<<ducked.rms()<<"\n";
    CHECK(yard.rms()>.015 && yard.rms()<.04 && yard.peak<.4);
    CHECK(yard.width()>.45 && yard.width()<1.15);
    CHECK(awning.power()<yard.power() && awning.power()>room.power()*1.8);
    CHECK(room.power()>.012*yard.power() && room.power()<.23*yard.power());
    CHECK(yard.high>room.high*4);
    CHECK(ducked.rms()>.50*yard.rms() && ducked.rms()<.65*yard.rms());
}

void gate(StormAudio &field,int district){
    WorldState bits(0,district,1);
    const auto &plan=acoustic::plan(bits);
    for(auto &p:plan.portals){
        if(p.gate<0)continue;
        Actor ear{};
        ear.pos=p.at-p.outward*1.25f;
        int room=acoustic::roomAt(ear.pos,bits);
        if(room<0 || blocked(ear.pos,bits) || !acoustic::audible(ear.pos,p.at-p.outward*.4f,bits))continue;
        auto through=[&](int left,float turn){
            bits.doors=uint16_t(1u<<p.gate);
            bits.position(p.gate,left);
            ear.yaw=std::atan2(p.outward.x,-p.outward.z)+turn;
            field.reset();
            auto air=storm::sample(bits,2000,ear.pos);
            field.listen(ear,2000,bits,air,room);
            Meter out;
            for(int i=0;i<hz*2;++i){
                Stereo s{};
                field.mix(s,.22f,.5f,1,0,0,0);
                if(i>hz/3)out.add(s);
            }
            return out;
        };
        auto closed=through(31,pi/2),half=through(15,pi/2);
        auto left=through(0,pi/2),right=through(0,-pi/2);
        std::cout<<"District "<<district<<" gate "<<p.gate<<" closed, half, open "
                 <<closed.rms()<<" "<<half.rms()<<" "<<left.rms()<<"\n";
        CHECK(closed.power()<half.power() && half.power()<left.power());
        CHECK(left.l>1.6*left.r && right.r>1.6*right.l);
        CHECK(left.high>closed.high*2);
        return;
    }
    throw std::runtime_error("No reachable sliding gate");
}

Meter strike(StormAudio &field,float metres,bool turn=false,float shelter=1,int shape=0,int take=1){
    field.reset();
    Actor ear{};
    WorldState bits{};
    auto air=storm::sample(bits,0,ear.pos);
    field.listen(ear,0,bits,air,-1);
    Event e{{metres,0},1,Sound::Thunder,-1,Road,0,0,uint8_t(shape),uint8_t(take)};
    field.strike(e,ear);
    int arrival=int(std::round(metres*hz/343.f));
    Meter pre,head,roll,tail;
    int onset=-1;
    for(int i=0;i<arrival+hz*8;++i){
        if(turn && i==hz/4){
            ear.yaw=pi;
            field.listen(ear,15,bits,air,-1);
        }
        Stereo s{};
        field.mix(s,shelter,0,0,0,0,0);
        if(i>hz/3 && i<arrival)pre.add(s);
        if(i<arrival)continue;
        if(i<arrival+hz/2){
            head.add(s);
            if(onset<0 && std::max(std::abs(s[0]),std::abs(s[1]))>.035f)onset=i-arrival;
        }
        if(i>=arrival+hz && i<arrival+2*hz)roll.add(s);
        if(i>=arrival+3*hz && i<arrival+5*hz)tail.add(s);
    }
    CHECK(pre.peak<.034f && pre.rms()<.006);
    CHECK(onset>=0 && onset<hz/6);
    CHECK(head.peak<1.6 && roll.peak<1.6);
    CHECK(head.rms()>.035 && roll.rms()>.034 && tail.rms()>.006);
    CHECK(tail.rms()<roll.rms());
    std::cout<<"Travel "<<arrival<<", transient +"<<onset<<", RMS "<<head.rms()<<" "
             <<roll.rms()<<" "<<tail.rms()<<", right/left "<<head.r/head.l<<"\n";
    return head;
}

void arrivals(StormAudio &field){
    auto near=strike(field,343),far=strike(field,858),covered=strike(field,343,false,.22f);
    auto facing=strike(field,343,true);
    CHECK(near.r>2*near.l && facing.l>2*facing.r);
    CHECK(near.high>far.high*6 && near.high>covered.high*4);
    CHECK(near.power()>far.power() && near.power()>covered.power());
    auto crawler=strike(field,570,false,1,1);
    CHECK(crawler.high!=near.high);
    for(int take:{0,2,3})strike(field,635,false,1,0,take);
}

void forecast(const string &root) {
    auto m=std::make_unique<Mixer>(root,false);
    Actor ear{};
    ear.pos={97.15f,-48};
    Player listener{};
    WorldState bits{};
    using storm::Sky;
    for(auto sky:{Sky::Rubine,Sky::Overcast,Sky::Rain,Sky::Clear,Sky::Glass,Sky::Aurora}) {
        weatherTest::opening(bits,sky);
        m->ambience(ear,listener,0,0,bits);
        CHECK((m->targetRain>0)==(sky==Sky::Rain || sky==Sky::Rubine || sky==Sky::Glass));
        CHECK((m->targetAurora>0)==(sky==Sky::Aurora));
    }
    auto c=weatherTest::squall(bits);
    for(int now=c.start;now<c.end;now+=41) {
        auto air=storm::sample(bits,now,ear.pos);
        m->ambience(ear,listener,now,0,bits);
        CHECK(m->targetRain==air.rain && m->targetGust==air.gust);
    }
}

void callback(const string &root){
    auto m=std::make_unique<Mixer>(root,false);
    CHECK(m->stormAudio.ready());
    m->targetRain=.96f;m->targetGust=.82f;
    Actor ear{};
    m->effects=m->chat=0;
    Event bolt{{0,-343},1,Sound::Thunder,-1,Road,0,0,0,1};
    m->sound(bolt,ear,0,{});
    for(auto &v:m->voices)CHECK(!v.data);
    vector<float> whole(hz*6),split(whole.size());
    const auto start=std::chrono::steady_clock::now();
    m->mix(whole.data(),int(whole.size()/2));
    auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start);
    std::cout<<"Three seconds mixed in "<<elapsed.count()*1000<<" ms\n";
    auto reset=[&](){
        m->stormAudio.reset();m->weather={};m->reverb={};m->phase=0;
        m->rain=0;m->gust=.5f;
        m->sound(bolt,ear,0,{});
    };
    reset();
    for(int i=0;i<int(split.size()/2);i+=521)
        m->mix(split.data()+2*i,std::min(521,int(split.size()/2)-i));
    CHECK(whole==split);
    CHECK(*std::max_element(whole.begin(),whole.end())>.2f);
    // Silence includes the existing room return and any in-flight thunder.
    m->environment=0;
    m->mix(split.data(),hz);
    CHECK(std::all_of(split.begin(),split.begin()+2*hz,[](float x){return x==0;}));
    reset();
    m->mix(split.data(),3*hz);
    CHECK(std::all_of(split.begin(),split.end(),[](float x){return x==0;}));
}
} // namespace

int main(int argc,char **argv){
    try{
        if(argc==4 && (string(argv[2])=="--mix" || string(argv[2])=="--gate")){
            std::ofstream track(argv[3],std::ios::binary);
            auto g=std::make_unique<Game>(1986);
            auto m=std::make_unique<Mixer>(argv[1]);
            if(string(argv[2])=="--gate")weatherGate(*g,*m,track);
            else weatherFilm(*g,*m,track,[](const Actor &,bool){});
            return 0;
        }
        CHECK(argc==2);
        string root=argv[1];
        StormAudio field;
        CHECK(!field.ready() && !field.load(root+"ambience.dca"));
        CHECK(field.load(root+"weather.dca") && field.ready());
        CHECK(!field.load(root+"absent") && field.ready());
        shelter(field);
        for(int d=0;d<districtCount;d++)gate(field,d);
        arrivals(field);
        forecast(root);
        callback(root);
        std::cout<<"Storm recordings, distance, direction, shelter, room paths and bus isolation passed\n";
    }catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 1;}
}
