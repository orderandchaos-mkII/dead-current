#pragma once
#include "stills.hpp"

namespace dc {
// Pose turnarounds using the raid shaders and actors. No post-processing
// outside the game. Keep the lens and eye height the same across forms.
inline void anatomyStills(App &app,const string &folder) {
    auto &g=app.game;
    g=Game(1986);
    if (!g.command(0,{Action::Deploy})) throw std::runtime_error("Anatomy deployment");
    g.a={}; g.a[0].hp=100; g.loot.clear(); g.time=155;
    g.night=false;
    auto &me=g.a[0];
    auto &v=g.a[clients];
    v.faction=2; v.hp=100;
    View cam{};
    cam.quality=3; cam.menu=false; cam.ads=1; cam.zoom=1.71f;
    constexpr int w=624,h=568;
    Sheet sheet(w*4+12,h*4+12);
    for (int j=0;j<4;j++) for (int pose=0;pose<4;pose++) {
        v.pos={.01f,71.4f};
        v.yaw=pi+array<float,4>{.0f,.72f,1.59f,3.43f}[pose];
        v.look=uint8_t(j<<4);
        v.stride=(j*9+pose*11)%64;
        v.rhythm=clients+j;
        v.speed=pose ? gaitTable[j].roam : 0;
        g.time=483+j*17;
        cam.time=g.time*tick;
        me.pos=v.pos+Vec{0,4.92f};
        cam.pitch=-.058f;
        app.scene.render(g,0,cam,w,h);
        sheet.take(pose*(w+4),j*(h+4),w,h);
        if (pose==0) {
            cam.zoom=2.86f;
            cam.pitch=-.016f;
            v.look|=quarrySeen;
            v.glance=j%2?56:-61;
            app.scene.render(g,0,cam,1280,720);
            Sheet detail(1280,720);
            detail.take(0,0,1280,720);
            detail.save(folder+"socket-"+std::to_string(j));
            cam.zoom=1.71f; v.glance=0;
        }
    }
    sheet.save(folder+"anatomy");
    v={};
    for (int j=0;j<2;j++) {
        Sheet stages(3*712+8,2*600+4);
        for (int frame=0;frame<6;frame++) {
            g.time=645;
            cam.time=10.75f;
            if (!j) {
                g.haunt={};
                me.pos={.183f,51.36f};
                me.jump=.347f;
                cam.pitch=.036f; cam.zoom=1.106f;
                g.haunt.choirAt=g.time-(86+frame*34);
                g.haunt.voices={int16_t(1240*(frame-3)),-32,230};
            } else {
                me.pos={58.72f,48.88f};
                me.jump=0;
                cam.pitch=.077f; cam.zoom=1.97f;
                g.haunt={};
                g.haunt.breach={58.7f,40.36f};
                g.haunt.breachAt=g.time-array<int,6>{166,180,197,254,348,386}[frame];
                g.haunt.diver={int16_t(2410*(frame-2)),-21,252};
            }
            app.scene.render(g,0,cam,712,600);
            stages.take((frame%3)*716,(frame/3)*604,712,600);
            if (frame==3) {
                app.scene.render(g,0,cam,1600,900);
                Sheet one(1600,900);
                one.take(0,0,1600,900);
                one.save(folder+(j?"diver":"singers"));
            }
        }
        stages.save(folder+(j?"undertide-motion":"choir-motion"));
    }
}

// A 30 second camera study. Rummaging lures each form before a raider
// enters its sightline. The following simulation, gaze, sound, contacts,
// escapes and bolts are those of the ordinary 60 Hz raid.
inline void creatureFilm(App &app,const string &folder,bool film) {
    const int width=film?1280:512, height=width*9/16;
    Sheet strip(4*width+9,7*height+18);
    std::ofstream file;
    if (film) file.open(folder+"throughborn.f32",std::ios::binary);
    auto &g=app.game;
    int frames=0;
    for (int cut=0;cut<7;cut++) {
        g=Game(1415+cut);
        if (!g.command(0,{Action::Deploy})) throw std::runtime_error("No raid");
        g.time=382;
        g.night=false;
        g.events.clear();
        g.loot.clear();
        for (int id=1;id<actors;id++) {g.a[id]={}; g.bots[id]={};}
        auto &subject=g.a[clients];
        auto &bot=g.bots[clients];
        Actor &player=g.a[0];
        const int form=std::max(0,cut-1);
        const Vec start=(cut==2 || cut==4)?Vec{-.44f,-2.11f}:Vec{.11f,68.f};
        if (cut<5) {
            subject.hp=80;
            subject.faction=2;
            subject.look=uint8_t(form<<4);
            subject.yaw=cut ? .95f : pi;
            subject.pos=bot.home=bot.goal=start;
            player.pos=start+Vec{.46f,5.54f};
            if (cut) g.rummage(0,1.f);
            player.pos={-75,-72};
            if (!cut) {
                // Start before the first full blink so the opening shot
                // includes the eyelid wave even after a playhead seek.
                g.time=80;
                for (int f=113;f<400;++f) {
                    if (eyeOpen(f*tick,4,12,clients*.761f)<.04f) {g.time=f-39;break;}
                }
                subject.rhythm=clients;
                bot.nextCall=g.time+36;
            }
        } else if (cut==5) {
            g.haunt.choirAt=g.time+1;
            player.pos={.1f,51.4f};
        } else {
            g.haunt.breachAt=g.time;
            g.haunt.breach={58.7f,40.36f};
            player.pos={58.72f,48.8f};
            g.emit(Sound::Undertide,-1,g.haunt.breach,1.18f);
        }
        const int duration=cut==6 ? 360 : 240;
        int seen=-1,cast=-1,release=-1;
        for (int frame=0;frame<duration;frame++) {
            float t=frame*tick, u=frame/float(duration);
            if (frame==48 && cut>0 && cut<5)
                player.pos=start+Vec{.76f,form==Rasp?7.55f:9.75f};
            if (cut==5) player.pos.x=1.32f*std::sin(t*1.16f);
            if (cut==6) player.pos.x=58.7f+1.66f*std::sin(t*1.48f);
            if (!cut) bot.goal=subject.pos;
            g.step();
            if (bot.target>=0 && seen<0) seen=frame;
            if (bot.release && cast<0) cast=frame;
            if (bot.spent==g.time && release<0) release=frame;
            View cam{};
            cam.time=g.time*tick;
            cam.quality=3; cam.menu=false; cam.ads=1; cam.zoom=1.43f;
            Actor eye=player;
            if (cut<5) {
                float angle=cut==0 ? -.25f+.37f*u : cut==1 ? -.29f-u*.94f :
                            cut==2 ? .67f-.63f*u : cut==3 ? -.36f+.83f*u : .63f-.42f*u;
                float radius=cut ? 4.10f+.35f*std::cos(pi*u):2.48f-.35f*u;
                if (cut==1) radius=4.19f+.984f*u;
                eye.pos=subject.pos+Vec{std::sin(angle),std::cos(angle)}*radius;
                eye.yaw=cam.yaw=-angle;
                eye.pose=cut>0;
                const float aim=cut?1.31f+subject.jump*.52f:1.59f;
                cam.pitch=std::atan2(aim+elevation(subject.pos,g.bits)-eye.eye(g.bits),radius);
                if (!cut) cam.zoom=1.92f;
                if (cut==1 || cut==3) cam.zoom=1.28f;
            } else if (cut==5) {
                eye.pos={.74f-.81f*u,51.66f-.83f*u};
                eye.jump=.389f;
                const Vec d=Haunting::choir(world(g.bits).rooms[0])-eye.pos;
                cam.yaw=eye.yaw=std::atan2(d.x,-d.z);
                cam.pitch=std::atan2(2.45f+1.36f*u-eye.eye(g.bits),d.len());
                cam.zoom=1.12f+u*u*.81f;
            } else {
                eye.pos={57.84f+1.51f*u,49.6f-.78f*u};
                const Vec d=g.haunt.breach-eye.pos;
                cam.yaw=eye.yaw=std::atan2(d.x,-d.z);
                cam.pitch=std::atan2(.24f+2.38f*clamp((t-2.07f)*1.21f,0.f,1.f)-eye.eye(g.bits),d.len());
                cam.zoom=1.67f+.224f*u;
            }
            if (film) {
                auto &m=app.audio.mixer;
                for (const auto &e:g.events) m.sound(e,eye,0,g.bits);
                m.ambience(eye,g.p[0],g.time,0,g.bits);
                float mix[1600]; m.mix(mix,800);
                float fade=clamp(std::min(frame,duration-1-frame)/10.f,0.f,1.f);
                for (float &v:mix) v*=fade;
                file.write(reinterpret_cast<const char *>(mix),sizeof(mix));
            }
            g.events.clear();
            g.effects.clear();
            if (frame%2) continue;
            int col=-1;
            for (int j=0;j<4;j++) if (frame==(cut==0?array<int,4>{18,38,50,64}[j]:
                cut==6?array<int,4>{120,178,228,306}[j]:cut==5?array<int,4>{78,112,168,220}[j]:
                array<int,4>{18,64,108,140}[j])) col=j;
            if (film || col>=0) {
                std::swap(player,eye);
                app.scene.render(g,0,cam,width,height);
                std::swap(player,eye);
                if (film) {
                    Sheet shot(width,height); shot.take(0,0,width,height);
                    shot.save(folder+"throughborn-"+std::to_string(1000+frames));
                }
                if (col>=0) strip.take(col*(width+3),cut*(height+3),width,height);
            }
            frames++;
        }
        std::cout<<"Sequence "<<cut<<" spotted "<<seen<<" warning "<<cast<<" release "<<release<<std::endl;
        if (cut>0 && cut<5 && (seen<48 || cast<seen || release-cast!=tellTicks[form]))
            throw std::runtime_error("Missing or mistimed attack");
    }
    if (frames!=900) throw std::runtime_error("Incomplete creature shots");
    strip.save(folder+(film?"throughborn-film":"throughborn"));
}
} // namespace dc

namespace dc {
inline void studyStills(App &app,const string &folder) {
    auto &r=app.scene;
    r.displayWidth=1280; r.displayHeight=720;r.outline=1;
    r.resize(1024,1280);
    const int w=416,h=518;
    constexpr int list[]{9,10,11,12,13,14,16,17};
    for(int page=0;page<2;page++) {
        Sheet sheet(4*(w+3),4*(h+3));
        for(int cut=0;cut<4;cut++) for(int row=0;row<4;row++) {
            int id=list[page*4+row];
            glBindFramebuffer(GL_FRAMEBUFFER,0);
            glViewport(0,0,1280,720);
            glDisable(GL_SCISSOR_TEST);
            glClearColor(.146f,.192f,.241f,1);
            glClear(GL_COLOR_BUFFER_BIT);
            r.horrorPreview(id,cut,cut==3?.816f:1.071f,array<float,4>{0,.81f,2.86f,-.418f}[cut],0,720-h,w,h);
            sheet.take(cut*(w+3),row*(h+3),w,h);
        }
        sheet.save(folder+"studies-"+std::to_string(page+1));
    }
}
} // namespace dc
