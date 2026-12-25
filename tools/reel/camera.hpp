#pragma once
#include <filesystem>
#include <iomanip>
#include <sstream>

#include "edit.hpp"

// A deterministic short film photographed in the native renderer. No changes
// to a running player's simulation, profile, settings or network connection.
namespace dc::showreel {
inline string number(int n) {
    std::ostringstream s;
    s<<std::setfill('0')<<std::setw(4)<<n;
    return s.str();
}
inline float ease(float t) {return t*t*(3-2*t);}
inline float pulse(float t,float start,float rate) {return t<start ? 0.f : std::exp(-rate*(t-start));}
inline void setup(App &app,Cut shot) {
    Game &g=app.game;
    g=Game(1986);
    g.cast=app.audio.mixer.cast;
    g.command(0,Command::dress(2,wear::Outfit::issue(2)));
    if(!g.selectDistrict(silt(shot)) || !g.command(0,{Action::Deploy}))
        throw std::runtime_error("Reel deployment failed");
    for(int j=1;j<actors;j++)g.a[j]={};
    g.round=100+shot;
    g.p[0].exits=0;
    g.beacons={};
    g.bolts={};
    g.haunt={};
    g.night=false;
    if(tide(shot)) {
        // Stage the breach once. The simulation chooses its target and
        // handles the entire attack, including the camera inside the mouth.
        g.haunt.breachAt=g.time;
        g.haunt.breach={58.7f,40.36f};
        g.a[0].pos=g.haunt.breach+Vec{0,6.8f};
        g.p[1].gear=g.p[0].gear;
    }
    g.events.clear();
    g.effects.clear();
    app.scene.encounterRound=-1;
    app.scene.lodgeTick=-1;
    app.scene.updateEffects(g,0,0);
}
inline void expose(App &app,Cut shot,int frame,int w,int h,bool photograph) {
    const int local=frame-edges[shot],frames=edges[shot+1]-edges[shot];
    const float t=local/float(fps),f=local/float(frames-1),u=.7f*f+.3f*ease(f);
    Game &g=app.game;
    const int id=tide(shot) && shot!=Inside ? 1 : 0;
    if(tide(shot)) {
        int age=shot==Breach ? 97 : shot==Lash ? 216 : shot==Leap ? 291 :
                shot==Captive ? 353 : 395;
        int target=age+int(std::lround(shot==Captive ? f*41 : shot==Inside ? f*51 : t*60));
        while(g.time<target) {
            g.step();
            app.scene.updateEffects(g,tick,id);
            g.events.clear();
            g.effects.clear();
        }
        if(shot>=Captive && !g.haunt.holds(0))
            throw std::runtime_error("Undertide missed the grab");
    } else if(shot!=Fall)g.time=1310+int(std::lround(t*60));
    auto &cam=g.a[id];
    auto &p=g.p[0];
    Actor original=cam;
    View v{};
    v.quality=3;
    v.menu=false;
    v.ink=1;
    v.time=tide(shot) ? 18+g.time*tick : 21.83f+t;
    v.optic=true;
    v.ads=1;
    auto point=[&](Vec at,float y,float yaw,float pitch,float zoom) {
        cam.pos=at;
        cam.pose=0;
        cam.jump=y-1.62f;
        cam.yaw=v.yaw=yaw;
        cam.pitch=v.pitch=pitch;
        v.zoom=zoom;
    };
    auto look=[&](Vec at,float y,Vec target,float aim,float zoom) {
        Vec d=target-at;
        point(at,y,std::atan2(d.x,-d.z),
              std::atan2(aim+elevation(target,g.bits)-elevation(at,g.bits)-y,d.len()),zoom);
    };
    auto actor=[&](int j,Vec at,float yaw,int faction,int look,float speed=0.f)->Actor&{
        auto &a=g.a[j];
        a={}; a.pos=at; a.hp=100; a.faction=uint8_t(faction); a.look=uint8_t(look);
        a.yaw=yaw; a.speed=speed;
        a.rhythm=uint8_t(j);
        a.stride=uint8_t(int(t*speed*64/a.strideLength())%64);
        return a;
    };
    auto walk=[&](float freq,float amount){
        float phase=freq*t;
        v.gait.phase=phase;
        v.pitch+=amount*std::sin(2*phase+.5f);
        v.yaw+=amount*1.62f*std::sin(phase);
        cam.jump+=amount*1.17f*std::cos(phase*2);
    };
    switch(shot) {
    case Receiver: // The screen on the other side of the room sees us.
        look({-55.19f-.54f*u,-37.61f-.67f*u},1.62f,{-55.94f,-38.78f},1.47f,1.36f+.15f*u);
        break;
    case Relay: {
        Vec at={5.8f-4.9f*u,77.5f-3.4f*u};
        look(at,.74f+.39f*u,{2.4f,55},4.5f+.61f*u,1.12f+.12f*u);
        actor(firstScav,{4.3f-3.84f*f,71.4f-2.3f*f},-1.01f,scavFaction,0x16,1.8f);
        v.flash=.56f*pulse(t,1.84f,5.9f);
        break;
    }
    case Forecourt:
        look({7.21f+4.4f*u,-18.16f-.73f*u},.68f+.4f*u,
             {15.3f+.9f*u,-28.14f},1.91f,.99f+.08f*u);
        break;
    case Search: {
        // Match the raincoat and pack from the Relay approach.
        look({1.52f-1.62f*u,69.11f-.44f*u},.56f+.47f*u,
             {-.32f-.10f*u,66.67f},.69f+.12f*u,1.82f+.14f*u);
        actor(7,{-.62f,66.5f},2.12f,scavFaction,0x16|scavSearch).pose=1;
        g.loot[28].pos={.03f,66.93f};
        g.loot[28].searched=local>=7;
        break;
    }
    case Street:
        v.quality=4; v.ads=0;
        point({.57f-2.31f*u,40.40f-2.63f*u},1.57f,-.98f+.41f*u,-.06f+.12f*u,1);
        walk(6.22f,.013f);
        break;
    case Watch:
    case Fall: {
        // Match the listening patrol across the cut. Advance impact events
        // on the game clock, even on preview runs that skip movie frames.
        const Vec spot{-46.05f,-2.52f};
        auto &watch=g.a[clients];
        auto &other=g.a[clients+1];
        auto move=[&](int step) {
            float time=step*tick;
            float spin=Haunting::curve((time+.73f)/.74f);
            auto &guard=actor(clients,spot+Vec{.21f,-.8f}*time,
                              .88f-.91f*spin,1,19|listeningWalk,.83f);
            guard.stride=uint8_t(int(256+time*.83f*64/guard.strideLength())%64);
            guard.rememberMotion(guard.pos-Vec{.21f,-.8f}*tick,0);
            guard.glance=int8_t(54*std::sin(time*3));
        };
        const int step=int(std::lround((frame-edges[Fall])*60.f/fps));
        actor(clients+1,spot+Vec{1.36f-step*.0023f,1.92f-step*.011f},
              -.52f-.25f*std::sin(step*.037f),1,34|listeningWalk,.68f);
        other.stride=uint8_t(int(256+step*tick*.68f*64/other.strideLength())%64);
        if(shot==Watch) {
            move(step);
            look({-43.55f-.95f*u,-7.32f+.83f*u},.71f+.29f*u,
                 watch.pos*.81f+other.pos*.19f,1.04f,1.62f+.34f*u);
        } else {
            constexpr int first=(knock-edges[Fall])*60/fps, hit=(collapse-edges[Fall])*60/fps;
            while(g.time<=1310+step) {
                int age=g.time-1310;
                if(age<=hit)move(age);
                if(age==first || age==hit) {
                    g.a[clients+2].pos=spot+Vec{2.14f,-4.6f};
                    const int body=int(g.loot.size());
                    if(age==hit)g.loot.push_back({watch.pos,1,{},remains(watch)});
                    const auto at=bodyPoint(watch,age==hit?Zone::Chest:Zone::LeftArm);
                    const auto y=elevation(watch.pos,g.bits);
                    const Ray path{g.a[clients+2].pos,at.pos,y+1.57f,y+at.y};
                    const auto impact=g.sweep(clients+2,path,Kit{Lumen}.pulse(),g.bits,clients);
                    if(impact.target!=clients || !impact.impulse.active())
                        throw std::runtime_error("Watch cut misses the moving actor");
                    g.effect(impact.trail);
                    g.spill(clients,clients+2,watch,impact.zone,body,age==hit,impact.impulse);
                    if(age==hit)watch.hp=0;
                }
                app.scene.updateEffects(g,tick,0);
                g.effects.clear();
                ++g.time;
            }
            const float down=Haunting::curve((frame-collapse)/23.f);
            look(spot+Vec{1.44f-1.5f*u,-3.18f+.79f*u},1.18f+1.28f*down,
                 spot+Vec{-.19f*down,-.4f+.6f*down},1.09f-.74f*down,1.7f-.45f*down);
            v.flash=.27f*pulse(t,(knock-edges[Fall])/float(fps),21)+
                    .43f*pulse(t,(collapse-edges[Fall])/float(fps),18);
        }
        break;
    }
    case Rush: {
        const float distance=8.9f-7.85f*(.47f*f+.53f*f*f);
        point({-4.12f+.44f*u,72.18f+1.49f*u},1.35f+.16f*u,.035f*(1-u),.034f-.033f*u,1.27f-.17f*f);
        auto &rasp=actor(7,{-3.44f-.27f*u,cam.pos.z-distance},pi,2,1|quarrySeen,5.7f);
        rasp.stride=uint8_t(int((8.9f-distance)*64/gaitTable[Rasp].stride)%64);
        if(local>18) {
            float spring=(local-18)/11.f;
            rasp.animate(Gesture::Strike,.73f*spring);
            rasp.jump=.13f*std::sin(spring*pi);
            walk(6.5f,.012f*ease(spring));
        }
        break;
    }
    case Chapel:
        look({3.13f-3.84f*u,74.65f-3.15f*u},.78f+.65f*u,{-2.65f,50.59f},5.7f+.83f*u,
             1.28f-.12f*u);
        v.flash=.43f*pulse(t,1.34f,5.1f);
        break;
    case Choir: {
        Vec pos=Haunting::choir(world(g.bits).rooms[0]);
        look(pos+Vec{-.65f+.96f*u,6.43f-1.86f*u},1.55f+.59f*u,pos,2.76f+1.07f*u,1.26f+1.28f*u);
        g.haunt.choirAt=1310-40;
        break;
    }
    case Arc: {
        v.quality=4; v.ads=0;
        point({-1.7f+2.21f*u,7.55f-1.63f*u},1.58f,.19f-.26f*u,-.058f+.04f*u,1);
        walk(6.2f,.012f);
        const int fire=1310+int(std::lround((release-edges[Arc])*60.f/fps));
        auto &beast=actor(7,{0,0},pi+.125f-.17f*u,2,0x20|quarrySeen);
        if(g.time<fire) {
            g.bots[7].release=fire;
            beast.look|=4;
            beast.animate(Gesture::Coil,local/31.f);
        } else {
            beast.animate(Gesture::Strike,(local-31)/14.f);
            g.bots[7].release=0;
            g.bolts[0]={{0,0},{-.76f,7.26f},1.48f,1.39f,fire,fire+32,0,7,Halo};
        }
        auto &device=p.gear.arms[p.gear.active];
        device.charge=device.capacity();
        for(int on:{10,15,20}) {
            if(local>=on && device.charge)--device.charge;
            int age=local-on;
            if(age<0 || age>4)continue;
            const float kick=std::exp(-float(age)*.85f);
            v.flare=std::max(v.flare,kick);
            v.pitch+=.026f*kick;
            if(!age) {
                g.trace(0,{cam.pos,beast.pos,1.51f,1.31f},true,g.bits);
                g.spill(7,0,beast,on==15?Zone::Chest:Zone::RightArm,int(g.loot.size()),false);
            }
        }
        break;
    }
    case Breach: {
        const auto base=g.haunt.breach;
        look(base+Vec{7.83f-1.51f*u,8.17f+.22f*u},3.51f-1.94f*u,
             base+Vec{0,2.28f-1.12f*u},.89f+1.19f*ease(f),1.68f+.19f*u);
        break;
    }
    case Lash: {
        const auto base=g.haunt.breach;
        look(base+Vec{-.97f+1.74f*u,6.27f-1.21f*u},1.38f+.25f*u,
             base,2.22f+.33f*u,1.27f+.26f*u);
        break;
    }
    case Leap: {
        const float follow=Haunting::curve((g.time-289)/66.f);
        const auto base=g.haunt.shell(g.time);
        look(g.haunt.breach+Vec{7.96f-.91f*follow,7.27f+2.47f*follow},
             2.35f-1.34f*follow,base+Vec{0,2.01f-1.42f*follow},
             2.03f+.76f*std::sin(pi*f),1.52f-.33f*follow);
        break;
    }
    case Captive: {
        const auto base=g.haunt.shell(g.time);
        look(base+Vec{5.24f-2.1f*u,4.08f-.44f*u},1.14f+1.29f*u,
             base+Vec{0,1.7f},1.53f+.35f*u,1.33f+.28f*u);
        break;
    }
    case Inside:
        v.ads=0;v.pitch=.075f;
        break;
    case Title:
        point({-73.45f+.30f*u,43.26f-1.21f*u},3.63f+.23f*u,.354f,.110f+.004f*u,1.80f+.068f*u);
        break;
    default: throw std::runtime_error("Invalid shot");
    }
    if(!tide(shot) && shot!=Fall)app.scene.updateEffects(g,1.f/fps,id);
    if(photograph)app.scene.render(g,id,v,w,h);
    g.effects.clear();
    cam=original;
}
inline void capture(App &app,int argc,char **argv,int width) {
    if(argc<9)throw std::runtime_error("Use --reel width first last step folder [preview]");
    namespace fs=std::filesystem;
    int first=std::stoi(argv[5]),last=std::stoi(argv[6]),step=std::stoi(argv[7]);
    if(first<0 || last>720 || last<=first || step<1)throw std::runtime_error("Invalid frame range");
    const auto folder=fs::absolute(argv[8]);
    fs::create_directories(folder);
    const int height=width*9/20;
    const bool preview=argc>9;
    Sheet buffer(width,height);
    int previous=-1;
    for(int frame=edges[at(first)];frame<last;++frame) {
        const auto shot=at(frame);
        if(shot==Black)continue;
        const bool save=frame>=first && (frame==edges[shot] || frame==edges[shot+1]-1 || (frame-first)%step==0);
        if(shot!=previous) {
            if(!tide(shot) || previous<Breach)setup(app,shot);
            std::cout<<slate[shot]<<"  "<<frame<<std::endl;
            previous=shot;
        }
        expose(app,shot,frame,width,height,save);
        if(!save)continue;
        buffer.take(0,0,width,height);
        const auto base=(folder/number(frame)).string();
        if(preview)buffer.save(base);
        else {
            std::ofstream out(base+".rgba",std::ios::binary);
            if(!out.write(reinterpret_cast<const char*>(buffer.pixels.data()),buffer.pixels.size()))
                throw std::runtime_error("Cannot save film frame");
        }
    }
}
} // namespace dc::showreel
