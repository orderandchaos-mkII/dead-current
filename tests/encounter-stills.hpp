#pragma once
#include "stills.hpp"

namespace dc {
// Stage a single static instant of each replicated state. Rendering uses the
// shipping meshes, terrain, lighting, fog volumes and film pass.
inline void encounterStills(App &app, const string &folder) {
    constexpr int w=stillWidth, h=stillHeight;
    // Local blocking on Station Avenue. Keep the dedicated simulation
    // fixtures on their original test pad in the small scenario build.
#ifdef DC_FULL_DISTRICTS
    constexpr Vec pad{0,-36};
#else
    constexpr Vec pad{};
#endif
    app.game=Game(1986u);
    app.alive=false;
    auto &g=app.game;
    if (!g.selectDistrict(mapSize::first) || !app.dispatch({Action::Deploy}))
        throw std::runtime_error("Cannot deploy for encounter captures");
    app.update(.001f);
    ultraStill(app.v);
    app.v.ink=1;
    g.time=1310;
    for (int i=1;i<actors;++i) g.a[i]={};
    auto shoot=[&](string name,Vec at,float pitch) {
        auto &me=app.me();
        at=at+pad;me.pos=at;
        me.yaw=app.v.yaw=0;
        me.pitch=app.v.pitch=pitch;
        app.v.time=g.time*tick;
        if (blocked(at,g.bits)) throw std::runtime_error("Obstructed camera "+name);
        app.scene.updateEffects(g,tick,0);
        app.scene.render(g,0,app.v,w,h);
        if (glGetError()!=GL_NO_ERROR) throw std::runtime_error("Encounter render failed "+name);
        Sheet frame(w,h);
        frame.take(0,0,w,h);
        frame.save(folder+"encounter-"+name);
        if (name=="smoke" || name=="inside-smoke") {
            // A depth-dependent cloud texture can imprint a hidden enemy
            // even at full opacity. Compare the same ray bundle without it.
            auto &subject=g.a[clients];
            float hp=subject.hp;
            subject.hp=0;
            app.scene.render(g,0,app.v,w,h);
            Sheet reference(w,h);
            reference.take(0,0,w,h);
            subject.hp=hp;
            long difference=0;
            for (int y=h/2-82; y<h/2+82; ++y)
                for (int x=w/2-82; x<w/2+82; ++x)
                    for (int k=4*(y*w+x); k<4*(y*w+x)+3; ++k)
                        difference+=std::abs(int(frame.pixels[k])-int(reference.pixels[k]));
            if (difference>164*164*3*2) throw std::runtime_error("Visible silhouette through dense smoke");
        }
    };
    for (int j=0; j<4; ++j) {
        auto &a=g.a[clients+j];
        a.faction=2;
        a.pos=pad+Vec{(j-1.5f)*2.87f,0};
        a.hp=60;
        a.look=uint8_t(j<<4);
        a.yaw=pi;
        a.speed=.82f;
    }
    shoot("pack",{0,5.82f},-.061f);
    for (int j=0;j<4;++j) {
        g.bots[clients+j].release=g.time+tellTicks[j]/5;
        g.a[clients+j].look|=4;
    }
    shoot("warning",{0,5.82f},-.061f);
    for (int j=1;j<4;++j) {
        auto &a=g.a[clients+j];
        a.look=uint8_t(j<<4);
        int travel=j==1 ? 32 : j==2 ? 24 : 44;
        g.bolts[j]={a.pos,{a.pos.x-1.67f,pad.z+6.4f},1.48f,j==3 ? .06f : 1.11f,
                    g.time-travel/3,g.time+2*travel/3,0,int8_t(clients+j),Hollow(j)};
    }
    g.a[clients].look=1;
    g.a[clients].pos=pad+Vec{-3.67f,1.44f};
    shoot("flight",{0,6.39f},-.025f);
    for (int j=0;j<4;++j) g.a[clients+j]={};
    for (int j=1;j<4;++j) {
        auto &b=g.bolts[j];
        b.end=pad+Vec{(j-2)*2.66f-.6f,0};
        b.impact=g.time-11;
        b.h=j==3 ? .036f : 1.13f;
    }
    shoot("splash",{0,5.72f},-.279f);
    g.time+=61;
    shoot("slick",{2.06f,3.7f},-.535f);
    g.bolts={};
    g.beacons[0]={pad+Vec{-.62f,0},g.time+456,EchoLure};
    g.beacons[1]={pad+Vec{.58f,0},g.time+2600,TanglePad};
    shoot("lure-pad",{0,1.64f},-.723f);
    g.beacons={};
    auto &a=g.a[clients];
    a.faction=2;
    a.pos=pad;
    a.yaw=pi;
    a.hp=68;
    a.look=(2<<4)|2;
    g.beacons[0]={pad+Vec{1.36f,1.24f},g.time+34,FlareBulb};
    shoot("dazzle",{0,4.14f},-.146f);
    g.beacons={};
    g.bots[clients].trapped=g.time+177;
    shoot("tangle",{0,3.71f},-.183f);
    g.bots[clients].trapped=0;
    a.look=2<<4;
    shoot("clear",{0,8.36f},-.057f);
    g.beacons[0]={pad+Vec{0,3.56f},g.time+368,FogCapsule};
    shoot("smoke",{0,8.36f},-.057f);
    shoot("inside-smoke",{0,4.37f},-.083f);
}
} // namespace dc
