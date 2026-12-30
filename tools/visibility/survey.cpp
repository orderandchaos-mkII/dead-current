// Deterministic graphics probe. Never connects to a server or saves a character.
#include "app.hpp"
#include "runner.hpp"
#include "allocations.hpp"
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
using namespace dc;
using Clock=std::chrono::steady_clock;

int main(int argc,char **argv) try {
    if(argc!=9 && argc!=10)throw std::runtime_error("survey assets/ area width quality ticks stride output.rgba|- mode [height]");
    const int area=std::stoi(argv[2]),w=std::stoi(argv[3]),quality=std::stoi(argv[4]);
    if(w<64||w>4096||quality<View::Eco||quality>View::Cinematic)throw std::runtime_error("Invalid camera");
    const int h=argc==10?std::stoi(argv[9]):w*9/16,steps=std::stoi(argv[5]),stride=std::stoi(argv[6]);
    if(!mapSize::playable(area)||stride<=0||h<36||h>4096||w*2<3*h||w*5>12*h)throw std::runtime_error("Invalid camera");
    if(!SDL_Init(SDL_INIT_VIDEO))throw std::runtime_error(SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
#ifdef __APPLE__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
#endif
    auto window=SDL_CreateWindow("Dead Current / Visibility",w,h,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if(!window)throw std::runtime_error(SDL_GetError());
    auto context=SDL_GL_CreateContext(window);
    if(!context)throw std::runtime_error(SDL_GetError());
    SDL_GL_SetSwapInterval(0);
    std::cerr<<glGetString(GL_RENDERER)<<"\n";
    {
        constexpr int seeds[]={1889,2762,3199,772,5119},kits[]={1,1,3,2,1};
        const bool full=steps<0;
        if(full && stride!=1)throw std::runtime_error("Use stride 1 for a complete replay");
        auto app=full?std::make_unique<App>(seeds[area],argv[1]):nullptr;
        auto game=full?nullptr:std::make_unique<Game>(seeds[area]);
        Game &g=full?app->game:*game;
        fieldnotes::Runner path(g,area,kits[area]);
        path.begin();
        auto renderer=full?nullptr:std::make_unique<Renderer>();
        auto &r=full?app->scene:*renderer;
        const string mode=argv[8];
        if(mode=="reference" || mode=="unculled"){
            r.sight.portals=r.sight.hierarchical=false;
            r.shadows.poles.clip=false;
        }
        else if(mode=="hiz")r.sight.portals=false;
        else if(mode=="portals")r.sight.hierarchical=false;
        else if(mode=="coarse")r.rangeTriangles=1024;
        else if(mode=="fine")r.rangeTriangles=256;
        else if(mode=="always")r.sight.adaptive=false;
        else if(mode=="stress")r.geometrySlots=32;
        else if(mode!="default" && mode!="resident")throw std::runtime_error("Unknown visibility mode");
        if(mode=="reference" || mode=="resident")r.geometrySlots=0;
        if(mode=="reference")r.groupProps=false;
        r.init(argv[1]);
        View still;
        auto &v=full?app->v:still;
        v.menu=false;
        v.quality=quality;
        v.cleanPlate=steps==0;
        auto &me=g.a[0];
        if(full) {
            app->ui.init(argv[1]);
            app->ui.w=720.f*w/h;
            app->alive=true;
            app->show(Raid);
            app->lastArm=-1;
            app->mx=32;app->my=680;
        }
        std::ofstream file;
        if(string(argv[7])!="-") {
            file.open(argv[7],std::ios::binary);
            file.exceptions(std::ios::badbit|std::ios::failbit);
        }
        vector<uint8_t> pixels(w*h*4);
        std::cout<<"frame,view,ms,draws,triangles,x,z,yaw,pitch,panels,hidden,portals,rooms,misses,prefetch,evictions,geometryBytes\n";
        int frame=0;
        auto shot=[&](const char *kind,Clock::time_point start=Clock::now()){
            r.render(g,0,v,w,h);
            if(full)app->draw();
            glFinish();
            if(full) {
                array<float,2*Mixer::hz/60> sound;
                app->audio.mixer.mix(sound.data(),Mixer::hz/60);
            }
            const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            if(file.is_open()) {
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
                file.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
            }
            if(auto err=glGetError())throw std::runtime_error("GL error "+std::to_string(err));
            const auto &s=r.sight.stats;
            const auto &p=r.pages;
            std::cout<<frame++<<','<<kind<<','<<ms<<','<<r.draws<<','<<r.tris<<','
                     <<me.pos.x<<','<<me.pos.z<<','<<v.yaw<<','<<v.pitch<<','
                     <<s.panels<<','<<s.hidden<<','<<s.portals<<','<<s.rooms<<','
                     <<p.misses<<','<<p.prefetched<<','<<p.evictions<<','
                     <<p.capacity()*16+r.props.vertexCount*sizeof(DistrictInstances::Vertex)<<'\n';
        };
        v.yaw=me.yaw;
        shot("load");
        if(full) {
            if(const char *file=std::getenv("DC_VISIBILITY_ALLOCATIONS")) {
                app->show(RaidMap);app->draw();
                app->show(Raid);app->draw();
                survey::allocations(*app,file);
                if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("Cannot survey graphics allocations");
            }
            for(int i=0;!path.done && i>steps;i--) {
                const auto start=Clock::now();
                path.step();
                const auto in=g.input[0];
                auto gait=v.gait;
                v.yaw=in.yaw;v.pitch=in.pitch;
                app->fire=in.fire;app->ads=in.ads;
                app->debt=-tick;
                app->update(tick);
                if(app->alive){
                    app->controls=in;
                    gait.update(me,path.p,in,v.yaw,tick,g.held(0),me.floor(g.bits));
                    v.gait=gait;
                    if(path.p.opened>=0 && app->page==Raid)app->show(Pack);
                    if(path.p.opened<0 && app->page==Pack)app->show(Raid);
                }
                shot(app->page==Raid?"play":"menu",start);
            }
            std::cerr<<int(path.journey)<<" m, "<<path.stops<<(path.stops==1?" search, ":" searches, ")
                     <<path.shots<<(path.shots==1?" shot\n":" shots\n");
        } else if(steps) {
            for(int i=0;!path.done && i<steps;i++) {
                path.step();
                if(i%stride)continue;
                const auto &in=g.input[0];
                v.yaw=in.yaw;v.pitch=in.pitch;v.time=g.time*tick;
                shot("play");
            }
        } else {
            auto look=[&](const char *name,Vec at,float yaw,float pitch=0,float deck=0) {
                me.pos=at;v.yaw=me.yaw=yaw;v.pitch=pitch;me.deck=deck;
                shot(name);
            };
            const auto &layout=trial::layout(area);
            for(int i=0;i<12;i++)look("turn",me.pos,i*pi/6,(i%3-1)*.22f);
            for(const auto &s:layout.views)look("view",s.point,s.yaw,s.pitch,s.deck);
            for(size_t i=0;i<layout.cameras.size();i+=stride) {
                auto &c=layout.cameras[i];
                look("street",c.street,c.heading);
                look("inside",c.inside,c.facing);
            }
            for(size_t i=0;i<layout.stairs.size();i+=stride){
                auto &s=layout.stairs[i];
                look("upper",s.point(.5f,-1.5f),fieldnotes::angle(s.axis),-.42f,s.storey);
            }
            for(size_t i=0;i<layout.panes.size();i+=stride*3) {
                auto &p=layout.panes[i];
                look("glass",p.pos+p.normal*3.f,fieldnotes::angle(p.normal*-1.f),.07f);
            }
            for(const auto &t:layout.thresholds)if(t.gate>=0 && t.gate<WorldState::gates){
                g.bits.doors|=1u<<t.gate;
                for(int left:{31,15,0}) {
                    g.bits.position(t.gate,left);
                    look("gate",t.at+t.out*2.5f,fieldnotes::angle(t.out*-1.f));
                }
            }
        }
    }
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
} catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
