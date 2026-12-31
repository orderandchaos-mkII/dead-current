// Deterministic graphics probe. Never connects to a server or saves a character.
#include "app.hpp"
#include "runner.hpp"
#include "allocations.hpp"
#include "district-fog.hpp"
#include "frame-limit.hpp"
#include "crossing.hpp"
#ifdef DC_FRAME_SURVEY
#include "timings.hpp"
#endif
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <stdexcept>
using namespace dc;
using Clock=std::chrono::steady_clock;

// Validate the labels against this build. Adding a new bush can displace
// grass that a previous camera was set up to look through.
static bool matchesPlant(const DistrictInstances &props,WorldState bits,Vec target,float yaw,const std::string &kind) {
    const auto aim=front(yaw);
    for(const auto &species:props.plants) {
        if(species.material>155)continue;
        for(const auto &copy:species.copies) {
            const auto &at=copy.transform.at;
            const Vec p{at.x,at.z};
            const auto d=target-p;
            if(d.len()>3.f)continue;
            if(kind=="edge")return true;
            const float along=d.x*aim.x+d.z*aim.z;
            if(along<-.01f || along>1.5f || (d-aim*along).len()>.03f)continue;
            for(const auto *b:spatial(bits).get(p).brush) {
                if(dist(p,*b)>.002f || b->y>.5f)continue;
                if(b->thicket()) {
                    if(kind=="thicket" && d.len()<.01f)return true;
                } else if(kind==(species.material==155?"grass":"shrub"))return true;
            }
        }
    }
    return false;
}

int main(int argc,char **argv) try {
    const bool coverage=argc>1 && string(argv[argc-1])=="--coverage";
    if(coverage)--argc;
    const bool native=argc>1 && string(argv[argc-1])=="--no-supersampling";
    if(native)--argc;
    if(argc!=9 && argc!=10)throw std::runtime_error("survey assets/ area width quality ticks stride output.rgba|- mode [height] [--no-supersampling] [--coverage]");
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
        const string mode=argv[8];
        const bool crossing=mode=="crossing";
        const bool full=steps<0 || crossing;
        if(full && stride!=1)throw std::runtime_error("Use stride 1 for a complete replay");
        int cap=0;
        if(const char *value=std::getenv("DC_SURVEY_CAP")) {
#ifdef DC_FRAME_SURVEY
            (void)value;
            throw std::runtime_error("Use visibility-survey for paced runs");
#else
            cap=std::stoi(value);
            if(cap<1 || cap>1000 || steps>=0 || crossing || string(argv[7])!="-")
                throw std::runtime_error("Use a positive cap with a full replay and no capture");
#endif
        }
        auto app=full?std::make_unique<App>(seeds[area],argv[1]):nullptr;
        auto game=full?nullptr:std::make_unique<Game>(seeds[area]);
        Game &g=full?app->game:*game;
        const bool vegetation=mode=="plants" || mode=="concealment";
        if(coverage && (full || vegetation || string(argv[7])=="-"))
            throw std::runtime_error("Coverage needs a camera pass and a capture path");
        if(full && vegetation)throw std::runtime_error("Expected a nonnegative duration for a plant survey");
        fieldnotes::Runner path(g,area,vegetation||crossing?0:kits[area]);
        path.begin();
        auto renderer=full?nullptr:std::make_unique<Renderer>();
        auto &r=full?app->scene:*renderer;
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
        else if(mode!="default" && mode!="resident" && mode!="complete" && !vegetation && !crossing)
            throw std::runtime_error("Unknown visibility mode");
        if(mode=="reference" || mode=="resident")r.geometrySlots=0;
        if(mode=="reference")r.groupProps=false;
#ifdef DC_FRAME_SURVEY
        survey::Timings timings(w,h);
        timings.weather(g);
#endif
        r.init(argv[1]);
        // Compare against the complete discard-capable program without
        // changing the camera, draw order or visibility configuration.
        if(mode=="complete")r.solid.id=0;
        View still;
        auto &v=full?app->v:still;
        v.menu=false;
        v.quality=quality;
        v.supersampling=!native;
        v.cleanPlate=steps==0 && !crossing;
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
        vector<uint32_t> depths;
        std::cout<<"frame,view,ms,draws,triangles,x,z,yaw,pitch,panels,hidden,portals,rooms,misses,prefetch,evictions,geometryBytes";
        if(coverage)std::cout<<",sceneWidth,sceneHeight";
        std::cout<<'\n';
        int frame=0;
        Uint64 frameStart=0;
        auto shot=[&](const char *kind,Clock::time_point start=Clock::now()){
#ifdef DC_FRAME_SURVEY
            timings.begin(frame,start);
#endif
            r.render(g,0,v,w,h);
#ifdef DC_FRAME_SURVEY
            timings.screen(r);
#endif
            if(full)app->draw();
#ifdef DC_FRAME_SURVEY
            timings.submitted();
#endif
            glFinish();
#ifdef DC_FRAME_SURVEY
            timings.completed();
#endif
            if(full) {
                array<float,2*Mixer::hz/60> sound;
                app->audio.mixer.mix(sound.data(),Mixer::hz/60);
            }
            if(cap && frame) {
                if(!SDL_GL_SwapWindow(window))throw std::runtime_error(SDL_GetError());
                waitForFrame(frameStart,cap,true);
            }
            const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
#ifdef DC_FRAME_SURVEY
            timings.write(kind,ms,path.shots);
#endif
            if(coverage) {
                // Test every internal sample, including supersampled ones.
                // The alpha channel stores ink, water and smoke information.
                const size_t n=size_t(r.width)*r.height;
                depths.resize(n);
                pixels.resize(4*n);
                glBindFramebuffer(GL_READ_FRAMEBUFFER,r.fbo);
                glReadPixels(0,0,r.width,r.height,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,depths.data());
                glReadPixels(0,0,r.width,r.height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
                glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
                for(size_t i=0;i<n;++i)pixels[i]=pixels[4*i+3];
                file.write(reinterpret_cast<const char*>(depths.data()),4*n);
                file.write(reinterpret_cast<const char*>(pixels.data()),n);
            } else if(file.is_open()) {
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
                     <<p.capacity()*16+r.props.vertexCount*sizeof(DistrictInstances::Vertex);
            if(coverage)std::cout<<','<<r.width<<','<<r.height;
            std::cout<<'\n';
        };
        v.yaw=me.yaw;
        shot("load");
        if(crossing) {
            survey::crossing(*app,area,shot);
        } else if(vegetation) {
            if(r.props.plants.empty())throw std::runtime_error("Expected a planted district");
            // Offline render fixture only. Use the real raider pose and
            // weapon. Never expose a plant toggle in a playable client.
            for(int i=1;i<actors;++i)g.a[i].hp=0;
            auto &other=g.a[1];
            other=me;
            v.cleanPlate=true;
            g.night=false;
            g.time=500;
            for(unsigned seed=0;seed<1000;seed++) {
                g.bits.weatherSeed=seed;
                if(storm::cell(g.bits,g.time).sky==storm::Sky::Clear && fog::forecast(g.bits,g.time).ground==0)break;
            }
            decltype(r.props.plants) spare;
            bool planted=true;
            auto showPlants=[&](bool enabled) {
                if(planted!=enabled) {
                    r.props.plants.swap(spare);
                    r.shadows.district=-1;
                    planted=enabled;
                }
            };
            float yaw,pitch,zoom;
            int pose;
            std::string sample;
            int index=0;
            while(std::cin>>me.pos.x>>me.pos.z>>me.deck>>yaw>>pitch>>zoom>>other.pos.x>>other.pos.z>>pose>>sample) {
                v.yaw=me.yaw=yaw; v.pitch=pitch;
                v.ads=zoom>1?1.f:0.f;
                v.zoom=zoom;other.yaw=yaw+pi;
                other.pose=std::max(0,pose);
                other.hp=pose<0?0:me.hp;
                v.time=g.time*tick;
                if(mode=="plants") {
                    if(sample!="0" && sample!="1")throw std::runtime_error("Expected plant switch");
                    const bool enabled=sample=="1";
                    showPlants(enabled);
                    // Walk a short lateral arc when sampling cost, but let
                    // callers submit a single precisely framed still, too.
                    for(int f=0;f<std::max(1,steps);++f) {
                        v.yaw=yaw+.23f*std::sin(f*.031f);
                        g.time=500+f;v.time=g.time*tick;
                        shot(enabled?"planted":"control");
                    }
                } else {
                    // Count pixels won by the raider in the actual 24-bit
                    // depth attachment. Tone mapping, fog and contact shadows
                    // cannot turn a failed depth test into a visible hit.
                    if(pose<0)throw std::runtime_error("Expected a target pose");
                    if(!matchesPlant(r.props,g.bits,other.pos,yaw,sample))
                        throw std::runtime_error("Missing "+sample+" at target "+std::to_string(index));
                    auto depth=[&](bool target) {
                        other.hp=target?me.hp:0;
                        shot(target?"target":"empty");
                        std::vector<GLuint> values(size_t(r.width)*r.height);
                        glBindFramebuffer(GL_READ_FRAMEBUFFER,r.fbo);
                        glReadPixels(0,0,r.width,r.height,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,values.data());
                        glBindFramebuffer(GL_READ_FRAMEBUFFER,0);
                        if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("Could not read scene depth");
                        return values;
                    };
                    std::cerr<<"probe,"<<index<<','<<r.width<<','<<r.height;
                    for(bool on:{false,true}) {
                        showPlants(on);
                        auto a=depth(false),b=depth(true);
                        size_t visible=0;
                        for(size_t i=0;i<a.size();++i)visible+=b[i]<a[i];
                        std::cerr<<','<<visible;
                    }
                    // Put a guard behind the same eyes *after* the depth
                    // reads. Keep the range / fog cutoff separate from a
                    // broken sightline through the brush.
                    auto &guard=g.a[clients];
                    const auto saved=guard;
                    guard=me;
                    guard.faction=1;
                    const Ray ray{guard.view(),other.view(),guard.eye(g.bits),other.eye(g.bits)};
                    const float air=fog::sight(g.bits,g.time,ray.a,ray.b,guard.eye(g.bits),other.eye(g.bits));
                    const bool open=air>0 && ray.loss(g.bits)==0;
                    std::cerr<<','<<open<<','<<g.sight(clients,1)<<'\n';
                    guard=saved;
                }
                ++index;
            }
            if(!index || !std::cin.eof())throw std::runtime_error("Missing plant camera");
        } else if(full) {
            if(const char *file=std::getenv("DC_VISIBILITY_ALLOCATIONS")) {
                app->show(RaidMap);app->draw();
                app->show(Raid);app->draw();
                survey::allocations(*app,file);
                if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("Cannot survey graphics allocations");
            }
            for(int i=0;!path.done && i>steps;i--) {
                if(cap)frameStart=SDL_GetTicksNS();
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
            // Most raid cameras never see painted plot geometry. Turn
            // towards two real road markings and back to the open street
            // to exercise the shader switch in both directions.
            const auto spawn=me.pos;
            const auto heading=me.yaw;
            if(area==mapSize::highcross) {
                look("paint",{-142.54f,-328.49f},0,-.63f);
                look("paint",{-157.54f,140.53f},0,-.63f);
            } else {
                look("paint",{-161.4f,-238},0,-.63f);
                look("paint",{239.81f,110.72f},0,-.63f);
            }
            look("return",spawn,heading);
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
            // The Echo pulse draws a dithered silhouette through a closed
            // gate. Use the real movement and obstruction tests.
            v.cleanPlate=false;
            for(int i=1;i<actors;++i)g.a[i].hp=0;
            auto &other=g.a[1];
            other=me;
            other.faction=1;
            other.speed=2;
            for(const auto &t:layout.thresholds)if(t.gate>=0 && t.gate<WorldState::gates) {
                g.bits.doors&=~(1u<<t.gate);
                g.bits.position(t.gate,0);
                const float yaw=fieldnotes::angle(t.out*-1.f);
                const Vec at=t.at+t.out*3;
                other.pos=t.at-t.out*2;
                g.p[0].diet.start({Benefit::Echo,8});
                r.echoImage.tick=-1;
                look("echo",at,yaw);
                if(r.echoImage.mesh.empty())continue;
                g.p[0].diet={};
                look("quiet",at,yaw);
                break;
            }
            if(g.p[0].diet.has(Benefit::Echo))throw std::runtime_error("No closed gate for Echo");
            if(area==mapSize::blackpine) {
                // Look up through several stands against a bright horizon.
                // Exercise both sides of the branches and the far silhouette
                // with wet weather and the actor pass out of the comparison.
                other.hp=0;
                v.cleanPlate=true;
                g.night=false;
                g.bits.weatherSeed=32;
                v.time=4.f;
                look("grove",{297,374},.44f,.33f);
                look("fence",{280,-329},.32f,.2f);
                look("tower",{239,355},.36f,.15f);
            }
        }
    }
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
} catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
