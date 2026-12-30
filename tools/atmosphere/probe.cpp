// Offline, directed shots for comparing atmospheric treatments. The game
// simulation and networking never receive the lab's cosmetic field.
#include "render.hpp"
#include "district-fog.hpp"
#include "monitor.hpp"
#include "runner.hpp"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace dc;
using Clock=std::chrono::steady_clock;
struct Camera {
    string name;
    int area;
    Vec position;
    float yaw, pitch;
    bool crossing;
    float deck=0;
};

int main(int argc,char **argv) try {
    if (argc!=9 && argc!=10) throw std::runtime_error("probe assets/ shot layers width quality frames debris file.rgba|-|pipe [stereo.f32]");
    const Camera scenes[]={
        {"mill",4,{-218.38f,-247.7f},1.076f,-.282f,false},
        {"yard",4,{69.26f,-83.3f},1.76f,-.287f,false},
        {"bond",4,{-142.18f,87.9f},-1.95f,-.25f,false},
        {"haul",4,{-24.149f,324.844f},.344f,-.305f,false},
        {"forest",4,{-56.15f,389.15f},.475f,-.414f,false},
        {"clear",4,{-40.23f,356.21f},.501f,-.157f,false},
        {"fog",4,{-40.23f,356.21f},.501f,-.157f,false},
        {"patchy",4,{-40.23f,356.21f},.501f,-.157f,false},
        {"road",4,{-40.23f,356.21f},.501f,-.211f,true},
        {"witness",4,{-40.23f,356.21f},1.216f,-.158f,false},
        {"cover",3,{124.106f,-373.013f},-1.933f,-.13f,false},
        {"shop",4,{-89.82f,4.78f},3.142f,-.230f,false},
        {"dayrain",4,{-40.23f,356.21f},.52f,.115f,false},
        {"drysky",4,{-40.23f,356.21f},.52f,.115f,false},
        {"coverrain",4,{-85.5f,11.9f},0,.063f,false},
        {"sidearm",3,{137.92f,-293.72f},-10.7235f,.142f,false},
        {"lamp",3,{137.92f,-293.72f},-10.7235f,.142f,false},
        {"street",3,{137.92f,-293.72f},-10.7235f,-.125f,false},
        {"cross",3,{124.106f,-373.013f},-1.933f,-.13f,false},
        {"door",3,{-110.64f,-8.f},-1.571f,-.124f,false},
        {"awning",4,{-85.5f,21.25f},0,-.397f,false},
        {"grocer",3,{-79.36f,-332.f},-1.571f,-.415f,false},
        {"shutter",4,{80.5f,-136.92f},3.14159f,-.39f,false},
        {"panel",4,{80.5f,-135.67f},3.14159f,-.173f,false},
        {"store",3,{-123.52f,-8.f},1.571f,-.37f,false},
        {"inside",4,{-85.5f,19},0,-.17f,false},
        {"works",4,{-129.5f,-217.5f},0,-.154f,false},
        {"counter",3,{-81.5f,-332},-1.571f,-.18f,false},
        {"landing",3,{-169,-295.1f},3.142f,-.17f,false,4.f},
        {"upstairs",4,{-135.5f,-228.1f},3.142f,-.14f,false,3.7f},
        {"print",3,{-113.59f,-18.06f},.076f,-.595f,false},
        {"ticket",3,{-102.332f,.553f},-.12f,-.401f,false},
        {"paper",3,{-118.193f,.341f},.052f,-.563f,false},
        {"standing",3,{-118.193f,.341f},.052f,-1.125f,false},
        {"mulch",4,{-48.2441f,391.187f},-.12f,-.406f,false}
    };
    atmosphere::Scene capture;
    string shot=argv[2];
    capture.directed=true;
    if(shot.substr(0,6)=="still-"){
        shot=shot.substr(6);
        capture.calm=true;
    }
    capture.canShot=shot=="door";
    const auto place=std::find_if(std::begin(scenes),std::end(scenes),
                                 [&](const auto &c){return c.name==shot;});
    const int w=std::stoi(argv[4]),h=w*9/16,quality=std::stoi(argv[5]),frames=std::stoi(argv[6]);
    capture.layers=std::stoi(argv[3]);
    capture.count=std::stoi(argv[7]);
    if(place==std::end(scenes)||w<320||w>1920||w%16||frames<1||frames>3600||
       capture.count<0||capture.count>512||quality<View::Eco||quality>View::Cinematic||
       capture.layers<0||capture.layers>31)throw std::runtime_error("Invalid shot or budget");
    if(!SDL_Init(SDL_INIT_VIDEO))throw std::runtime_error(SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
#ifdef __APPLE__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
#endif
    auto window=SDL_CreateWindow("Dead Current / Atmosphere",w,h,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
    if(!window)throw std::runtime_error(SDL_GetError());
    auto context=SDL_GL_CreateContext(window);
    if(!context)throw std::runtime_error(SDL_GetError());
    SDL_GL_SetSwapInterval(0);
    std::cerr<<glGetString(GL_RENDERER)<<" / "<<place->name<<" / "<<capture.layers<<'\n';
    {
        auto game=std::make_unique<Game>(place->area==4?5119:772);
        auto &g=*game;
        fieldnotes::Runner route(g,place->area,place->area==4?1:2);
        route.begin();
        // Sample genuine opening fronts. Keep all three treatments of
        // this lane overcast at the same time of day.
        const bool fogShot=shot=="clear" || shot=="fog" || shot=="patchy";
        const bool cabin=shot=="inside" || shot=="counter" || shot=="works" || place->deck>0;
        const bool detail=shot=="paper" || shot=="ticket" || shot=="print" || shot=="mulch";
        if(cabin || detail || shot=="standing" || fogShot || shot=="forest" || shot=="yard" || shot=="mill" || shot=="bond" || shot=="shop"){
            const float ground=shot=="fog" || cabin?1.42f:shot=="patchy"?1.f:0.f;
            capture.calm|=fogShot;
            for(unsigned seed=0;;seed++){
                if(seed==4096)throw std::runtime_error("Weather fixture unavailable");
                g.bits.weatherSeed=seed;
                auto c=storm::cell(g.bits,1);
                if(c.sky==(cabin?storm::Sky::Rain:fogShot?storm::Sky::Overcast:storm::Sky::Clear)
                    && fog::forecast(c,1).ground==ground)break;
            }
        }
        const bool fixedDoor=shot=="panel";
        const int gate=shot=="shutter" || fixedDoor?0:shot=="store"?3:-1;
        const bool entrance=shot=="awning" || shot=="grocer" || gate>=0;
        if(entrance){
            g.bits.weatherSeed=shot=="awning"?246:shot=="grocer"?208:gate==0?24:135;
            if(gate>=0){g.bits.doors&=~(1<<gate);g.bits.position(gate,0);}
        }
        if(shot=="dayrain" || shot=="coverrain")g.bits.weatherSeed=24;
        // A naturally departing front. Local rainfall falls below 0.002
        // at tick 21258, ten seconds into this take. Keep the same visor.
        const int start=shot=="drysky"?21258-600:0;
        if(shot=="drysky")g.bits.weatherSeed=335;
        const auto opening=fog::forecast(g.bits,start+1);
        std::cerr<<"seed "<<g.bits.weatherSeed<<", sky "<<int(storm::cell(g.bits,start+1).sky)
                 <<", ground "<<opening.ground<<", dense "<<opening.dense<<'\n';
        auto engine=std::make_unique<Renderer>();
        auto &r=*engine;
        auto &fx=r.airFx;fx=capture;
        r.init(argv[1]);
        auto sound=argc==10?std::make_unique<lab::Monitor>(argv[1],argv[9]):nullptr;
        std::ofstream movie;
        const bool stream=string(argv[8])=="pipe";
        if(!stream && string(argv[8])!="-"){
            movie.open(argv[8],std::ios::binary);
            movie.exceptions(std::ios::failbit|std::ios::badbit);
        }
        vector<uint8_t> pixels(w*h*4);
        View v;
        v.menu=false;v.quality=quality;
        auto &me=g.a[0];
        auto &p=g.p[0];
        if(shot=="sidearm"){
            p.gear.active=Holster;
            auto &k=p.gear.arms[Holster];
            k={Kite};
            k.charge=k.capacity();
        }
        me.deck=place->deck ? place->deck-elevation(place->position,g.bits):0;
        if(detail)me.pose=2;
        for(int j=1;j<actors;j++)g.a[j].hp=0;
        auto &beast=g.a[clients];
        beast={};
        beast.faction=2;
        beast.look=0;
        me.swing={};
        me.swing.grip=p.grip();
        p.shotAge=3;
        const Vec dir=front(place->yaw),across{-dir.z,dir.x};
        if(!standingRoom(place->position,me.deck,g.bits) ||
           ((cabin || entrance) && (!sheltered(place->position,g.bits) || acoustic::roomAt(place->position,g.bits)<0)))
            throw std::runtime_error("Camera position isn't a walkable part of the selected location");
        std::cerr<<"free "<<standingRoom(place->position,me.deck,g.bits)<<", outside "
                 <<!sheltered(place->position,g.bits)<<", path "<<int(pathSurface(place->position,g.bits))
                 <<", floor "<<int(ground(place->position,g.bits))<<'\n';
        if(!stream)std::cout<<"frame,ms,shot,smoke,wakes,contacts,draws,triangles,mix_ms,blocked,settled,moving,organic,dust,loose,visible,wet,covered,rain\n";
        int rounds=0,intersections=0,peakMoving=0,peakDust=0;
        const bool fireTest=cabin || shot=="road" || shot=="street" || shot=="sidearm" ||
                            shot=="cover" || shot=="witness" || shot=="cross";
        const bool hidden=place->name=="cover";
        const int owner=place->name=="witness" || hidden?1:0;
        if(owner){
            g.p[owner]=p;
            auto &peer=g.a[owner];
            peer=me;
            namespace w=wear;
            auto style=w::Outfit::issue(4);
            style.set(w::Jacket,w::Courier,w::Oxide);
            peer.dress(4,style,p.gear.worn);
            peer.pos=place->position+dir*2.84f-across*.61f;
            peer.yaw=place->yaw+1.215f;
            peer.pitch=-.055f;
            peer.laser=false;
            const auto &kit=g.p[owner].kit();
            peer.weapon={kit.frame,kit.parts,true};
            if(hidden){
                // Choose a legal mark behind an opaque corner. Check the
                // whole muzzle area, including the moving recoil joint.
                me.pos=place->position;
                bool found=false;
                for(int z=4;z<=24 && !found;z++)for(int x=0;x<24 && !found;x++){
                    peer.pos=me.pos+(dir*float(z)-across*float(x))*.5f;
                    if(!nav::fits(peer.pos,g.bits,nav::body(peer)))continue;
                    found=true;
                    for(int j=0;j<9;j++) {
                        Vec q=peer.pos+Vec{float(j%3-1),float(j/3-1)};
                        if(!Ray{me.pos,q,me.eye(g.bits),peer.eye(g.bits)}.loss(g.bits))
                            found=false;
                    }
                }
                if(!found)throw std::runtime_error("Missing occlusion fixture");
            }
            if(!nav::fits(peer.pos,g.bits,nav::body(peer)))
                throw std::runtime_error("Witness test has an obstructed shooter");
        }
        auto &shooter=g.p[owner];
        for(int i=0;i<frames;i++) {
            const float t=i*tick;
            fx.seconds=t;
            g.time=start+i+1;
            if(gate>=0){
                // A real 31 tick sweep in both directions, using the
                // same moving leaves as visibility and collision.
                if(i==57 || i==(fixedDoor?134:287))g.bits.reverse(gate);
                else if(g.bits.remaining(gate))g.bits.position(gate,g.bits.remaining(gate)-1);
            }
            g.events.clear();g.effects.clear();
            me.pos=place->position+dir*(place->crossing||place->name=="street"?1.25f*std::min(t/7,1.f):0.f);
            if(shot=="coverrain"){
                me.pos.z+=5.8f*storm::ease(4.6f,7.6f,t);
                if(!standingRoom(me.pos,me.deck,g.bits))throw std::runtime_error("Blocked walk under awning");
            }
            me.yaw=v.yaw=place->yaw+.048f*std::sin(.95f*t-.7f);
            me.pitch=v.pitch=place->pitch+.021f*std::sin(.94f*t);
            if(fixedDoor){me.yaw=v.yaw=place->yaw;me.pitch=v.pitch=place->pitch;}
            v.time=t;
            const float run=4.9f*t-14.0f;
            beast.pos=place->position+dir*4.75f+across*run;
            beast.hp=place->crossing && run>-12.f && run<7.25f?84.f:0.f;
            beast.yaw=place->yaw+pi*.5f;
            beast.speed=4.9f;
            const float cycle=4.9f*t/gaitTable[hollow(beast)].stride;
            beast.stride=uint8_t(int(64.f*cycle)&63);
            g.input[owner].yaw=g.a[owner].yaw;
            g.input[owner].pitch=g.a[owner].pitch;
            shooter.shotAge+=tick;
            shooter.cd=std::max(0.f,shooter.cd-tick);
            // Leave enough time to see the trail after a single shot before
            // putting a burst down the same lane. Use the game's real cadence.
            bool fire=fireTest && (i==77 || (i>=247 && i<302 && shooter.cd<=0));
            int ammo=shooter.energy();
            if(fire)g.pulse(owner);
            bool reported=shooter.energy()<ammo;
            rounds+=reported;
            r.updateEffects(g,tick,0);
            const auto start=Clock::now();
            r.render(g,0,v,w,h);
            glFinish();
            peakMoving=std::max(peakMoving,fx.moving);
            peakDust=std::max(peakDust,fx.dust);
            const double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            auto audioStart=Clock::now();
            if(sound)sound->mix(g,beast,fx);
            const double mix=std::chrono::duration<double,std::milli>(Clock::now()-audioStart).count();
            bool collision=beast.hp>0 && !nav::fits(beast.pos,g.bits,nav::body(beast));
            intersections+=collision;
            if(stream || movie.is_open()){
                glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
                auto &out=stream?std::cout:movie;
                out.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
                if(!out)throw std::runtime_error("Video write failed");
            }
            if(auto err=glGetError())throw std::runtime_error("GL error "+std::to_string(err));
            if(!stream)std::cout<<i<<','<<std::fixed<<std::setprecision(5)<<ms<<','<<reported<<','
                     <<fx.emitted<<','<<fx.wakes<<','<<fx.contacts<<','
                     <<r.draws<<','<<r.tris<<','<<mix<<','<<collision<<','<<fx.settled<<','
                     <<fx.moving<<','<<fx.organic<<','<<fx.dust<<','
                     <<fx.loose<<','<<fx.visible<<','<<fx.wet<<','<<sheltered(me.pos,g.bits)<<','
                     <<storm::sample(g.bits,g.time,me.pos).rain<<'\n';
        }
        std::cerr<<fx.settled<<" settled, "<<fx.organic<<" organic, "
                 <<fx.visible<<" in front, peaks "<<peakMoving<<" moving, "<<peakDust<<" dust\n";
        std::cerr<<rounds<<" reports, "<<fx.emitted<<" plumes, "<<fx.wakes
                 <<" disturbance stamps, "<<fx.contacts<<" can contacts, "
                 <<intersections<<" blocked ticks\n";
        if(intersections)throw std::runtime_error("Hollow crossing obstructed");
        if(fireTest && frames>=307 && rounds<3)throw std::runtime_error("Missing burst");
        if((fx.layers&atmosphere::Smoke) && (hidden?0:rounds)!=fx.emitted)
            throw std::runtime_error("Missing smoke or duplicate emission");
        fx.dispose();
    }
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
} catch (const std::exception &e) {std::cerr<<e.what()<<'\n';return 1;}
