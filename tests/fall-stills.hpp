#pragma once
#include "stills.hpp"
#include <fstream>

namespace dc {
// Stage a travelling actor, then hand off via the production death event.
// The camera is never a force source. The render clock can skip frames,
// but the body always advances at the simulation's fixed rate.
inline void fallStills(App &app,const string &folder,bool film) {
    const int w=film ? 1280 : 496,h=w*9/16;
    Sheet sheet(4*(w+3),8*(h+3));
    std::ofstream sound;
    if(film)sound.open(folder+"falls.f32",std::ios::binary);
    auto &g=app.game;
    auto &scene=app.scene;
    constexpr int hit=54;
    for(int cut=0;cut<8;++cut) {
        g=Game(9034+cut);
        if(!g.command(0,{Action::Deploy}))throw std::runtime_error("Fall study deployment");
        g.time=1240+cut*197;
        g.round+=cut;
        // Preserve the static site indices. Appended remains occupy their
        // normal dynamic loot slot rather than taking the first case's art.
        const int corpse=int(g.loot.size());
        g.a={};
        g.events.clear();
        g.effects.clear();
        g.night=false;
        Actor &ear=g.a[0], &a=g.a[clients];
        ear.hp=100;
        g.bots[clients]={};
        const bool beast=cut%2;
        const int form=cut/2;
        a.hp=100;
        a.faction=beast?2:cut%4==0?1:scavFaction;
        a.look=beast ? uint8_t((form<<4)|quarrySeen) :
               cut==0 ? 3 : cut==2 ? 4|16|scavSearch : cut==4 ? 19|listeningWalk : 4|32;
        if (cut==6) a.pose=1;
        a.rhythm=uint8_t(clients);
        const Vec focus=cut==2 ? Vec{-.56f,44.35f} : cut==5 ? Vec{.25f,-11.22f} :
                        cut==4 ? Vec{3.89f,44.2f}:Vec{0,71.78f};
        const float yaw=array<float,8>{1.87f,2.11f,2.41f,3.38f,2.98f,2.75f,2.14f,3.51f}[cut];
        a.speed=array<float,8>{3.24f,5.74f,0,1.18f,.77f,0,.78f,1.24f}[cut];
        const float range=beast?5.38f:3.78f;
        for(int f=0;f<180;++f) {
            g.time++;
            const float u=f*tick;
            if(f<=hit) {
                const Vec from=a.pos;
                const float above=a.jump;
                const float progress=(f-hit)*tick;
                a.yaw=yaw+(cut==5?.619f*progress:0);
                a.stride=uint8_t(int(128+f*tick*a.speed*64/(beast?gaitTable[form].stride:a.strideLength()))%64);
                a.pos=focus+front(yaw)*(progress*a.speed);
                if(cut==1 && f>43) {
                    float time=(f-43)/29.f;
                    a.animate(Gesture::Strike,time);
                    a.jump=.496f*4*time*(1-time);
                } else if (beast && cut!=1)
                    a.animate(cut==5?Gesture::Challenge:Gesture::Coil,clamp(f/68.f,0.f,1.f));
                a.rememberMotion(from,(a.jump-above)/tick);
                if (beast && f==6)g.creatureCue(clients,4,.94f);
                if (beast && f==43 && cut==1)g.creatureCue(clients,12,1.f);
                if (!beast && cut!=2 && (f==12 || f==40))g.emit(Sound::Step,clients,a.pos,.72f,14);
                if (cut==2 && f==3)g.rummage(clients,.84f);
            }
            if(f==9) {
                g.a[clients+1].pos=focus+Vec{1.8f,2.4f};
                g.spill(clients,clients+1,a,Zone::LeftArm,corpse,false);
                a.wound=Bleed::Heavy;
            }
            if(f==hit) {
                const int source=clients+1;
                g.a[source].pos=focus+Vec{cut%3?-2.f:2.f,3};
                g.loot.push_back({a.pos,1,{},remains(a)});
                g.spill(clients,source,a,Zone::Chest,corpse,true);
                a.hp=0;
                if (g.effects.empty() || !g.effects.back().valid())throw std::runtime_error("Invalid fall");
            }
            const float target=clamp((f-hit+3)/58.f,0.f,1.f);
            const float ease=target*target*(3-2*target);
            float bearing=(beast?.531f:-.392f)*(cut==4?.38f:1.f)-.12f*u;
            Vec centre=focus+front(yaw)*((f<hit?(f-hit)*tick*a.speed*.66f:.46f*ease));
            if(f>hit) for(auto &body:scene.fallen) if(body.index==corpse) {
                auto p=body.beast ? body.beast->frame().center:body.pose.pose()[4];
                centre=centre*.4f+Vec{p.x,p.z}*.6f;
            }
            ear.pos=centre+Vec{std::sin(bearing),std::cos(bearing)}*range;
            ear.jump=.389f+.77f*ease;
            View v{};
            v.quality=3;v.time=g.time*tick;v.menu=false;
            v.ads=1;v.zoom=(beast?1.24f:1.43f)+.221f*ease;
            v.yaw=ear.yaw=-bearing;
            float y=(beast?1.277f:cut==2||cut==6?.68f:.95f)*(1-ease)+.38f*ease;
            v.pitch=std::atan2(y+elevation(centre,g.bits)-ear.eye(g.bits),range);
            scene.updateEffects(g,tick,0);
            if (f>=hit && !scene.hasBody(corpse))throw std::runtime_error("Missing body");
            if(film) {
                auto &m=app.audio.mixer;
                for(const auto &e:g.events)m.sound(e,ear,0,g.bits);
                m.impactsFor(g,ear,0);
                m.ambience(ear,g.p[0],g.time,0,g.bits);
                float data[1600];m.mix(data,800);
                sound.write(reinterpret_cast<const char *>(data),sizeof(data));
            }
            g.effects.clear();g.events.clear();
            int col=f==hit-2?0:f==hit+12?1:f==hit+30?2:f==hit+104?3:-1;
            if (film?f%2==0:col>=0) {
                scene.render(g,0,v,w,h);
                if(film) {
                    Sheet shot(w,h);shot.take(0,0,w,h);
                    shot.save(folder+"falls-"+std::to_string(1000+cut*90+f/2));
                }
                if(col>=0)sheet.take(col*(w+3),cut*(h+3),w,h);
            }
        }
    }
    sheet.save(folder+"falls");
}
} // namespace dc
