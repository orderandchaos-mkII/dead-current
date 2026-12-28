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
    wear::Outfit look;
    CHECK(wearing(look,None)==Cover::Respirator);
    look.uncover();
    CHECK(wearing(look,None)==Cover::Open);
    CHECK(wearing(look,Shell)==Cover::Helmet && wearing(look,Visor)==Cover::Pressure);
    look.set(wear::Mask,wear::Dock);
    CHECK(wearing(look,Shell)==Cover::Respirator);
    look.set(wear::Mask,wear::Signal);
    CHECK(wearing(look,None)==Cover::Cloth);
    for(int role=0;role<raiderCount;role++) {
        Game host;
        CHECK(!host.command(0,{Action::Speak,0}));
        CHECK(!host.command(0,{Action::Dress,raiderCount}));
        CHECK(!host.command(0,{Action::Dress,-1}));
        Profile before=host.user[0];
        CHECK(host.command(0,{Action::Dress,role}));
        auto &u=host.user[0];
        CHECK(u.wardrobe.voice==role && before.stash==u.stash && before.gear.contents()==u.gear.contents()
              && before.xp==u.xp && before.stash[Credits]==u.stash[Credits]);
        std::stringstream stream;
        Profile restored;
        CHECK(writeProfile(stream,u) && readProfile(stream,restored) && restored.wardrobe.voice==role);
        CHECK(host.command(0,{Action::Deploy}));
        CHECK(!host.command(0,{Action::Dress,0}));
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
    g.bots[listener].response=Bot::Response::Check;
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
    CHECK(app.page==Closet && app.fitting.part==App::Fitting::Voice);
    key(SDL_SCANCODE_LEFT);
    key(SDL_SCANCODE_3);
    CHECK(app.fitting.voice==4 && app.sounding==2);
    key(SDL_SCANCODE_ESCAPE);
    CHECK(app.page==Base && app.user().wardrobe.voice==0);
    app.show(Briefing);
    key(SDL_SCANCODE_R);
    key(SDL_SCANCODE_RIGHT);
    key(SDL_SCANCODE_RETURN);
    CHECK(app.page==Briefing && app.user().wardrobe.voice==1);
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
void patrol(Mixer &m,const string &folder) {
    CHECK(m.readCommands(folder+"patrol.dcv"));
    CHECK(!m.readCommands(folder+"telephone.dcl"));
    Event e{};
    e.kind=Sound::Dialogue;
    e.volume=1;
    int checked=0;
    for (int role=Runner;role<roles;++role) {
        e.take=uint8_t(role);
        e.who=role==Runner?0:role<Veteran?firstScav:clients;
        e.mass=uint8_t(covers[role]);
        for (int call=1;call<=limitFor(role);++call) {
            e.bearing=uint8_t(call);
            e.tone=toneFor(Bark(call));
            CHECK(valid(e));
            auto pcm=m.fieldClip(e);
            CHECK(pcm && pcm->size()==size_t(dialogue::orders[checked].samples));
            CHECK(m.fieldClip(e)==pcm && &dialogue::take(e)==&dialogue::orders[checked]);
            CHECK(orderIndex(role,call)==checked++);
            float peak=0;
            for (auto x:*pcm)peak=std::max(peak,std::abs(x));
            CHECK(peak>.1f && peak<=1.f);
        }
        e.bearing=uint8_t(limitFor(role)+1);
        CHECK(!valid(e) && !m.fieldClip(e));
    }
    CHECK(checked==int(m.commands.size()));
    e.take=Veteran;
    e.bearing=uint8_t(Bark::Ack);
    e.tone=toneFor(Bark::Ack);
    e.who=clients;
    e.pos={0,76};
    Actor listener{};
    listener.pos={0,72};
    m.voices={};
    m.line(e,listener,0,{});
    bool playing=false;
    for(const auto &v:m.voices)if(v.data && v.performer==clients) {
        CHECK(v.held && v.held->size()==size_t(dialogue::orders[orderIndex(e.take,e.bearing)].samples));
        playing=true;
    }
    CHECK(playing);
    m.voices={};
    e.who=0;
    CHECK(!valid(e));
    e.take=Lamp;
    e.bearing=uint8_t(Bark::Grab);
    e.tone=Panic;
    e.swallowed=1;
    CHECK(valid(e));
    e.recording=1;
    CHECK(!valid(e));
    e.recording=0;
    e.bearing=255;
    CHECK(!valid(e));
}

// Put the listener just inside an actual street shutter. Isolate the
// direct report from its returns and from a second gun at the same post.
void overlappingSpeech(Mixer &m) {
    const auto &entries=trial::layout(mapSize::first).thresholds;
    auto it=std::find_if(entries.begin(),entries.end(),[](const auto &d){return d.gate==0;});
    CHECK(it!=entries.end());
    Actor ear{};
    ear.pos=it->at-it->out*.86f;
    Event call{};
    call.kind=Sound::Dialogue;
    call.pos=it->at+it->out*.86f;
    call.who=clients;
    call.volume=.87f;
    call.take=Rookie;
    call.mass=uint8_t(covers[Rookie]);
    call.bearing=uint8_t(Bark::Rasp);
    call.tone=toneFor(Bark::Rasp);
    CHECK(valid(call));
    auto listen=[&](int shooter,bool talking,bool open,bool suppressed=false) {
        WorldState bits{};
        if(open)bits=WorldState{1};
        m.voices={};
        if(talking)m.sound(call,ear,0,bits);
        Event shot{};
        shot.kind=Sound::Pulse;
        shot.who=shooter;
        shot.tone=1;
        shot.volume=1;
        shot.pos=call.pos;
        shot.timbre=suppressed?4:0;
        m.sound(shot,ear,0,bits);
        for(const auto &v:m.voices)if(v.data && v.shot.field && v.reflection)
            CHECK(v.shot.stress==0);
        for(const auto &v:m.voices)if(v.data && v.shot.shooter==shooter)return v.shot.stress;
        throw std::runtime_error("Missing direct report");
    };
    CHECK(listen(clients,true,true)<-.2f);
    CHECK(listen(clients,false,true)==0);
    CHECK(listen(clients,true,false)==0);
    CHECK(listen(clients,true,true,true)==0);
    CHECK(listen(clients+1,true,true)==0);
    CHECK(listen(0,true,true)==0);
    m.voices={};
}

void proximitySpeech(Audio &audio) {
    auto &m=audio.mixer;
    const auto &entries=trial::layout(mapSize::first).thresholds;
    auto gate=std::find_if(entries.begin(),entries.end(),[](const auto &d){return d.gate==3;});
    CHECK(gate!=entries.end());
    Actor ear{};
    ear.pos=gate->at-gate->out*1.5f;
    const Vec source=gate->at+gate->out*1.5f;
    const auto paths=acoustics(ear.pos,ear.yaw,source,{});
    CHECK(paths.count==2 && paths.route[1].delay>paths.route[0].delay);
    const auto &pcm=m.lines[0];
    constexpr int frame=Mixer::speechFrame, packets=20;
    CHECK(pcm.size()>=packets*frame);
    const float environment=m.environment;
    m.environment=0;
    auto render=[&](int batch) {
        m.voices={};m.microphone={};m.reverb={};
        vector<float> stereo(2*(packets+3)*frame);
        for (int i=0;i<packets;i+=batch) {
            for (int j=0;j<batch;++j)
                m.talk(1,source,ear,{},pcm.data()+(i+j)*frame,Cover::Helmet);
            int active=0;
            for (const auto &v:m.voices) if (v.data && v.owner==1) {
                const int path=v.data==&m.speech[1][0] ? 0 : 1;
                const int delay=int(std::round(paths.route[path].delay*m.hz));
                CHECK(int(v.data->size())-int(v.cursor)==delay+(batch+2)*frame);
                ++active;
            }
            CHECK(active==2);
            m.mix(stereo.data()+2*i*frame,batch*frame);
        }
        m.mix(stereo.data()+2*packets*frame,3*frame);
        CHECK(std::any_of(stereo.begin(),stereo.end(),[](float v){return std::abs(v)>.001f;}));
        return stereo;
    };
    // Identical stereo samples across single and batched deliveries, including
    // filter and interaural history when a queue is compacted mid-word.
    const auto singles=render(1);
    CHECK(singles==render(4));
    for (int i=1;i<clients;++i)
        for (int j=0;j<4;++j) m.talk(i,source,ear,{},pcm.data()+j*frame,Cover::Cloth);
    CHECK(std::count_if(m.voices.begin(),m.voices.end(),[](auto &v){return v.data;})==2*(clients-1));
    const auto saved=m.speech[1][0];
    for (int j=0;j<30;++j) m.talk(1,source,ear,{},pcm.data());
    CHECK(m.speech[1][0].size()<=Mixer::speechBacklog+frame);
    CHECK(std::equal(saved.begin(),saved.end(),m.speech[1][0].begin()));
    CHECK(m.reverb.tank[RoomTail::Speech].active>0);
    auto *effect=m.play(pcm,{0,1,17000,0},1);
    audio.setChatMuted(true);
    CHECK(effect && effect->data==&pcm);
    CHECK(!m.reverb.tank[RoomTail::Speech].active);
    for (const auto &v:m.voices) CHECK(!v.data || v.owner<0);
    audio.setChatMuted(false);
    auto lift=[&](bool open,int shooter,bool suppressed) {
        m.voices={};m.nearbyShot={};
        WorldState bits{uint16_t(open<<gate->gate)};
        Event shot{};
        shot.kind=Sound::Pulse;
        shot.who=shooter;
        shot.volume=1;
        shot.pos=source;
        shot.timbre=suppressed?4:0;
        m.sound(shot,ear,0,bits);
        for (int j=0;j<4;++j) m.talk(1,source,ear,bits,pcm.data()+j*frame);
        vector<float> output(6*frame);
        m.mix(output.data(),3*frame);
        for (const auto &v:m.voices) if(v.data==&m.speech[1][0]) return v.speechLift;
        throw std::runtime_error("Missing speech path");
    };
    CHECK(lift(true,1,false)>.5f);
    CHECK(lift(false,1,false)==0);
    CHECK(lift(true,1,true)==0);
    CHECK(lift(true,0,false)==0);
    m.voices={};m.reverb={};m.nearbyShot={};m.environment=environment;
}

void reviewBank(Mixer &m,const string &bank) {
    const auto prior=m.cast;
    m.cast=readLibrary(bank);
    CHECK(m.cast && m.cast->entries.size()==std::size(takes)+std::size(dialogue::orders));
    for (int role=Runner;role<roles;++role) {
        for (int tone=Quiet;tone<=Panic;++tone) {
            CHECK(m.cast->count(role,tone)==1);
            CHECK(m.cast->wheel(role,tone)->words==take(role,tone).words);
        }
        for (int call=1;call<=limitFor(role);++call) {
            const auto *item=m.cast->action(role,call);
            const auto &publicTake=dialogue::orders[orderIndex(role,call)];
            CHECK(item && item->words==publicTake.words && int(item->samples)==publicTake.samples);
            Event e{};
            e.kind=Sound::Dialogue;
            e.volume=1;
            e.take=uint8_t(role);
            e.who=role==Runner?0:role<Veteran?firstScav:clients;
            e.bearing=uint8_t(call);
            e.tone=toneFor(Bark(call));
            CHECK(m.cast->accepts(e));
            auto pcm=m.fieldClip(e);
            CHECK(pcm && pcm->size()==item->samples);
        }
    }
    m.cast=prior;
}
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
        // Compare a shutter with an alternative path via a loading bay
        // against an isolated one. Use the same listener offset at each.
        const int gate=i>=5?3:0;
        const auto &portals=trial::layout(mapSize::first).thresholds;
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
    patrol(app.audio.mixer,argv[1]);
    overlappingSpeech(app.audio.mixer);
    proximitySpeech(app.audio);
    const bool review=argc==4 && string(argv[2])=="--compare";
    if(review)reviewBank(app.audio.mixer,argv[3]);
    audition(app.audio.mixer,argv[1],argc>2 && !review?argv[2]:"");
    return 0;
} catch(const std::exception &x) {
    std::cerr<<x.what()<<'\n';
    return 1;
}
