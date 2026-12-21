#pragma once
#include "stills.hpp"

namespace dc {
// Each cut starts from a clean raid. The last second switches to an
// observer so the same input and contact are also legible across the wire.
inline void meleeFilm(App &app,const string &folder) {
    std::ofstream track(folder+"melee.f32",std::ios::binary);
    auto &g=app.game;
    auto &mix=app.audio.mixer;
    for(int i=0;i<3;++i) {
        g=Game(1986);g.cast=mix.cast;
        if(!g.command(0,{Action::Deploy}) || !g.command(1,{Action::Deploy}))
            throw std::runtime_error("Melee rehearsal could not deploy");
        for(int j=clients;j<actors;++j)g.a[j]={};
        g.time=520;
        g.nextRival=g.relief.checkAt=limit;
        auto &p=g.p[0];
        p.holstered=!i;
        if(i==1){p.gear.active=Holster;p.gear.arms[Holster]={Kite};p.gear.arms[Holster].charge=8;}
        auto &arm=g.a[0];
        const float yaw=.62f-.1f*i;
        arm.pos={9.14f,-18.9f};
        auto &other=g.a[1];
        other.pos=arm.pos+front(yaw)*(1.025f+1.345f+.09f*i);
        other.look=uint8_t((i+1)<<4);
        g.p[1].gear.clearGear();
        g.appearance(0);
        g.input[0]={yaw,-.183f};
        g.input[1]={yaw+pi};
        View cam{};cam.quality=2;cam.ink=1;cam.menu=false;cam.optic=p.kit().zoom()>0;
        cam.yaw=yaw;cam.pitch=g.input[0].pitch;
        for(int f=0;f<240;f++) {
            if(f==20 || f==101 || f==178) {
                if(!g.command(0,{Action::Melee}))throw std::runtime_error("Melee cue refused");
            }
            g.input[0].z=f>=74 && f<96;
            if(f==163)g.input[0].pitch=-.34f;
            g.step();
            for(auto &e:g.events)if(e.kind==Sound::Contact && (!e.hit || f<95))
                throw std::runtime_error("Unexpected first swing contact");
            if((f==98 && other.hp<100) || (f==149 && other.hp>=100))
                throw std::runtime_error("Miss or hit changed during rehearsal");
            const int ear=f<161 ? 0 : 2;
            cam.time=g.time*tick;cam.gait.update(arm,p,g.input[0],cam.yaw,tick);
            if(ear) {
                auto &eye=g.a[ear];
                cam.quality=3;
                Vec focus=(arm.pos+other.pos)*.5f;
                eye.pos=focus+right(yaw)*2.17f+front(yaw)*(.65f-.006f*(f-161));
                eye.yaw=cam.yaw=std::atan2(focus.x-eye.pos.x,eye.pos.z-focus.z);
                cam.pitch=-.18f;
            }
            app.scene.updateEffects(g,tick,ear);
            for(const auto &e:g.events)mix.sound(e,g.a[ear],ear,g.bits);
            mix.impactsFor(g,g.a[ear],ear);
            mix.ambience(g.a[ear],g.p[ear],g.time,ear,g.bits);
            float data[1600];mix.mix(data,800);
            track.write(reinterpret_cast<const char*>(data),sizeof(data));
            g.events.clear();g.effects.clear();
            if(!(f%2)) {
                app.scene.render(g,ear,cam,1280,720);
                Sheet shot(1280,720);shot.take(0,0,1280,720);
                shot.save(folder+"melee-"+std::to_string(1000+120*i+f/2));
            }
        }
    }
}
inline void meleeStills(App &app,const string &folder,const string &mode) {
    if(mode=="film")return meleeFilm(app,folder);
    auto &game=app.game;
    app.show(Briefing);app.deploy();app.update(.021f);app.message=0;
    if(app.page!=Raid)throw std::runtime_error("Cannot deploy for melee study");
    for(int i=clients;i<actors;i++)game.a[i].hp=0;
    const int id=app.id;
    auto &v=app.me();
    auto &p=app.pack();
    auto &cam=app.v;
    auto &other=game.a[1];
#ifdef DC_FULL_DISTRICTS
    const Vec place{-91.f,168.3f};
#else
    const Vec place{9.14f,-18.9f};
#endif
    constexpr float bearing=.63f;
    game.time=526;
    ultraStill(cam,false);cam.ink=1;cam.menu=false;
    auto shot=[&](const string &name,bool hud=false) {
        const int w=stillWidth,h=stillHeight;
        cam.time=game.time*tick;
        app.scene.updateEffects(game,tick,id);
        app.scene.render(game,id,cam,w,h);
        if(hud)app.draw();
        Sheet image(w,h);image.take(0,0,w,h);
        image.save(folder+"strike-"+name);
    };
    p.gear.arms[Holster]={Kite,{},6};
    p.gear.arms[Holster].parts.fill(None);
    for(int i=0;i<3;++i) {
        game.p[1]={};game.events.clear();
        game.effects.clear();app.scene.marks.reset();app.scene.flinches={};app.v.hit=0;
        v.pos=place;
        cam.yaw=v.yaw=bearing;
        cam.pitch=v.pitch=-.062f;
        other={};
        p.holstered=i==0;
        p.gear.active=i==1?Holster:Sling;
        game.appearance(id);
        const auto r=swings[i];
        const string type=string(i==0?"fist":i==1?"grip":"stock");
        auto &move=v.swing;
        if(unsigned(move.grip)!=unsigned(i))throw std::runtime_error("Wrong build for melee study");
        if(mode=="all" || mode=="front") {
            for(int j=0;j<6;++j) {
                const int times[]={0,int(r.strike*.45f),r.strike-2,r.strike,r.strike+9,r.finish-4};
                move.frame=uint8_t(times[j]);
                move.contact=j>=3 ? uint8_t(r.strike) : 0;
                shot(type+"-"+std::to_string(j));
            }
            move={Grip(i)};
            other.hp=maxHealth;other.look=0x23;
            other.yaw=bearing+pi;
            other.pos=place+front(bearing)*(r.reach+.09f);
            game.input[id].yaw=bearing;
            game.input[id].pitch=cam.pitch;
            if(!game.command(id,{Action::Melee}))throw std::runtime_error("Melee refused");
            for(int tick=0;tick<r.strike+1;++tick) {++game.time;game.advanceMelee(id);}
            if(other.hp>=maxHealth || !move.contact)throw std::runtime_error("Melee missed at close range");
            app.v.hit=.1f;
            shot(type+"-hit",true);
            move={Grip(i)};
            game.events.clear();game.effects.clear();app.scene.marks.reset();app.scene.flinches={};
        }
        if(mode=="all" || mode=="side") {
            ultraStill(cam);
            cam.pitch=v.pitch=-.091f;
            v.pos=place+front(bearing)*2.26f+right(bearing)*1.94f;
            other.hp=100;other.look=0x22;
            other.pos=place+front(bearing)*2.f;
            other.yaw=bearing;
            auto delta=other.pos-v.pos;
            v.yaw=cam.yaw=std::atan2(delta.x,-delta.z);
            for(int j=0;j<4;++j) {
                const int times[]={0,int(r.strike*.45f),r.strike,r.strike+10};
                other.swing={Grip(i),uint8_t(times[j]),uint8_t(j>=2?r.strike:0)};
                shot(type+"-side-"+std::to_string(j));
            }
            ultraStill(cam,false);
        }
    }
}
} // namespace dc
