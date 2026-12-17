#pragma once
#include "stills.hpp"

namespace dc {
// Two rehearsed entrances. Once cued, movement, reaction, damage,
// collision and all the sound are supplied by the raid simulation.
inline void choirFilm(App &app,const string &folder) {
    using C=Choir;
    std::ofstream track(folder+"choir.f32",std::ios::binary);
    Game &g=app.game;
    auto &mix=app.audio.mixer;
    for(int cut=0;cut<2;++cut) {
        g=Game(1986);
        g.cast=mix.cast;
        if(!g.command(0,{Action::Deploy}))throw std::runtime_error("Choir rehearsal could not deploy");
        for(int j=clients;j<actors;++j)g.a[j]={};
        g.nextRival=g.relief.checkAt=limit;
        g.events.clear();g.effects.clear();
        auto &v=g.a[0];
        auto &c=g.choir;
        auto &h=g.pursuit;
        auto &look=g.input[0];
        View cam{};cam.quality=cut?3:2;cam.menu=false;
        const int id=cut;
        auto &eye=g.a[id];
        if(!cut) {
            const auto &phone=exchanges[0][0];
            v.pos=phone.pos+phone.facing*1.23f;
            v.yaw=look.yaw=0;look.pitch=-.066f;
            g.time=phone.first-12;
            g.invocation.remaining=1;
            g.callDeck.shuffle(g.raidSeed);
            g.callDeck.order[0]=handset::Again;
        } else {
            for(auto &voice:mix.voices)voice={};
            g.time=800;
            g.haunt.choirAt=1;
            v.pos={0,5};
            c.pos={0,-5};c.health=C::strength;c.stage=C::Hunt;c.since=g.time;
            h.quarry=0;h.seen=g.time;h.goal=v.pos;h.visible=true;
            h.swingAt=h.rushAt=g.time+34;
            h.singAt=g.time+4;
        }
        std::bitset<32> seen;
        for(int f=0;f<(cut?480:600);++f) {
            if(!cut) {
                if(f==88 && !g.command(0,{Action::Answer,0}))throw std::runtime_error("Cannot reach receiver");
                if(f>=343+Connection::lift) {
                    float fraction=Haunting::curve((f-343-Connection::lift)/22.f);
                    Vec delta=c.pos-v.pos;
                    if(f<366+Connection::lift)look.yaw=std::atan2(delta.x,-delta.z)*fraction;
                    look.pitch=-.066f+.147f*fraction+.13f*Haunting::curve((f-395-Connection::lift)/15.f);
                }
            }
            g.step();
            if(!seen[c.stage])std::cout<<"cut "<<cut<<" tick "<<f<<" stage "<<int(c.stage)<<" hp "<<v.hp<<'\n';
            seen[c.stage]=true;
            if(cut) {
                // Witness beside the tram rails. Ease back to keep the
                // captive and both hands in frame as the Choir passes.
                eye.pos={4.85f+.009f*std::min(200,f),5.1f+.005f*f};
                Vec focus=c.pos*.64f+v.pos*.36f;
                eye.yaw=cam.yaw=std::atan2(focus.x-eye.pos.x,eye.pos.z-focus.z);
                cam.pitch=.045f+.036f*Haunting::curve((f-75)/23.f);
            } else {
                cam.yaw=look.yaw;cam.pitch=look.pitch;
            }
            cam.time=g.time*tick;
            app.scene.updateEffects(g,tick,id);
            for(auto &e:g.events)if(dialogue::valid(e))mix.prepare(e.recording);
            mix.followCast(g,true);
            mix.ambience(eye,g.p[id],g.time,id,g.bits,g.switchboard);
            for(auto &e:g.events)mix.sound(e,eye,id,g.bits);
            mix.impactsFor(g,eye,id);
            float pcm[1600];mix.mix(pcm,800);
            track.write(reinterpret_cast<const char*>(pcm),sizeof(pcm));
            g.events.clear();g.effects.clear();
            if(f%2==0) {
                app.scene.render(g,id,cam,1280,720);
                Sheet image(1280,720);
                image.take(0,0,1280,720);
                image.save(folder+"choir-"+std::to_string(1000+cut*300+f/2));
            }
        }
        if(!seen[cut?C::Rush:C::Stare] || !seen[C::Hold] || !seen[C::Toss] || !seen[C::Recover])
            throw std::runtime_error("Missed Choir cue");
    }
    if(!track)throw std::runtime_error("Could not save Choir study mix");
}
inline void choirStills(App &app,const string &folder) {
    using C=Choir;
    auto &g=app.game;
    app.show(Briefing); app.deploy(); app.update(.021f);
    if(app.page!=Raid)throw std::runtime_error("Cannot start Choir study");
    for(int i=clients;i<actors;i++)g.a[i].hp=0;
    app.message=0;
    auto &ear=g.a[app.id];
    auto &cam=app.v;
    cam.quality=3;cam.ink=1;cam.time=8.78f;
    cam.menu=false;
    g.time=527;
    auto shot=[&](const string &name) {
        const int w=1280,h=720;
        app.scene.render(g,app.id,cam,w,h);
        Sheet image(w,h);
        image.take(0,0,w,h);
        image.save(folder+"choir-"+name);
    };
    auto &c=g.choir;
    ear.pos={.127f,50.12f};
    ear.jump=1.38f;
    cam.pitch=.187f;
    cam.yaw=-.032f;
    c.pos={0,46.42f};
    c.health=C::strength;
    c.stage=C::Rising;
    c.since=g.haunt.choirAt=g.time-69;
    shot("01-quiet");
    c.stage=C::Hunt;
    g.haunt.voices={0,-19,235};
    c.callAt=g.time-13;
    shot("02-song");
    c.pos={0,46.f};
    ear.jump=0;
    ear.pos={.3f,52.19f};
    cam.pitch=.118f;
    c.stage=C::Rush;
    c.gait=47037;
    c.pace=255;
    shot("03-reach");
    c.stage=C::Winded;c.pace=0;
    shot("04-spent");
    c.stage=C::Roam;
    c.bearing=9450;
    c.callAt=0;
    c.since=55;
    g.haunt.voices={};
    shot("05-profile");
    c.stage=C::Hold;
    c.captive=app.id;
    c.since=g.time-42;
    c.bearing=0;
    c.callAt=g.time-13;
    g.haunt.voices={0,-42,255};
    ear.pos=c.pos+Vec{0,1.52f};
    ear.jump=1.22f;
    shot("06-captive");
    g.haunt.voices={};
    c={};
    g.haunt.choirAt=-10000;
    ear.jump=0;
    ear.pos=exchanges[0][0].pos+Vec{0,1.23f};
    cam.pitch=0;cam.yaw=ear.yaw=0;
    g.summon(app.id,true);
    ++g.time;
    Vec turn=c.pos-ear.pos;
    cam.yaw=ear.yaw=std::atan2(turn.x,-turn.z);
    g.updateChoir();
    shot("07-receiver");
    for(int j=0;j<23;j++) {++g.time;g.updateChoir();}
    shot("08-turn");
}
} // namespace dc
