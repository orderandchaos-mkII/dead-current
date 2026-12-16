#pragma once
#include "stills.hpp"
namespace dc {
// Two cameras on the same deterministic simulation, with live game audio.
// An observer is only placed during rendering, never during acquisition.
inline void undertideStills(App &app,const string &folder,bool film) {
    using H=Haunting;
    int frame=0;
    std::ofstream track;
    if (film) track.open(folder+"undertide.f32",std::ios::binary);
    constexpr int w=1280,h=720;
    Sheet board(3*480,4*270);
    int panel=0;
    for (int pov=0;pov<2;++pov) {
        auto &g=app.game;
        g=Game(1986);
        g.cast=app.audio.mixer.cast;
        g.command(0,{Action::ChooseRaider,2});
        if (!g.command(0,{Action::Deploy})) throw std::runtime_error("Deploy for breach");
        for(int j=clients;j<actors;++j) g.a[j]={};
        g.events.clear();
        g.haunt.breachAt=g.time;
        g.haunt.breach={58.7f,40.36f};
        g.a[0].pos=g.haunt.breach+Vec{0,6.8f};
        g.emit(Sound::Undertide,-1,g.haunt.breach,1.18f);
        g.night=false;
        auto &mix=app.audio.mixer;
        mix.voices={};mix.reverb={};
        for (int age=0;age<(pov?624:600);++age) {
            if (age) g.step();
            auto &eye=g.a[pov?0:1];
            const Vec base=g.haunt.shell(age);
            View v{};
            v.menu=false;v.time=18+age*tick;v.quality=3;
            if (!pov) {
                const float follow=H::curve((age-272)/97.f);
                eye.pos=g.haunt.breach+Vec{7.81f-2.26f*follow,7.27f+1.99f*follow};
                eye.jump=1.89f-.92f*follow;
                Vec d=base+Vec{0,1.81f-.86f*follow}-eye.pos;
                v.yaw=std::atan2(d.x,-d.z);
                v.pitch=std::atan2(1.91f+elevation(base,g.bits)-eye.eye(g.bits),d.len());
                v.ads=1; v.zoom=1.66f-.28f*follow;
            } else {
                v.pitch=.075f;
            }
            eye.yaw=v.yaw;
            for (auto &e:g.events) mix.sound(e,eye,pov?0:1,g.bits);
            g.events.clear();
            mix.followCast(g,true);
            mix.ambience(eye,g.p[pov?0:1],g.time,pov?0:1,g.bits);
            float pcm[1600];
            mix.mix(pcm,800);
            const bool rolling=!pov || age>=264;
            if(film && rolling) track.write(reinterpret_cast<char*>(pcm),sizeof(pcm));
            if (age==H::bite+20 && !g.haunt.holds(0)) throw std::runtime_error("Undertide missed staged grab");
            const bool still=(!pov && (age==118 || age==168 || age==214 || age==256 || age==330 ||
                age==344 || age==394 || age==460 || age==490)) || (pov && (age==352 || age==394 || age==452));
            if ((film && rolling && age%2==0) || (!film && still)) {
                app.scene.render(g,pov?0:1,v,w,h);
                Sheet view(w,h);
                view.take(0,0,w,h);
                if (film) view.save(folder+"undertide-"+std::to_string(1000+frame++));
                else {
                    view.save(folder+"undertide-"+(pov?"inside-":"outside-")+std::to_string(age));
                    app.scene.render(g,pov?0:1,v,480,270);
                    board.take(panel%3*480,panel/3*270,480,270);
                    ++panel;
                }
            }
        }
    }
    if (!film) board.save(folder+"undertide-board");
    else if (frame!=480 || !track) throw std::runtime_error("Incomplete Undertide capture");
}
} // namespace dc
