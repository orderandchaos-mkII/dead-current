#pragma once
#include "stills.hpp"
namespace dc {
// Two views of a catch, then replay the same jump with a live sidestep.
// An observer is only placed during rendering, never during acquisition.
inline void undertideStills(App &app,const string &folder,bool film) {
    using H=Haunting;
    int frame=0;
    std::ofstream track;
    if (film) track.open(folder+"undertide.f32",std::ios::binary);
    constexpr int w=1280,h=720;
    Sheet board(3*480,5*270);
    int panel=0;
    for (int cut=0;cut<3;++cut) {
        const bool pov=cut==1, dodge=cut==2;
        const int start=dodge?244:pov?264:0;
        const int total=dodge?240:pov?300:540;
        auto &g=app.game;
        g=Game(1986);
        g.cast=app.audio.mixer.cast;
        g.command(0,Command::dress(2,wear::Outfit::issue(2)));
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
        for (int age=0;age<start+total;++age) {
            if (dodge) g.input[0].x=age>H::commit+H::takeoff && age<H::commit+H::bite+10;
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
                const float arc=g.haunt.airborne(age);
                v.pitch=std::atan2(1.91f+elevation(base,g.bits)+4.4f*arc*(1-arc)-eye.eye(g.bits),d.len());
                v.ads=1; v.zoom=1.66f-.28f*follow-.74f*arc*(1-arc);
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
            const bool rolling=age>=start;
            if(film && rolling) track.write(reinterpret_cast<char*>(pcm),sizeof(pcm));
            if (age==H::commit+H::bite+20 && (!g.haunt.leapAt || g.haunt.holds(0)==dodge || (dodge && g.a[0].hp!=100)))
                throw std::runtime_error("Staged Undertide catch and sidestep disagree");
            const bool still=dodge ? (age==320 || age==344 || age==386) : (!pov && (age==118 || age==168 || age==296 || age==322 || age==336 ||
                age==344 || age==394 || age==460 || age==490)) || (pov && (age==352 || age==394 || age==452));
            if ((film && rolling && age%2==0) || (!film && still)) {
                app.scene.render(g,pov?0:1,v,w,h);
                Sheet view(w,h);
                view.take(0,0,w,h);
                if (film) view.save(folder+"undertide-"+std::to_string(1000+frame++));
                else {
                    view.save(folder+"undertide-"+(dodge?"dodge-":pov?"inside-":"outside-")+std::to_string(age));
                    app.scene.render(g,pov?0:1,v,480,270);
                    board.take(panel%3*480,panel/3*270,480,270);
                    ++panel;
                }
            }
        }
    }
    if (!film) board.save(folder+"undertide-board");
    else if (frame!=540 || !track) throw std::runtime_error("Incomplete Undertide capture");
}
// Walk through three committed jumps and the return. The other study
// records a lethal catch from the bank and from inside the shell.
inline void diveStudy(App &app,const string &folder,bool fatal,bool film) {
    using H=Haunting;
    const string name=fatal?"swallow":"pursuit";
    int frames=0;
    std::ofstream track;
    if(film)track.open(folder+name+".f32",std::ios::binary);
    const int bite=H::commit+H::bite;
    for(int cut=0;cut<(fatal?2:1);++cut) {
        auto &g=app.game;
        auto &mix=app.audio.mixer;
        auto &h=g.haunt;
        g=Game(1);
        g.cast=mix.cast;
        if(!g.command(0,Command::dress(2,wear::Outfit::issue(2))) || !g.command(0,{Action::Deploy}) || !g.command(1,{Action::Deploy}))
            throw std::runtime_error("Dive study needs two raiders");
        g.nextRival=g.relief.checkAt=limit;
        for(int i=clients;i<actors;++i)g.a[i]={};
        g.events.clear();g.night=false;
        h.breachAt=g.time;
        h.breach={58.7f,40.36f};
        g.a[0].pos=h.breach+Vec{0,6.8f};
        g.a[1].pos={0,76};
        if(fatal)g.a[0].hp=18;
        g.emit(Sound::Undertide,-1,h.breach,1.18f);
        mix.voices={};mix.reverb={};
        Vec focus=h.breach+Vec{0,2.4f};
        int launched=0;
        int start=fatal?222:148;
        const bool pov=cut==1;
        const int count=fatal?240:720;
        const int id=pov?0:1;
        for(int age=0;age<start+count;++age) {
            int phase=h.phase(g.time-h.breachAt);
            if(!fatal) {
                g.input[0].x=-(phase>=H::takeoff && phase<H::bite+9);
                if(h.leapAt) {
                    const auto d=h.direction();
                    g.input[0].yaw=std::atan2(-d.x,d.z);
                }
            }
            if(age)g.step();
            if(h.leapAt && h.leapAt==age)++launched;
            auto &eye=g.a[id];
            const auto before=eye;
            View v{};
            v.menu=false;v.time=age*tick;v.quality=3;
            const int ret=h.retreatAt ? age-h.retreatAt : -1;
            if(!pov) {
                const float returning=H::curve((ret+1)/92.f);
                const float follow=H::curve((age-261)/98.f);
                const auto base=h.shell(age);
                const auto target=fatal ? base+Vec{0,1.15f} :
                    base+(g.a[0].pos-base)*(.35f*(1-returning));
                focus=focus+(target-focus)*(fatal?.14f:.084f);
                const float sweep=H::curve((age-270)/386.f);
                const float airborne=h.leapAt?H::curve(phase/16.f)*(1-H::curve((phase-30)/16.f)):0;
                const float angle=fatal ? 1.14f-.79f*follow : .68f-2.24f*sweep+.79f*returning;
                const float reach=fatal ? 9.8f-4.62f*follow : 10.83f-2.12f*follow-1.64f*returning;
                eye.pos=focus+Vec{std::sin(angle),std::cos(angle)}*reach;
                eye.jump=fatal?1.18f-.49f*follow:1.43f+.17f*follow;
                const Vec d=focus-eye.pos;
                v.yaw=std::atan2(d.x,-d.z);
                const float height=(fatal?1.94f:2.01f)-returning*1.18f+.96f*airborne;
                v.pitch=std::atan2(height+elevation(focus,g.bits)-eye.eye(g.bits),d.len());
                v.ads=1;v.zoom=(fatal?1.19f:1.36f)-.16f*airborne;
            } else {
                v.pitch=.075f;
                if(age>=bite)v.descent=float(age-bite);
            }
            eye.yaw=v.yaw;
            mix.followCast(g,true);
            mix.ambience(eye,g.p[id],g.time,id,g.bits);
            for(auto &e:g.events)mix.sound(e,eye,id,g.bits);
            app.scene.updateEffects(g,tick,id);
            g.events.clear();g.effects.clear();
            float pcm[1600];
            mix.mix(pcm,800);
            if(film && age>=start)track.write(reinterpret_cast<char*>(pcm),sizeof(pcm));
            if(age>=bite && (fatal ? g.reports[0].outcome!=End::Consumed : h.holds(0) || g.a[0].hp<100))
                throw std::runtime_error(name+" at "+std::to_string(age));
            auto mark=[](int n,std::initializer_list<int> ticks){return std::find(ticks.begin(),ticks.end(),n)!=ticks.end();};
            bool still=fatal?mark(age-bite,{0,12,23,38,47,59,69,76,89,101}):
                       mark(ret,{0,32,57,79,99,117,129,147})||mark(h.phase(age),{1,26,48});
            if((film && age>=start && !(age%2)) || (!film && still)) {
                app.scene.render(g,id,v,1280,720);
                Sheet sheet(1280,720);sheet.take(0,0,1280,720);
                sheet.save(folder+name+(film?"-":pov?"-in-":"-out-")+std::to_string(film?1000+frames++:age));
            }
            eye=before;
        }
        if(!fatal && (launched!=3 || !h.retreatAt || g.time<h.retreatAt+H::dive))
            throw std::runtime_error("Unfinished chase "+std::to_string(launched)+" "+std::to_string(h.retreatAt));
    }
    if(film && (!track || frames!=(fatal?240:360)))throw std::runtime_error("Short dive study");
}
} // namespace dc
