#pragma once
#include "stills.hpp"
#include <fstream>

namespace dc {
// Staged acoustic cue, then the normal 60 Hz simulation. The eye follows
// the responding NPC without participating in its perception.
inline void investigationStills(App &app,const string &folder,bool film) {
    const int w=film ? 1280 : 720, h=w*9/16;
    Sheet sheet(w*2+6,h*3+12);
    std::ofstream sound;
    if (film) sound.open(folder+"investigation.f32",std::ios::binary);
    auto &g=app.game;
    for (int actor=0;actor<2;++actor) {
        g=Game(1986u);
        if (!g.command(0,{Action::Deploy})) throw std::runtime_error("Investigation deployment");
        g.time=1250;
        int id=actor ? clients : firstScav;
        for (int i=clients;i<actors;++i) if (i!=id) g.a[i].hp=0;
        auto &v=g.a[id];
        v.faction=actor ? 1 : scavFaction;
        v.look=actor ? 3 : 5;
        v.pos=actor ? Vec{-2.1f,1.5f} : Vec{-2.1f,72.f};
        v.yaw=1.37f;
        g.bots[id]={};
        g.bots[id].home=v.pos;
        g.a[0].pos=v.pos+Vec{5.51f,0};
        g.events.clear();
        g.rummage(0,1.f);
        g.a[0].pos={-80,80};
        if (!g.bots[id].investigating()) throw std::runtime_error("Inaudible search");
        for (int frame=0;frame<300;frame++) {
            g.step();
            if (!v.creeping()) throw std::runtime_error("Walk interrupted at "+std::to_string(frame));
            const float t=frame*tick;
            Actor eye=g.a[0];
            const float bearing=actor ? 1.95f-t*.33f : .22f+t*.32f;
            const float radius=actor ? 3.48f : 3.52f;
            eye.pos=v.pos+Vec{std::cos(bearing)*radius,std::sin(bearing)*radius};
            eye.pose=1;
            eye.yaw=-pi*.5f+bearing;
            View view{};
            view.time=g.time*tick;
            view.menu=false;
            view.quality=3;
            view.yaw=eye.yaw;
            view.pitch=std::atan2(.799f+elevation(v.pos,g.bits)-eye.eye(g.bits),radius);
            view.zoom=2.f;
            view.ads=.91f;
            if (film) {
                auto &m=app.audio.mixer;
                for (const auto &e:g.events) m.sound(e,eye,-1,g.bits);
                m.ambience(eye,g.p[0],g.time,0,g.bits);
                float mix[1600];
                m.mix(mix,800);
                sound.write(reinterpret_cast<const char *>(mix),sizeof(mix));
            }
            g.events.clear();
            g.effects.clear();
            const bool still=frame==14 || frame==140 || frame==258;
            if (!(film ? frame%2==0 : still)) continue;
            std::swap(g.a[0],eye);
            app.scene.render(g,0,view,w,h);
            std::swap(g.a[0],eye);
            if (film) {
                Sheet shot(w,h);
                shot.take(0,0,w,h);
                shot.save(folder+"investigation-"+std::to_string(1000+actor*150+frame/2));
            } else sheet.take(actor*(w+6),(frame/100)*(h+6),w,h);
        }
    }
    if (!film) sheet.save(folder+"investigation");
}
} // namespace dc
