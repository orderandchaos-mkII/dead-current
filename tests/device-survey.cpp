// Native contact sheets of the handling sequence, in the field and on
// both sights. Pass a frame name to inspect one weapon at higher resolution.
#include "benchmark.hpp"
#include "stills.hpp"
#include "device-reel.hpp"
#include <fstream>
#include <iomanip>

namespace {
using namespace dc;
void capture(Renderer &r,Game &game,const string &folder,const string &only,bool remote,bool magazines) {
    game.bits=WorldState(0,0);
    game.a={};
    game.time=432;
    game.loot.clear();
    auto &body=game.a[0];
    body.pos={6.18f,301.57f};
    body.hp=100;
    body.yaw=std::atan2(24.53f-body.pos.x,body.pos.z-289.562f);
    const int actor=remote?1:0;
    auto &subject=game.a[actor];
    if(remote) {
        subject=body;
        subject.pos=body.pos+front(body.yaw)*1.55f;
        subject.yaw=body.yaw-pi*.53f;
        subject.braced=true;
        game.p[0].holstered=1;
        body.swing={Grip::Fists};
    }
    auto &player=game.p[actor];
    player.holstered=0;
    auto &gear=player.gear;
    const int w=only.empty()?480:896,h=w*9/16;
    for(Item frame:frames) {
        const string name=items[frame].name;
        if(magazines && isShotgun(frame))continue;
        if(!only.empty()&&only!=name)continue;
        gear.active=isSidearm(frame)?Holster:Sling;
        auto &k=gear.arms[gear.active];
        k={frame};
        k.charge=k.capacity();
        subject.swing={player.grip()};
        Sheet sheet(3*w+6,3*h+6);
        auto take=[&](int index,float age,float reload,bool ads) {
            player.shotAge=age;
            k.charge=reload>0?0:k.capacity()-(age<1);
            player.reloadCount=reload>0?k.capacity():0;
            player.reloadSpan=reload>0?k.reloadSeconds():0;
            player.reload=player.reloadSpan*(1-reload);
            subject.laser=player.laserOn();
            r.handling={};
            r.casings={};
            Event cue{};
            cue.kind=reload>0 ? Sound::Mag : Sound::Pulse;
            cue.who=actor;
            cue.pos=subject.pos;
            cue.bearing=uint8_t(std::lround(subject.yaw*(128/pi)));
            cue.tone=frameIndex(frame)+(reload<=0 && frameIndex(frame)>=3);
            cue.hit=player.reloadCount;
            cue.mass=std::round(20*player.reloadSpan);
            game.events={cue};
            r.weaponEffects(game,0,0);
            game.events.clear();
            r.weaponEffects(game,reload>0?reload*player.reloadSpan:age,0);
            View v;
            v.time=7.05f;
            v.menu=false;
            v.ads=remote ? 1 : ads;
            v.quality=2;
            v.flare=remote ? 0 : std::max(0.f,1-age*8);
            v.yaw=body.yaw;
            v.pitch=remote ? -.244f : .025f;
            r.render(game,0,v,w,h);
            sheet.take(index%3*(w+3),index/3*(h+3),w,h);
        };
        if(magazines) {
            for(int j=0;j<3;++j) {
                if(hasCoil(frame))k.parts[coilSlot]=windings[j].part;
                take(j,2,0,!hasCoil(frame) && j==2);
            }
            k.parts[coilSlot]=None;
            k.parts[9]=QuickMag;
            take(3,2,.20f,false);
            take(4,2,.318f,false);
            take(5,2,.592f,false);
            k.parts[9]=isSidearm(frame)?HeelMag:frameAccepts(frame,WellMag)?WellMag:SpineMag;
            take(6,2,.20f,false);
            take(7,2,.318f,false);
            take(8,2,.592f,false);
            sheet.save(folder+"magazines-"+name);
            continue;
        }
        take(0,2,0,false);
        take(1,.037f,0,false);
        take(2,2,0,true);
        take(3,.318f,0,false);
        take(4,2,frame==Toll?.396f:frame==Breaker?.19f:.325f,false);
        take(5,2,frame==Toll?.48f:frame==Breaker?.476f:.583f,false);
        take(6,2,frame==Toll?.687f:frame==Breaker?.78f:.82f,false);
        k.parts={isSidearm(frame)?Pinpoint:frame==Keel?Horizon:Prism,
                 isSidearm(frame)||isShotgun(frame)?None:Flywheel,
                 isShotgun(frame)?Choke:Surge,Cascade,Laser,Walnut};
        if(!isSidearm(frame)) {
            k.parts[6]=Post;
            k.parts[7]=Strut;
            k.parts[8]=Lance;
        }
        take(7,2,0,false);
        take(8,2,0,true);
        sheet.save(folder+(remote?"witness-":"")+name);
    }
}
void metadata(std::ostream &out,const Game &g,const View &view,int pic) {
    const auto &a=g.a[0];
    const auto &p=g.p[0];
    const auto &bits=g.bits;
    const auto kick=shooterAngles(p,g.time);
    if(pic)out<<",\n";
    out<<"{\"frame\":"<<pic<<",\"t\":"<<pic*tick<<",\"tick\":"<<g.time
       <<",\"district\":"<<int(bits.district)<<",\"doors\":"<<bits.doors
       <<",\"liftTravel\":"<<int(bits.liftTravel)<<",\"rails\":["<<bits.rails[0]<<','
       <<bits.rails[1]<<','<<bits.rails[2]<<"],\"x\":"<<a.pos.x<<",\"z\":"<<a.pos.z
       <<",\"eye\":"<<a.eye(bits)<<",\"yaw\":"<<view.yaw+kick.x<<",\"pitch\":"<<view.pitch+kick.z
       <<",\"ads\":"<<view.ads<<",\"charge\":"<<p.energy()<<",\"reload\":"<<p.reload
       <<",\"phase\":"<<view.gait.phase<<",\"move\":"<<view.gait.move<<",\"run\":"<<view.gait.run
       <<",\"side\":"<<view.gait.side<<",\"impact\":"<<view.gait.impact<<",\"turn\":"<<view.gait.turn
       <<",\"cameraLift\":"<<view.gait.eye(view.ads)<<",\"speed\":"<<a.speed
       <<",\"events\":[";
    for(const auto &e:g.events) {
        if(&e!=&g.events.front())out<<',';
        out<<"{\"kind\":"<<int(e.kind)<<",\"who\":"<<int(e.who)<<",\"x\":"<<e.pos.x
           <<",\"z\":"<<e.pos.z<<",\"volume\":"<<e.volume<<",\"floor\":"<<int(e.floor)
           <<",\"mass\":"<<int(e.mass)<<",\"hit\":"<<int(e.hit)<<",\"tone\":"<<int(e.tone)
           <<",\"take\":"<<int(e.take)<<",\"timbre\":"<<int(e.timbre)<<",\"bearing\":"<<int(e.bearing)
           <<",\"swallowed\":"<<int(e.swallowed)
           <<",\"recording\":"<<e.recording<<'}';
    }
    out<<"],\"effects\":[";
    for(const auto &s:g.effects) {
        if(&s!=&g.effects.front())out<<',';
        out<<"{\"kind\":"<<int(s.kind)<<",\"owner\":"<<int(s.owner)<<",\"index\":"<<s.index
           <<",\"round\":"<<s.round<<",\"frame\":"<<s.frame<<",\"seed\":"<<s.seed
           <<",\"x\":"<<s.from.x<<",\"z\":"<<s.from.z<<",\"y\":"<<s.y
           <<",\"tx\":"<<s.to.x<<",\"tz\":"<<s.to.z<<",\"h\":"<<s.h
           <<",\"nx\":"<<s.normal.x<<",\"nz\":"<<s.normal.z<<",\"ny\":"<<s.ny
           <<",\"strength\":"<<int(s.strength)<<",\"lift\":"<<s.lift<<'}';
    }
    out<<"]}";
}

void record(Renderer *r,const string &folder,const string &only,bool video,
            deviceReel::Study study=deviceReel::Handling) {
    using namespace deviceReel;
    for(Item frame:frames) {
        string name=items[frame].name;
        if(!only.empty() && name!=only)continue;
        if(study!=Handling)name+=study==Walking?"-walk":"-fixed";
        std::ofstream trace(folder+name+".json");
        trace.exceptions(std::ios::failbit|std::ios::badbit);
        trace<<std::setprecision(9)<<"{\"fps\":"<<fps<<",\"width\":"<<width<<",\"height\":"<<height
             <<",\"frame\":\""<<name<<"\",\"item\":"<<int(frame)<<",\"parts\":[";
        const auto take=direction(frame,study);
        for(int i=0;i<partCount;i++)trace<<(i?",":"")<<int(take.parts[i]);
        trace<<"],\"coil\":"<<int(take.parts[coilSlot])<<",\"frames\":[\n";
        std::ofstream raw;
        if(video) {
            raw.exceptions(std::ios::failbit|std::ios::badbit);
            raw.open(folder+name+".rgba",std::ios::binary);
        }
        if(r)r->fxTick=r->fxRound=-1;
        Sheet review(1446,816);
        vector<uint8_t> pixels(width*height*4);
        int cell=0;
        play(frame,[&](Game &g,const View &v,int n){
            metadata(trace,g,v,n);
            if(!r)return;
            r->updateEffects(g,tick,0);
            const int d=std::round(g.p[0].kit().reloadSeconds(frame==Breaker?5:2)*fps);
            const bool print=study!=Handling ?
                             n==4 || n==39 || n==64 || n==103 || n==116 || n==146 || n==189 || n==257 || n==316 :
                             n==6 || n==take.shots.front()+3 || n==take.shots.back()+4 ||
                             n==take.shots.front()+19 || n==take.reload+int((frame==Toll?.388f:.32f)*d) ||
                             n==take.reload+int(.59f*d) || n==take.reload+int(.815f*d) ||
                             n==take.shots[take.shots.size()-1]-6 || n==346;
            if(video) {
                r->render(g,0,v,width,height);
                glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
                if(glGetError())throw std::runtime_error("Video readback failed");
                raw.write(reinterpret_cast<const char *>(pixels.data()),pixels.size());
            }else if(print) {
                r->render(g,0,v,480,270);
                review.take((cell%3)*483,(cell/3)*273,480,270);
                ++cell;
            }
        },study);
        if(r && !video)review.save(folder+name+"-study");
        trace<<"]}\n";
        std::cout<<name<<" "<<pictures<<" frames\n"<<std::flush;
    }
}
} // namespace
int main(int argc,char **argv) {
    if(argc<3) {
        std::cerr<<"device-survey assets/ output-folder/ [--witness|--magazines|--study|--video|--cues|--stride|--stride-study] [frame name]\n";
        return 1;
    }
    try {
        const string mode=argc>3 ? argv[3] : "";
        const string frame=argc>4 ? argv[4] : "";
        if(mode=="--cues") {
            record(nullptr,argv[2],frame,false);
            return 0;
        }
        if(!SDL_Init(SDL_INIT_VIDEO))throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
#ifdef __APPLE__
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#else
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
#endif
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
        auto *window=SDL_CreateWindow("First-person study",dc::deviceReel::width,dc::deviceReel::height,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
        if(!window)throw std::runtime_error(SDL_GetError());
        auto context=SDL_GL_CreateContext(window);
        if(!context)throw std::runtime_error(SDL_GetError());
        auto renderer=std::make_unique<dc::Renderer>();
        auto game=std::make_unique<dc::Game>(1986);
        renderer->init(argv[1]);
        if(mode=="--stride") {
            const auto name=frame.empty()?"Lumen":frame;
            for(auto pass:{deviceReel::Anchored,deviceReel::Walking})
                record(renderer.get(),argv[2],name,true,pass);
        }else if(mode=="--stride-study")record(renderer.get(),argv[2],frame,false,deviceReel::Walking);
        else if(mode=="--video" || mode=="--study")record(renderer.get(),argv[2],frame,mode=="--video");
        else capture(*renderer,*game,argv[2],mode=="--witness" || mode=="--magazines" ? frame : mode,
                     mode=="--witness",mode=="--magazines");
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }catch(const std::exception &error){
        std::cerr<<error.what()<<"\n";
        return 2;
    }
}
