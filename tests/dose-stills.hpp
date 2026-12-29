#pragma once
#include "stills.hpp"
#include <fstream>

namespace dc {
inline void senseStills(App &app,const string &folder) {
    auto &g=app.game;
    auto &v=app.v;
    auto &a=g.a[0];
    auto &moving=g.a[clients],&watch=g.a[clients+hollowCount];
    bool found=false;
    g.bits.doors=0;
    for(const auto &d:world(g.bits).doors) {
        const Vec along=d.crosswise?Vec{1,0}:Vec{0,1};
        for(float side:{1.f,-1.f}) {
            const Vec face=along*side;
            Vec camera=d-face*4.7f, target=d+face*1.42f;
            float yaw=std::atan2(face.x,-face.z);
            Vec nearby=d-face*1.5f-right(yaw)*1.36f;
            if(blocked(camera,g.bits) || blocked(target,g.bits) || blocked(nearby,g.bits) ||
               room(camera,g.bits)>=0 || room(target,g.bits)<0 || !clear(camera,nearby,g.bits))continue;
            a.pos=camera;a.yaw=v.yaw=yaw;a.pitch=v.pitch=-.09f;
            moving={};moving.faction=2;moving.hp=110;moving.speed=2.8f;
            moving.yaw=yaw+pi*.5f;moving.pos=target;
            watch={};watch.faction=1;watch.hp=100;watch.speed=1.42f;
            watch.yaw=yaw+pi-.126f;watch.pos=nearby;
            found=true;break;
        }
        if(found)break;
    }
    if(!found)throw std::runtime_error("No closed door for sensor study");
    g.night=true;
    g.walking=false;
    auto shot=[&](string name) {
        app.scene.updateEffects(g,tick,0);
        screenStill(app,folder+name);
    };
    auto &diet=g.p[0].diet;
    shot("normal");
    diet.start(doseFor(MothWing));
    shot("heat");
    diet={};
    diet.start(doseFor(NegativeLens));
    shot("echo");
    if(app.scene.echoImage.mesh.empty())throw std::runtime_error("Echo did not reveal the moving Hollow");
    moving.speed=0;
    g.time+=240;diet.remaining[int(Benefit::Echo)]-=240;
    shot("echo-idle");
    if(!app.scene.echoImage.mesh.empty())throw std::runtime_error("Echo tracked an idle Hollow");
    diet={};
    g.injure(0,Zone::LeftArm,22,Harm::Blow);
    for(Item k:{PorterTendon,HaloEye,GallBladder,NerveWhorl})diet.start(doseFor(k));
    diet.odour=59;
    shot("active-dose");
    app.show(Pack);
    app.inv.selected=HaloEye;app.inv.chosen={Place::Cell,0};
    shot("active-pack");
    screenStill(app,folder+"active-pack-small",960);
    app.show(Triage);
    screenStill(app,folder+"active-clot",960);
    diet.remaining[int(Benefit::Clot)]=1;
    diet.tick();
    screenStill(app,folder+"active-rebound",960);
}

// Isolated native host. Exercise the real held item, dose roll, event clocks,
// camera and rig. The second lens observes the same actor from off the bow.
inline void doseStills(App &app,const string &folder,string cut,const string &assets) {
    auto &g=app.game;
    auto &u=app.user();
    const bool fit=cut=="mask" || cut=="shield" || cut=="bare" || cut=="filters" ||
                   cut=="fists" || cut=="radio";
    u.gear.clearGear();
    u.gear.arms[Sling]={Lumen};
    u.gear.arms[Sling].charge=11;
    u.gear.worn[Backpack-Head]=Satchel;
    u.gear.worn[Body-Head]=Weave;
    u.gear.set(0,HaloEye,false,0,3);
    if(cut=="shield" || cut=="filters")u.gear.worn[Head-Head]=Visor;
    if(cut=="filters" || cut=="clip" || cut=="test" || cut=="wall")
        u.wardrobe.look.set(wear::Mask,wear::Dock,wear::Oxide);
    if(cut=="bare")u.wardrobe.look.set(wear::Mask,wear::Off);
    if(cut=="fists") {
        u.gear.arms[Sling]={};
        u.wardrobe.look.set(wear::Mask,wear::Classic+2);
    }
    if(cut=="radio")u.wardrobe.look.set(wear::Accessory,wear::Radio);
    if(!app.dispatch({Action::Deploy}))throw std::runtime_error("Dose deployment");
    app.update(.001f);
    app.message=0;
    g.walking=true;g.night=false;
    g.time=180;
    for(int i=clients;i<actors;++i)g.a[i].hp=0;
    auto &a=g.a[0];
    for(auto f:world(g.bits).spawns)if(!blocked(f,g.bits,2.58f) && room(f,g.bits)<0) {a.pos=f;break;}
    a.pitch=-.026f;
    auto &observer=g.a[1];
    // A second raider crouches for a clear view of the jaw. Back up for
    // the field guide so both the hand and the impact fit in one frame.
    const bool wide=cut=="test" || cut=="crouch" || cut=="prone";
    observer.pos=a.pos+front(a.yaw+.23f)*(wide?2.27f:1.87f);
    Vec axis=a.pos+front(a.yaw)*.25f-observer.pos;
    observer.yaw=std::atan2(axis.x,-axis.z);
    observer.pose=1;
    observer.pitch=wide?-.153f:-.082f;
    auto &input=g.input[0];
    input.yaw=a.yaw;input.pitch=a.pitch;
    app.v.menu=false;
    app.v.yaw=a.yaw;app.v.pitch=a.pitch;
    app.v.ink=1;app.v.quality=View::High;
    const bool clip=cut=="clip",hud=cut=="hud",mixOnly=cut=="audio";
    if(cut=="senses")return senseStills(app,folder);
    if(cut=="crouch")a.pose=1;
    if(cut=="prone")a.pose=2;
    if(cut=="wall") {
        g.bits.doors=0;
        // The support side sometimes backs onto a return wall. Find a
        // clear side view of the hand and the closed leaf together.
        bool found=false;
        for(const auto &d:world(g.bits).doors) {
            const auto along=d.crosswise?Vec{1,0}:Vec{0,1};
            for(float side:{1.f,-1.f}) {
                const Vec face=along*side, pos=d-face*.61f;
                const float yaw=std::atan2(face.x,-face.z);
                const Vec camera=pos-right(yaw)*1.62f-face*.24f;
                const Vec focus=pos+face*.19f;
                if(blocked(pos,g.bits) || room(pos,g.bits)>=0 || blocked(camera,g.bits) ||
                   !visitorPath(camera,pos,g.bits) || !visitorPath(camera,focus,g.bits))continue;
                a.pos=pos;
                a.yaw=input.yaw=yaw;
                observer.pos=camera;
                const auto look=focus-camera;
                observer.yaw=std::atan2(look.x,-look.z);
                found=true;
                break;
            }
            if(found)break;
        }
        if(!found)throw std::runtime_error("No unobstructed door view");
    }
    if(hud) {
        app.show(Pack);
        app.inv.selected=HaloEye;app.inv.chosen={Place::Cell,0};
        screenStill(app,folder+"dose-pack");
        screenStill(app,folder+"dose-small",960);
        app.show(Raid);
    }
    for(int j=0;j<1000;++j) {
        auto stream=g.rng;
        if(std::uniform_int_distribution<int>(0,99)(stream)<25)break;
        g.rng();
    }
    if(!g.command(0,{Action::Use,HaloEye}) || !a.heave)throw std::runtime_error("No reaction");
    app.ui.w=1280;
    const int w=fit?640:clip?960:1280,h=w*9/16;
    // Render both ears from the same host events, including the observer's
    // propagation delay, room paths and orientation relative to the raider.
    std::ofstream audio[2];
    std::unique_ptr<Mixer> witness;
    if(clip || mixOnly) {
        audio[0].open(folder+"dose.f32le",std::ios::binary);
        audio[1].open(folder+"dose-witness.f32le",std::ios::binary);
        witness=std::make_unique<Mixer>(assets);
        if(witness->retches.back().empty())throw std::runtime_error("No rejection sound bank");
    }
    Sheet shot(w,h);
    for(int frame=0;frame<=201;++frame) {
        app.v.time=g.time*tick;
        app.scene.updateEffects(g,tick,0);
        if(witness)for(int id:{0,1}) {
            auto &mix=id?*witness:app.audio.mixer;
            mix.ambience(g.a[id],g.p[id],g.time,id,g.bits,g.switchboard,&g);
            for(auto &event:g.events)mix.sound(event,g.a[id],id,g.bits,g.time);
            std::array<float,1600> samples{};
            mix.mix(samples.data(),800);
            audio[id].write(reinterpret_cast<const char *>(samples.data()),sizeof(samples));
            if(!audio[id])throw std::runtime_error("Could not save the game mix");
        }
        g.events.clear();
        const bool keyframe=frame==0 || frame==12 || frame==22 || frame==40 || frame==136 ||
                            frame==149 || (cut=="mask" && (frame==17 || frame==26 || frame==92 ||
                            frame==129 || frame==142 || frame==175));
        if(!mixOnly && (fit ? keyframe : clip ? frame%2==0 : frame==49 || frame==104 || (hud && (frame==21 || frame==54 || frame==190)))) {
            for(int id:{0,1}) {
                auto camera=app.v;
                camera.cleanPlate=id==1;
                camera.yaw=g.a[id].yaw;
                camera.pitch=id==0 && frame>=160 && hud?-.91f:g.a[id].pitch;
                app.scene.render(g,id,camera,w,h);
                if(hud && id==0){g.walking=false;app.draw();g.walking=true;}
                shot.take(0,0,w,h);
                shot.save(folder+cut+(id?"-witness-":"-eye-")+std::to_string(clip?frame/2:frame));
            }
        }
        g.step();
    }
}
} // namespace dc
