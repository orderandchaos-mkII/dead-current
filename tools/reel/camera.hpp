#pragma once
#include <filesystem>
#include <iomanip>
#include <sstream>

// A deterministic short film photographed in the native renderer. No changes
// to a running player's simulation, profile, settings or network connection.
namespace dc::showreel {
constexpr int fps=24;
constexpr int edges[]={0,60,120,165,210,240,300,345,390,435,480,525,555,585,615,630,720};
constexpr const char* slate[]={"receiver","relay","forecourt","search","signal","watch",
    "street","chapel","hymn","choir","halo","undertide","escape","rasp","cut","title"};
inline string number(int n) {
    std::ostringstream s;
    s<<std::setfill('0')<<std::setw(4)<<n;
    return s.str();
}
inline float ease(float t) {return t*t*(3-2*t);}
inline float pulse(float t,float start,float rate) {return t<start ? 0.f : std::exp(-rate*(t-start));}
inline void setup(App &app,int shot) {
    Game &g=app.game;
    g=Game(shot==5 ? 988 : 1986);
    const bool silt=shot==0 || shot==7 || shot==8 || shot==9 || shot==12;
    if(!g.selectDistrict(silt) || !g.command(0,{Action::Deploy}))
        throw std::runtime_error("Reel deployment failed");
    // The warehouse is an uninterrupted, seeded simulation. The other
    // scenes are art-directed takes using the same poses and world effects.
    if(shot!=5) {
        for(int j=1;j<actors;j++)g.a[j]={};
        g.round=100+shot;
        g.p[0].exits=0;
        g.beacons={};
        g.bolts={};
        g.haunt={};
    }
    g.events.clear();
    g.effects.clear();
    app.scene.encounterRound=-1;
    app.scene.lodgeTick=-1;
    app.scene.updateEffects(g,0,0);
}
inline void expose(App &app,int shot,int frame,int w,int h) {
    const int local=frame-edges[shot],frames=edges[shot+1]-edges[shot];
    const float t=local/float(fps),f=local/float(frames-1),u=.7f*f+.3f*ease(f);
    Game &g=app.game;
    auto &cam=g.a[0];
    auto &p=g.p[0];
    Actor original=cam;
    View v{};
    v.quality=3;
    v.menu=false;
    v.ink=1;
    v.time=21.83f+t;
    v.optic=true;
    v.ads=1;
    if(shot!=5)g.time=1310+int(std::lround(t*60));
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
        return a;
    };
    auto walk=[&](float freq,float amount){
        float phase=freq*t;
        v.bob=phase;
        v.pitch+=amount*std::sin(2*phase+.5f);
        v.yaw+=amount*1.62f*std::sin(phase);
        cam.jump+=amount*1.17f*std::cos(phase*2);
    };
    switch(shot) {
    case 0: // The screen on the other side of the room sees us.
        look({-55.19f-.54f*u,-37.61f-.67f*u},1.62f,{-55.94f,-38.78f},1.47f,1.36f+.15f*u);
        break;
    case 1: {
        Vec at={5.8f-4.9f*u,77.5f-3.4f*u};
        look(at,.74f+.39f*u,{2.4f,55},4.5f+.61f*u,1.12f+.12f*u);
        actor(firstScav,{4.3f-3.84f*f,71.4f-2.3f*f},-1.01f,scavFaction,0x16,1.8f);
        v.flash=.56f*pulse(t,1.84f,5.9f);
        break;
    }
    case 2:
        look({7.21f+4.4f*u,-18.16f-.73f*u},.68f+.4f*u,
             {15.3f+.9f*u,-28.14f},1.91f,.99f+.08f*u);
        break;
    case 3: {
        // Match the raincoat and pack from the Relay approach.
        look({1.52f-1.62f*u,69.11f-.44f*u},.56f+.47f*u,
             {-.32f,66.67f},.69f+.16f*u,1.83f+.36f*u);
        actor(7,{-.62f,66.5f},2.12f,scavFaction,0x16|scavSearch).pose=1;
        g.loot[28].pos={.03f,66.93f};
        break;
    }
    case 4:
        look({-3.15f-.67f*u,48.99f-.65f*u},1.41f+.18f*u,
             {-4.56f,46.661f},1.47f,1.52f+.32f*u);
        break;
    case 5: {
        int next=38+int(std::lround(t*60));
        while(g.time<next) {
            g.step();
            app.scene.updateEffects(g,tick,0);
            g.events.clear(); g.effects.clear();
        }
        original=cam;
        v.time=g.time*tick;
        point({-43.77f+.37f*u,-6.84f+.27f*u},.86f+.23f*u,-2.812f+.096f*u,
              .03f-.027f*u,1.96f-.34f*u);
        break;
    }
    case 6:
        v.quality=4; v.ads=0;
        point({.57f-2.31f*u,40.40f-2.63f*u},1.57f,-.98f+.41f*u,-.06f+.12f*u,1);
        walk(6.22f,.013f);
        break;
    case 7:
        look({3.13f-3.84f*u,74.65f-3.15f*u},.78f+.65f*u,{-2.65f,50.59f},5.7f+.83f*u,
             1.28f-.12f*u);
        v.flash=.43f*pulse(t,1.34f,5.1f);
        break;
    case 8:
        look({-3.49f-.87f*u,53.08f-3.92f*u},1.25f+.49f*u,
             {-4.46f,40.2f},2.69f,1.12f+.09f*u);
        break;
    case 9: {
        Vec pos=Haunting::choir(world(g.bits).rooms[0]);
        look(pos+Vec{-.65f+.96f*u,6.43f-1.86f*u},1.55f+.59f*u,pos,2.76f+1.07f*u,1.26f+1.28f*u);
        g.haunt.choirAt=1310-40;
        break;
    }
    case 10: {
        v.quality=4; v.ads=0;
        point({-1.7f+2.21f*u,7.55f-1.63f*u},1.58f,.19f-.26f*u,-.058f+.04f*u,1);
        walk(6.2f,.012f);
        const int release=1310+76;
        auto &beast=actor(7,{0,0},pi+.125f-.17f*u,2,0x20);
        if(g.time<release) {
            g.bots[7].release=release;
            beast.look|=4;
        } else {
            g.bots[7].release=0;
            g.bolts[0]={{0,0},{-.76f,7.26f},1.48f,1.39f,release,release+32,0,7,Halo};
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
            if(!age)g.trace(0,{cam.pos,beast.pos,1.51f,1.31f},true,g.bits);
        }
        break;
    }
    case 11: {
        g.haunt.breach={41,43};
        g.haunt.breachAt=1310-145;
        look({43.88f-1.12f*u,51.57f-1.97f*u},1.11f+.51f*u,
             {41.05f,43},1.08f+1.71f*ease(f),1.45f-.09f*u);
        break;
    }
    case 12: {
        // Continue the first-person meter from the factory cut.
        auto &device=p.gear.arms[p.gear.active];
        device.charge=std::max(0,int(device.capacity())-3);
        v.quality=4; v.ads=0;
        point({53.38f-5.57f*u,65.01f-.84f*u},1.58f,-1.60f+.46f*u,-.083f+.18f*u,1);
        walk(9.95f,.026f);
        g.beacons[0]={{44.6f,61.95f},3100,Flare};
        break;
    }
    case 13: {
        const float distance=8.9f-7.85f*(.47f*f+.53f*f*f);
        point({-4.12f+.44f*u,72.18f+1.49f*u},1.35f+.16f*u,.035f*(1-u),.034f-.033f*u,1.27f-.17f*f);
        g.loot[28].pos={.03f,66.93f};
        actor(7,{-3.44f-.27f*u,cam.pos.z-distance},pi,2,1,5.7f);
        if(local>18)walk(6.5f,.012f*ease((local-18)/11.f));
        break;
    }
    case 15:
        point({-73.45f+.30f*u,43.26f-1.21f*u},3.63f+.23f*u,.354f,.110f+.004f*u,1.80f+.068f*u);
        break;
    default: throw std::runtime_error("Invalid shot");
    }
    app.scene.updateEffects(g,1.f/fps,0);
    app.scene.render(g,0,v,w,h);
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
    for(int frame=first;frame<last;++frame) {
        int shot=0;
        while(edges[shot+1]<=frame)++shot;
        if(shot==14)continue;
        if(frame!=edges[shot] && frame!=edges[shot+1]-1 && (frame-first)%step)continue;
        if(shot!=previous) {
            setup(app,shot);
            std::cout<<slate[shot]<<"  "<<frame<<std::endl;
            previous=shot;
        }
        expose(app,shot,frame,width,height);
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
