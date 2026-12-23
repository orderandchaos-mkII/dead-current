#include "app.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <stdexcept>
using namespace dc;
using namespace dc::dialogue;
namespace {
#define CHECK(e) do {if(!(e))throw std::runtime_error(string(__func__)+" "+std::to_string(__LINE__)+" "+#e);} while(false)
void lostTake(Mixer &m) {
    Game g(816);CHECK(g.command(0,{Action::Deploy}));
    const auto prior=m.cast;
    auto empty=std::make_shared<Library>();
    g.cast=m.cast=empty;
    g.events.clear();
    g.scream(0,true);
    CHECK(g.events.empty());
    g.a[0].hp=0;
    g.scream(0,true,true);
    CHECK(!g.events.empty());
    auto e=g.events.front();
    CHECK(e.swallowed==2 && e.tone==Panic && !e.recording && g.cast->accepts(e));
    CHECK(!g.cast->matches(e) && g.chatter[0].until==g.time+Haunting::swallow);
    m.voices={};
    m.sound(e,g.a[0],0,g.bits);
    int count=0;
    for(auto &v:m.voices)if(v.farewell){
        CHECK(v.held && v.held->size()==rate*Haunting::swallow/60);
        double power=0;
        for(float x:*v.held){CHECK(std::isfinite(x));power+=x*x;}
        CHECK(power>1);
        ++count;
    }
    CHECK(count>=3);
    e.tone=Quiet;CHECK(!empty->accepts(e));
    e.tone=Panic;e.swallowed=1;CHECK(!empty->accepts(e));
    e.swallowed=2;
    empty->entries.emplace_back();
    empty->entries.back().mouth=true;
    empty->byCue[e.take][int(Cue::Terror)].push_back(0);
    CHECK(!empty->accepts(e));
    m.voices={};m.cast=prior;
}
void characters() {
    for(int role=0;role<raiderCount;role++) {
        Game host;
        CHECK(!host.command(0,{Action::Speak,0}));
        CHECK(!host.command(0,{Action::ChooseRaider,raiderCount}));
        CHECK(!host.command(0,{Action::ChooseRaider,-1}));
        Profile before=host.user[0];
        CHECK(host.command(0,{Action::ChooseRaider,role}));
        auto &u=host.user[0];
        CHECK(u.raider==role && before.stash==u.stash && before.gear.contents()==u.gear.contents()
              && before.xp==u.xp && before.cash==u.cash);
        std::stringstream stream;
        Profile restored;
        CHECK(writeProfile(stream,u) && readProfile(stream,restored) && restored.raider==role);
        CHECK(host.command(0,{Action::Deploy}));
        CHECK(!host.command(0,{Action::ChooseRaider,0}));
        CHECK(host.speaker(0)==role && host.a[0].raider()==role);
        Snapshot view;
        CHECK(decodeSnapshot(encodeSnapshot(host,0),view) && view.a[0].raider()==role);
        // Only the split, packed motion packet goes on the real-time
        // channel. Also check that a receiving client hears the same role.
        Replication sender;
        CHECK(sender.refresh(host,0));
        auto wire=sender.motion(host,0);
        CHECK(wire.size<1100);
        StorageSync receiver;
        Game remote;
        CHECK(receiver.receive(sender.contents,remote,0));
        CHECK(receiver.observe(wire,view,remote,0) && receiver.ready());
        CHECK(view.a[0].raider()==role && remote.a[0].raider()==role);
        CHECK(!host.command(0,{Action::Speak,3}) && !host.command(0,{Action::Speak,-1}));
        for(int i=0;i<slots;++i) {
            CHECK(host.command(0,{Action::Speak,i}));
            const auto &e=host.events.back();
            CHECK(valid(e) && e.take==role && e.tone==i && e.who==0);
            CHECK(!host.command(0,{Action::Speak,(i+1)%slots}));
            host.time+=take(role,i).ticks()+26;
        }
    }
}
void responses() {
    Game g(1986);
    CHECK(g.command(0,{Action::Deploy}));
    g.time=militiaStart;
    g.musterWatch();
    int monster=-1,guard=-1;
    for(int i=clients;i<firstScav;i++) {
        if(g.a[i].faction==2)monster=i;
        else if(g.a[i].faction==1 && g.a[i].hp>0)guard=i;
    }
    CHECK(monster>0 && guard>0 && !g.say(monster,Quiet));
    auto yelled=[&](int id) {
        for(const auto &e:g.events)if(e.kind==Sound::Dialogue && e.who==id && e.tone==Panic)return true;
        return false;
    };
    for(int i:{guard,firstScav}) {
        g.damage(i,4,0);
        CHECK(!yelled(i));
        g.damage(i,4,monster);
        CHECK(yelled(i));
    }
    g.damage(0,4,monster);
    CHECK(!yelled(0));
    const int listener=firstScav+1;
    g.a[listener].pos={0,50};
    g.bots[listener]={};
    g.bots[listener].investigating=true;
    g.time+=500;
    g.heardBy(listener,0,Game::Noise::Step,true);
    CHECK(g.chatter[listener].request>g.time);
    g.time=g.chatter[listener].request;
    g.conversation();
    CHECK(g.events.back().kind==Sound::Dialogue && g.events.back().who==listener && g.events.back().tone==Quiet);
    g.heardBy(listener,guard,Game::Noise::Speech,true);
    CHECK(!g.chatter[listener].request);
}
void controls(App &app) {
    auto key=[&](SDL_Scancode code,bool up=false) {
        SDL_Event e{};
        e.type=up?SDL_EVENT_KEY_UP:SDL_EVENT_KEY_DOWN;
        e.key.scancode=code;
        app.event(e);
    };
    key(SDL_SCANCODE_R);
    CHECK(app.page==Roster);
    key(SDL_SCANCODE_LEFT);
    key(SDL_SCANCODE_3);
    CHECK(app.casting==4 && app.sounding==2);
    key(SDL_SCANCODE_ESCAPE);
    CHECK(app.page==Base && app.user().raider==0);
    app.show(Briefing);
    key(SDL_SCANCODE_R);
    key(SDL_SCANCODE_RIGHT);
    key(SDL_SCANCODE_RETURN);
    CHECK(app.page==Briefing && app.user().raider==1);
    app.deploy();
    app.update(.02f);
    CHECK(app.alive && app.page==Raid && app.character()==1);
    auto silent=[&](){return app.game.chatter[0].until==0;};
    key(SDL_SCANCODE_T);
    key(SDL_SCANCODE_T,true);
    CHECK(silent() && !app.speaking);
    key(SDL_SCANCODE_T);
    SDL_Event e{};
    e.type=SDL_EVENT_MOUSE_MOTION;
    e.motion.xrel=-60;
    app.event(e);
    CHECK(app.quadrant==2);
    e.motion.xrel=57;
    app.event(e);
    CHECK(app.quadrant==-1);
    key(SDL_SCANCODE_3);
    key(SDL_SCANCODE_ESCAPE);
    key(SDL_SCANCODE_T,true);
    CHECK(silent() && app.page==Raid && !app.speaking);
    key(SDL_SCANCODE_T);
    key(SDL_SCANCODE_2);
    CHECK(app.quadrant==1);
    key(SDL_SCANCODE_T,true);
    CHECK(!silent() && !app.speaking);
    const auto &event=app.game.events.back();
    CHECK(valid(event) && event.take==1 && event.tone==1);
}
// Optionally print a stereo comparison via the production mixer. The first
// pass is a level-matched studio reference with only resampling and master.
void audition(Mixer &m,const string &folder,const string &dest) {
    CHECK(m.readLines(folder+"dialogue.dcv"));
    CHECK(!m.readLines(folder+"folio.bin"));
    for(size_t i=0;i<m.lines.size();++i) {
        const auto &line=m.lines[i];
        CHECK(line.size()==size_t(takes[i].samples));
        float peak=0,energy=0,change=0;
        Vocal v{covers[i/3]};
        for(auto x:line) {
            float y=v.performance(x);
            v.performance(x);
            CHECK(std::isfinite(y) && std::abs(y)<1.4f);
            peak=std::max(peak,std::abs(x));
            energy+=x*x;
            change+=(y-x)*(y-x);
        }
        CHECK(peak>.1f && peak<=1 && energy>.00018f*line.size() && change>.004f*energy);
    }
    std::ofstream file;
    if(!dest.empty())file.open(dest,std::ios::binary);
    m.environment=0;
    double energy[7]{};
    for(int i=0;i<7;++i) {
        m.voices={};
        m.reverb={};
        Actor ear{};
        // Compare both shutters at Switch House. The north door shares
        // a loading bay with another open threshold, the south is isolated.
        const int gate=i>=5?0:1;
        const auto &portals=trial::layout(0).thresholds;
        auto t=std::find_if(portals.begin(),portals.end(),[gate](auto &door){return door.gate==gate;});
        CHECK(t!=portals.end());
        auto inside=t->at-t->out*1.2f;
        ear.pos=i==1?world({}).spawns[0]:i==2?inside:t->at+t->out*1.2f;
        WorldState bits((i==3 || i==5)?1<<gate:0);
        Event e{};
        e.kind=Sound::Dialogue;
        e.who=1;
        e.volume=.87f;
        e.take=Lamp;
        e.mass=int(covers[Lamp]);
        e.tone=Challenge;
        e.pos=i==1?ear.pos+Vec{2,-2}:i==2?inside+Vec{.53f,.34f}:inside;
        ear.yaw=i>=3?std::atan2(-t->out.x,t->out.z):0;
        if(i>=3)CHECK(acoustics(ear.pos,ear.yaw,e.pos,bits).count==(i==6?2:1));
        auto &samples=m.sampleFor(e);
        CHECK(!samples.empty());
        if(i==0)m.play(samples,{0,.88f,17000,0},1,.5f);
        else m.sound(e,ear,0,bits);
        int early=0;
        for(const auto &v:m.voices)if(v.data && v.reflection)++early;
        CHECK(i==2 ? early>=2 : early==0);
        const int length=int(2*samples.size()+m.hz*.66f);
        double side[2]{};
        float wave[1024];
        for(int n=0;n<length;n+=512) {
            int count=2*std::min(length-n,512);
            m.mix(wave,count/2);
            for(int k=0;k<count;++k) {
                const float y=wave[k];
                CHECK(std::isfinite(y) && std::abs(y)<1);
                side[k&1]+=y*y;
                if(!dest.empty()) {
                    int16_t s=int16_t(std::clamp(1.8f*y,-1.f,1.f)*32767);
                    file.write(reinterpret_cast<const char*>(&s),2);
                }
            }
        }
        if(i==1 || i==2)CHECK(side[1]>side[0]*1.5);
        energy[i]=side[0]+side[1];
        CHECK(energy[i]>1);
        std::cout<<i<<" reflections "<<early<<" energy "<<energy[i]<<"\n";
    }
    CHECK(energy[3]>4*energy[4]);
    CHECK(energy[5]>energy[6] && energy[6]>energy[4]);
    CHECK(dest.empty() || file.good());
}
}
int main(int argc,char **argv)try {
    CHECK(argc>=2);
    characters();
    responses();
    App app(1986,argv[1]);
    controls(app);
    lostTake(app.audio.mixer);
    audition(app.audio.mixer,argv[1],argc>2?argv[2]:"");
    return 0;
} catch(const std::exception &x) {
    std::cerr<<x.what()<<'\n';
    return 1;
}
