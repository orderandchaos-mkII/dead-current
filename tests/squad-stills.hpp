#pragma once
#include "stills.hpp"

namespace dc {
// These are replays of seeded deployments. No actor placement, alert flags,
// door changes or AI inputs are supplied by the camera. An unattended player
// stays at their actual spawn between shots. No HUD or first-person rig.
inline void squadStills(App &app,const string &folder,bool singles=true) {
    struct Shot {
        const char *name;
        int district,post,seed,frame;
        Vec at;
        float yaw,pitch,zoom;
        bool crouch=true;
    };
    constexpr Shot posts[]{
        {"relay-road",0,0,1037,157,{-2.592f,30.03f},-1.476f,-.1308f,1.551f,false},
        {"spindle",0,1,797,13,{-7.284f,18.03f},-.1588f,.256f,1.0344f},
        {"bonded-store",0,2,988,157,{-43.65f,-6.85f},-2.774f,.005f,1.83f},
        {"cold-bunker",0,3,328,248,{34.365f,-12.975f},-0.5363f,0.0090f,1.7884f},
        {"chapel-road",1,0,337,106,{-5.495f,27.05f},2.5076f,-.082f,1.849f},
        {"drain-works",1,1,1216,13,{8.412f,1.705f},.805f,.1286f,1.681f},
        {"tithe-barn",1,2,156,106,{-31.145f,13.970f},-2.3157f,-0.2063f,1.4297f},
        {"red-sluice",1,3,531,171,{43.147f,28.030f},-0.1637f,0.1401f,1.4261f}
    };
    constexpr Shot indoors[]{
        {"spindle-floor",0,1,732,213,{-4.684f,-1.035f},1.3428f,-.0204f,2.4412f},
        {"cold-store",0,3,698,13,{38.327f,-18.848f},-0.1181f,-0.0230f,2.1665f},
        {"pump-floor",1,1,663,213,{8.828f,-10.368f},1.3181f,-0.0281f,1.9044f},
        {"control-room",1,3,364,13,{38.118f,22.212f},0.0201f,-0.0300f,1.6760f}
    };
    auto &g=app.game;
    auto deploy=[&](const Shot &s) {
        g=Game(unsigned(s.seed));
        if (!g.selectDistrict(s.district) || !g.command(0,{Action::Deploy}))
            throw std::runtime_error(string("Cannot deploy at ")+s.name);
        app.scene.updateEffects(g,0,0);
    };
    auto advance=[&](int frame) {
        while (g.time<frame && g.live()) {
            g.step();
            app.scene.updateEffects(g,tick,0);
            g.effects.clear();
            g.events.clear();
        }
        if (g.time!=frame || !g.live()) throw std::runtime_error("Patrol replay interrupted");
    };
    auto visible=[&](const Shot &s,const Actor &a) {
        Vec d=a.pos-s.at, f=front(s.yaw);
        const float eye=elevation(s.at,g.bits)+(s.crouch ? 1.04f : 1.62f);
        const float y=elevation(a.pos,g.bits)+1.12f;
        float z=d.x*f.x+d.z*f.z;
        float dx=d.z*f.x-d.x*f.z;
        float dy=(y-eye)*std::cos(s.pitch)-z*std::sin(s.pitch);
        float depth=z*std::cos(s.pitch)+(y-eye)*std::sin(s.pitch);
        return depth>.1f && std::abs(dx)*1.47f*s.zoom<depth*16/9 &&
               std::abs(dy)*1.47f*s.zoom<depth && Ray{s.at,a.pos,eye,y}.loss(g.bits,true)==0;
    };
    auto expose=[&](const Shot &s,Sheet &sheet,int x,int y,int w,bool group) {
        if (blocked(s.at,g.bits)) throw std::runtime_error(string("Obstructed camera at ")+s.name);
        View view{};
        view.time=g.time*tick;
        view.menu=false;
        view.quality=3;
        view.yaw=s.yaw;
        view.pitch=s.pitch;
        view.zoom=std::max(1.5f,s.zoom);
        view.ads=(s.zoom-1)/(view.zoom-1);
        Actor camera=g.a[0];
        camera.pos=s.at;
        camera.pose=s.crouch;
        // Reject stale compositions after a simulation or map change.
        int seen=0;
        for (int j=clients;j<firstScav;++j) {
            auto &a=g.a[j];
            if (a.hp<=0 || a.faction!=1 || g.bots[j].post!=s.post) continue;
            if (visible(s,a)) ++seen;
        }
        if (group && seen<2) throw std::runtime_error(string("Lost group at ")+s.name);
        // The renderer borrows the local eye for this exposure only.
        std::swap(g.a[0],camera);
        app.scene.render(g,0,view,w,w*9/16);
        std::swap(g.a[0],camera);
        sheet.take(x,y,w,w*9/16);
    };
    // Native-sized thumbnails use the same renderer and the same instant.
    constexpr int w=768,h=w*9/16,gap=6;
    Sheet overview(2*w+gap,4*h+3*gap),rooms(2*w+gap,2*h+gap);
    for (auto &s:posts) {
        deploy(s);
        advance(s.frame);
        expose(s,overview,s.district*(w+gap),s.post*(h+gap),w,true);
        if (singles) {
            Sheet photo(1600,900);
            expose(s,photo,0,0,1600,true);
            photo.save(folder+"squad-"+s.name);
        }
    }
    overview.save(folder+"squads");
    for (auto &s:indoors) {
        deploy(s);
        advance(s.frame);
        expose(s,rooms,s.district*(w+gap),(s.post/2)*(h+gap),w,true);
    }
    rooms.save(folder+"squad-interiors");

    // Follow two uninterrupted runs from fixed positions. In the warehouse
    // two patrol members advance past a stationary guard.
    constexpr int width=640,height=width*9/16;
    Sheet sequence(3*width+2*gap,2*height+gap);
    deploy(posts[2]);
    int col=0;
    for (int frame:{14,97,181}) {
        advance(frame);
        expose(posts[2],sequence,col++*(width+gap),0,width,true);
    }
    int patrolling=0;
    bool sentry=false;
    for (int j=clients;j<firstScav;++j) {
        auto &b=g.bots[j];
        if (b.post!=2 || b.alert || g.a[j].hp<=0 || !visible(posts[2],g.a[j])) continue;
        float travelled=dist(b.home,g.a[j].pos);
        if (!b.sentry && travelled>3.5f) ++patrolling;
        if (b.sentry && travelled<.1f) sentry=true;
    }
    if (patrolling<2 || !sentry) throw std::runtime_error("Lost warehouse patrol");
    constexpr Shot marsh={"marsh-watch",1,1,83,532,{18.526f,-41.276f},2.438f,-.0157f,1.237f,false};
    deploy(marsh);
    col=0;
    // A guard withdraws as a Hollow passes the freight container. Both stay
    // visible and out of combat throughout the three exposures.
    constexpr int guardId=12, beastId=9;
    float separation=0;
    for (int frame:{532,602,672}) {
        advance(frame);
        for (int id:{guardId,beastId}) {
            auto &b=g.bots[id];
            if (g.a[id].hp<=0 || b.target>=0 || !visible(marsh,g.a[id]))
                throw std::runtime_error("Lost avoidance pair");
            if (id==guardId && (b.evadeUntil<=frame || b.fearing!=beastId))
                throw std::runtime_error("Guard no longer avoiding Hollow");
        }
        if (!col) separation=dist(g.a[guardId].pos,g.a[beastId].pos);
        expose(marsh,sequence,col++*(width+gap),height+gap,width,false);
    }
    if (dist(g.a[guardId].pos,g.a[beastId].pos)<separation+1.5f)
        throw std::runtime_error("Missing avoidance response");
    sequence.save(folder+"squad-patrol");
}
} // namespace dc
