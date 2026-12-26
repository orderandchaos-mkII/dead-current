// The offline camera links the shipping desktop renderer. It never opens a
// player save, connects to a server, or reads input from a microphone.
#include <iostream>
#include "app.hpp"
#include "stills.hpp"
#include "weather-fixture.hpp"
#include "runner.hpp"
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>
#include <cstdio>
#include <cstdlib>

namespace fieldnotes {
using namespace dc;

// Each tick produces one stereo block. Preview sampling only changes the
// readback cadence. A movie goes straight to FFmpeg, bottom scanline first.
struct Camera {
    App &app;
    int width,height,skip,from,until;
    int clock=0,frames=0;
    Sheet frame;
    std::ofstream audio;
    bool writeSound=false;
    std::string folder;
    std::set<int> selection;
    bool portrait=std::getenv("DC_PORTRAIT")!=nullptr;
    explicit Camera(App &owner,char **params)
        :app(owner),width(std::stoi(params[2])),height(width*9/16),skip(std::stoi(params[3])),
         from(std::stoi(params[4])),until(std::stoi(params[5])),frame(std::getenv("DC_PORTRAIT")?1080:width,std::getenv("DC_PORTRAIT")?1920:height),folder(params[7]) {
        if(portrait && (width<1080 || height<1920))throw std::runtime_error("Small film gate");
        if(skip<1 || until<1 || from<0 || until<=from)throw std::runtime_error("Invalid interval");
        if(std::string(params[6])!="-"){
            audio.open(params[6],std::ios::binary);
            if(!audio)throw std::runtime_error("Cannot open stereo stream");
            writeSound=true;
        }
        if(const auto *numbers=std::getenv("DC_STILLS")){
            if(folder=="-" || writeSound)throw std::runtime_error("Frame picks require still mode");
            std::istringstream list(numbers);
            std::string value;
            while(std::getline(list,value,','))selection.insert(std::stoi(value));
        }
        app.ui.w=1280;
        app.mx=32;app.my=680;
        app.v.ink=1;
        app.v.menu=false;
        ultraStill(app.v,false);
    }
    bool running()const {return clock<until*2;}
    bool recording()const {return running() && clock>=2*from;}
    bool expose()const {
        return recording() && (clock-2*from)%(skip*2)==0 &&
               (selection.empty() || selection.count(clock/2));
    }
    void write(const std::string &key={}){
        if(portrait){
            // A native 9:16 section of a full 3424 by 1926 exposure. Leave
            // room for the authored weapon placement in first person.
            const int offset=std::stoi(std::getenv("DC_PORTRAIT"));
            const int x=(width-frame.w)/2+offset;
            if(x<0 || x+frame.w>width)throw std::runtime_error("Crop outside film gate");
            glPixelStorei(GL_PACK_ROW_LENGTH,0);
            glReadPixels(x,(height-frame.h)/2,frame.w,frame.h,GL_RGBA,GL_UNSIGNED_BYTE,frame.pixels.data());
            if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("Portrait readback failed");
        }else frame.take(0,0,width,height);
        if(folder!="-"){
            std::ostringstream name;
            name<<folder<<"/";
            if(key.empty())name<<std::setfill('0')<<std::setw(6)<<clock/2;
            else name<<key;
            frame.save(name.str());
        }else if(std::fwrite(frame.pixels.data(),4,frame.w*frame.h,stdout)!=size_t(frame.w*frame.h))
            throw std::runtime_error("Encoder closed video stream");
        ++frames;
    }
    void picture(bool hud,bool clear=false,const std::string &key={}){
        ultraStill(app.v,clear);
        app.scene.render(app.game,app.id,app.v,width,height);
        if(hud)app.draw();
        write(key);
    }
    void tickSound(){
        static_assert(Mixer::hz==48000);
        array<float,2*Mixer::hz/60> sound{};
        app.audio.mixer.mix(sound.data(),Mixer::hz/60);
        if(writeSound && recording()){
            audio.write(reinterpret_cast<const char*>(sound.data()),sizeof(sound));
            if(!audio)throw std::runtime_error("Encoder closed stereo stream");
        }
        ++clock;
    }
    void log()const {
        std::cerr<<"Frames "<<frames<<" / "<<clock<<" ticks"<<std::endl;
    }
};

void live(Camera &camera,int district,int book,bool hud) {
    auto &app=camera.app;
    auto &g=app.game;
    Runner r(g,district,book,true);
    r.begin();
    app.alive=true;app.show(Raid);
    auto &v=app.v;
    v.yaw=r.me.yaw;
    app.lastArm=-1;
    int result=-1;
    std::cerr<<"Conditions "<<int(storm::cell(g.bits,0).sky)<<" / "<<g.bits.weatherSeed<<std::endl;
    while(camera.running()){
        if(!r.done){
            r.step();
            const auto in=g.input[0];
            auto gait=v.gait;
            v.yaw=in.yaw;v.pitch=in.pitch;
            app.fire=in.fire;app.ads=in.ads;
            // The controller above has already advanced one simulation
            // tick. Run the matching presentation and spatial mix once.
            app.debt=-tick;
            app.update(tick);
            if(app.alive){
                app.controls=in;
                gait.update(r.me,r.p,in,v.yaw,tick,g.held(0),r.me.floor(g.bits));
                v.gait=gait;
                if(r.p.opened>=0 && app.page==Raid)app.show(Pack);
                if(r.p.opened<0 && app.page==Pack)app.show(Raid);
            }
            if(r.done)result=camera.clock;
        }else{
            if(camera.clock-result>=165 && !(camera.clock%2))break;
            app.update(tick);
        }
        if(camera.expose())camera.picture(hud);
        camera.tickSound();
    }
    std::cerr<<"End "<<int(r.p.result)<<" "<<int(r.journey)<<"m "<<r.stops<<" searches "
             <<r.finds<<" pickups "<<r.shots<<" shots "<<r.impacts<<" hits "<<r.enemies<<" observed deaths "
             <<r.jams<<" obstructions"<<std::endl;
}
// Sightline, motion and weather on the same physical set. Negative skies
// request a discharge near the middle of a take from an actual forecast.
struct Shot {
    string tag;
    int area=0,length=0,sky=0,night=0,start=0,pose=0,body=0;
    float lift=0,pan=0,end=0,tilt=0,raise=0,lens=1,lensEnd=1;
    Vec at{},stop{};
    void settle(WorldState &bits) {
        if(sky>=0){
            weatherTest::opening(bits,storm::Sky(sky));
            return;
        }
        float best=99;
        uint32_t choice=0;
        for(int i=0;i<192;++i){
            bits.weatherSeed=i;
            if(storm::cell(bits,0).sky!=storm::Sky::Rubine)continue;
            for(int t=200;t<2600;t+=45){
                auto hit=storm::latest(bits,t);
                if(hit.frame<std::max(180,length) || hit.frame<t-45)continue;
                float d=std::abs(diff(angle(hit.origin-at),pan))+.17f*(1-hit.strength);
                if(d<best){
                    best=d;choice=i;start=hit.frame+(length==1?6:-int(length*.84f));
                }
            }
        }
        if(best==99)throw std::runtime_error("No strike in "+tag);
        bits.weatherSeed=choice;
    }
};
void location(Camera &camera,const string &list,const string &only){
    auto &app=camera.app;auto &g=app.game;
    std::ifstream schedule(list);
    auto &mix=app.audio.mixer;
    if(!mix.stormAudio.ready())throw std::runtime_error("Missing weather recording");
    int area=-1,takes=0;
    string line;
    while(std::getline(schedule,line) && camera.running()){
        if(line.empty() || line[0]=='#')continue;
        std::istringstream r(line);
        Shot s;
        if(!(r>>s.tag>>s.area>>s.length>>s.sky>>s.night>>s.start>>s.lift>>s.pose>>s.body
            >>s.at.x>>s.at.z>>s.stop.x>>s.stop.z>>s.pan>>s.end>>s.tilt>>s.raise)
            || s.area<0 || s.area>=districtCount || s.length<1 || s.sky>5)
            throw std::runtime_error("Invalid shot "+line);
        if(r>>s.lens){
            if(!(r>>s.lensEnd) || s.body || s.lens<1 || s.lensEnd<1 || s.lens>6 || s.lensEnd>6)
                throw std::runtime_error("Invalid lens "+s.tag);
        }
        if(only!="*" && only!=s.tag)continue;
        if(s.area!=area){
            area=s.area;
            if(takes){
                auto fresh=std::make_unique<Game>(1986);
                g=std::move(*fresh);
                g.cast=mix.cast;
            }
            g.bits.district=area;g.round=0;g.reset();
            if(!g.command(0,{Action::Deploy}))throw std::runtime_error("Deployment failed");
            for(int i=1;i<actors;++i)g.a[i]={};
            g.bits.doors=0x3fff;
            g.events.clear();g.effects.clear();
        }
        auto &eye=app.me();auto &p=app.pack();
        p.walk=p.torch=p.vision=0;
        eye.pose=s.pose;
        app.page=Raid;app.alive=true;
        auto &v=app.v;
        v=View{};v.menu=false;
        g.night=s.night;s.settle(g.bits);
        int duration=s.length*2;
        Vec pos=s.at;
        std::cerr<<s.tag<<" "<<camera.clock/2<<" "<<s.length<<" forecast "<<g.bits.weatherSeed<<" start "<<s.start<<std::endl;
        for(int i=0;i<duration && camera.running();++i){
            g.time=s.start+i;v.time=g.time*tick;
            float t=float(i)/std::max(1,duration-2),turn=Haunting::curve(t);
            eye.deck=s.lift;
            eye.pos=s.at+(s.stop-s.at)*(.72f*t+.28f*turn);
            if(!standingRoom(eye.pos,eye.deck,g.bits)){
                if(s.length==1){
                    std::cerr<<"Obstructed "<<s.tag<<std::endl;
                }else throw std::runtime_error("No footing "+s.tag+" at "+std::to_string(i));
            }
            v.yaw=eye.yaw=s.pan+diff(s.end,s.pan)*turn;
            v.pitch=eye.pitch=s.tilt+(s.raise-s.tilt)*turn;
            if(s.lens>1 || s.lensEnd>1){v.ads=1;v.zoom=s.lens+(s.lensEnd-s.lens)*turn;}
            const float travel=dist(pos,eye.pos);
            eye.speed=travel/tick;
            if(s.body){
                p.walk+=travel;
                gaitPhase(eye,travel);
                if(p.footfall(eye,false))g.emit(Sound::Step,0,eye.pos,loud(p,eye),p.load());
                v.gait.update(eye,p,Input{},eye.yaw,tick,false,eye.floor(g.bits));
            }
            pos=eye.pos;
            auto hit=storm::latest(g.bits,g.time);
            if(hit.frame==g.time)storm::discharge(g,hit);
            mix.ambience(eye,p,g.time,0,g.bits,g.switchboard,&g);
            for(const auto &e:g.events)mix.sound(e,eye,0,g.bits,g.time);
            app.scene.updateEffects(g,tick,0);
            g.effects.clear();g.events.clear();
            if(camera.expose())camera.picture(s.body==2,!s.body,s.length==1?s.tag:string{});
            camera.tickSound();
        }
        ++takes;
    }
    if(!takes)throw std::runtime_error("Missing camera marks "+list);
}
#include "wardrobe.hpp"
#include "performers.hpp"
#include "fitted.hpp"
} // namespace fieldnotes

int main(int argc,char **argv) {
    using namespace fieldnotes;
    try{
        if(argc<10)throw std::runtime_error("assets/ width stride first end pcm output mode seed [arguments]");
        int width=std::stoi(argv[2]);
        if(width<160 || width%16 || width>4096)throw std::runtime_error("Invalid width");
        if(!SDL_Init(SDL_INIT_VIDEO))throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
#ifdef __APPLE__
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
        auto window=SDL_CreateWindow("Dead Current / Field notes",width,width*9/16,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
        if(!window)throw std::runtime_error(SDL_GetError());
        auto context=SDL_GL_CreateContext(window);
        if(!context)throw std::runtime_error(SDL_GetError());
        std::cerr<<glGetString(GL_RENDERER)<<std::endl;
        {
            auto app=std::make_unique<App>(std::stoul(argv[9]),argv[1]);
            app->scene.init(argv[1]);app->ui.init(argv[1]);
            Camera camera(*app,argv);
            std::string mode=argv[8];
            if(mode=="raid" && argc==13)
                live(camera,std::stoi(argv[10]),std::stoi(argv[11]),std::stoi(argv[12])!=0);
            else if(mode=="set" && argc==12)location(camera,argv[10],argv[11]);
            else if(mode=="duel" && argc==12)takes<CallSheet>(camera,argv[10],argv[11],duel);
            else if(mode=="kit" && argc==12)takes<FittingShot>(camera,argv[10],argv[11],kitTake);
            else if(mode=="wardrobe")fittings(camera);
            else throw std::runtime_error("Unknown schedule or wrong arguments");
            camera.log();
        }
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }catch(const std::exception &e){std::cerr<<e.what()<<std::endl;return 1;}
    return 0;
}
