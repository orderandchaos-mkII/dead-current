// SDL-compatible input, display and audio boundaries for a solo browser raid.
// The main loop is owned by requestAnimationFrame. No sockets or voice capture.
#include "app.hpp"
#include "asset_error.hpp"
#include <memory>

#define WEB(name) extern "C" __attribute__((export_name(#name)))

namespace {
using namespace dc;
App *game=nullptr;
bool keys[SDL_SCANCODE_COUNT]{};
SDL_Keymod mods=SDL_KMOD_NONE;
int width=1280,height=720;
std::array<float,2*2048> samples{};
}

namespace dc {
Client::~Client() = default;
void Client::command(Command) {}
void Client::poll(Game &, Audio &) {}
void Client::sendInput(Input) {}
void Client::voice(Audio &) {}
Audio::~Audio() = default;
bool Audio::capture(bool on) { return !on; }
}

extern "C" {
const bool *SDL_GetKeyboardState(int *n) { if(n) *n=SDL_SCANCODE_COUNT; return keys; }
SDL_Keymod SDL_GetModState() { return mods; }
// The mixer and game run sequentially on the browser main thread.
bool SDL_LockAudioStream(SDL_AudioStream *) { return true; }
bool SDL_UnlockAudioStream(SDL_AudioStream *) { return true; }
char *SDL_GetPrefPath(const char*,const char*) { return nullptr; }
void SDL_free(void *p) { free(p); }
}

WEB(dcResize) void dcResize(int w,int h) {
    width=std::max(1,w);
    height=std::max(1,h);
    if (game) game->ui.w=720.f * width / height;
}
#ifdef DC_ATMOSPHERE_LAB
// Layer selection and counters exist only in the local timing harness.
static int selectedLayers=dc::atmosphere::All;
WEB(dcLab) void dcLab(int mask){selectedLayers=mask&dc::atmosphere::All;}
WEB(dcPlumes) int dcPlumes(){return game->scene.airFx.emitted;}
WEB(dcWakes) int dcWakes(){return game->scene.airFx.wakes;}
// Isolated WebGL regression views. These are the same two cameras as
// panel and dayrain in tools/atmosphere/probe.cpp. No profile is saved.
WEB(dcSurface) int dcSurface(bool panel,int frame){
    using namespace dc;
    if(!game || game->page!=Raid || game->game.bits.district!=4 || frame<0 || frame>1000)return -1;
    auto &app=*game;
    auto &g=app.game;
    auto &me=g.a[0];
    auto &p=g.p[0];
    auto &r=app.scene;
    g.time=frame+1;
    g.bits.weatherSeed=24;
    g.bits.doors&=~1;
    const int slide=panel?std::max(0,14-std::abs(frame-14)):0;
    g.bits.position(0,slide);
    me.pos=panel?Vec{80.5f,-135.67f}:Vec{-40.23f,356.21f};
    me.deck=0;
    p.gear.worn[Head-Head]=Visor;
    // The pale Courier cuff on the two-handed pistol pose exposed the
    // forearm end at the bottom of the view, especially on dark roads.
    me.outfit.set(wear::Coat,wear::Courier,wear::Pearl);
    p.gear.active=Holster;
    auto &k=p.gear.arms[Holster];
    k={Kite};
    k.charge=k.capacity();
    for(int i=1;i<actors;i++)g.a[i].hp=0;
    View v;
    v.quality=View::Medium;
    v.menu=false;
    me.yaw=v.yaw=panel?3.14159f:.52f;
    me.pitch=v.pitch=panel?-.173f:.115f;
    r.airFx.directed=true;
    r.airFx.seconds=v.time=frame*tick;
    r.updateEffects(g,tick,0);
    r.render(g,0,v,width,height);
    return int(r.airFx.wet);
}
#endif
WEB(dcInit) void dcInit(unsigned seed,int w,int h,bool sound) {
    using namespace dc;
    if(game) assetError("Game already running");
    const string assets="assets/";
    game=new App(seed,assets);
#ifdef DC_ATMOSPHERE_LAB
    game->scene.airFx.layers=selectedLayers;
#endif
    dcResize(w,h);
    game->scene.init(assets);
    game->ui.init(assets);
    if (sound) game->audio.out=reinterpret_cast<SDL_AudioStream *>(&game->audio);
    game->settings.load(*game,"preferences.ini");
    game->loadProfile("profile.bin");
}
// A district link can preselect the briefing, but cannot move a live raid.
WEB(dcChooseMap) bool dcChooseMap(int area) {
    return game && !game->alive && game->game.selectDistrict(area);
}
WEB(dcKey) void dcKey(int code,bool down,bool repeat,int modifiers) {
    if (code<=0 || code>=SDL_SCANCODE_COUNT) return;
    SDL_Event e{};
    e.type=down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.scancode=SDL_Scancode(code);
    e.key.mod=mods=SDL_Keymod(modifiers);
    keys[code]=down;
    e.key.repeat=repeat;
    game->event(e);
}
WEB(dcFocus) void dcFocus(bool focused) {
    if (!focused) {
        std::fill(std::begin(keys),std::end(keys),false);
        mods=SDL_KMOD_NONE;
        game->click=false;
    }
    SDL_Event e{};
    e.type=focused ? SDL_EVENT_WINDOW_FOCUS_GAINED : SDL_EVENT_WINDOW_FOCUS_LOST;
    game->event(e);
}
WEB(dcPointer) void dcPointer(float u,float v,float dx,float dy,int button,bool down,int modifiers,int clicks) {
    SDL_Event e{};
    float x=u*int(game->ui.w), y=v*game->ui.h;
    game->modifiers=mods=SDL_Keymod(modifiers);
    if (button==0) {
        e.type=SDL_EVENT_MOUSE_MOTION;
        e.motion.x=x; e.motion.y=y;
        e.motion.xrel=dx; e.motion.yrel=dy;
    } else {
        e.type=down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button=button;
        e.button.clicks=uint8_t(std::clamp(clicks,0,255));
        e.button.x=x; e.button.y=y;
    }
    game->event(e);
}
WEB(dcWheel) void dcWheel(float delta) {
    SDL_Event e{};
    e.type=SDL_EVENT_MOUSE_WHEEL;
    e.wheel.y=delta;
    game->event(e);
}
WEB(dcPage) int dcPage() { return game->running ? int(game->page) : -1; }
WEB(dcLimit) int dcLimit() { return game->alive ? game->settings.frameLimit : 30; }
WEB(dcStep) void dcStep(float dt) {
    auto &app=*game;
    app.timings.push_back(dt*1000);
    app.elapsed+=dt;
    if (app.elapsed>=1) {
        auto &times=app.timings;
        std::sort(times.begin(),times.end(),[](float a,float b){return a<b;});
        app.fps=times.size()/app.elapsed;
        app.p95=times[size_t(.95*times.size())];
        app.elapsed=0;
        times.clear();
    }
    app.update(std::min(.2f,dt));
    app.scene.render(app.game,app.id,app.v,width,height);
    app.draw();
}
WEB(dcMix) const float *dcMix(int frames) {
    if (frames<1 || frames>int(samples.size()/2)) return nullptr;
    game->audio.mixer.mix(samples.data(),frames);
    return samples.data();
}
WEB(dcSave) void dcSave() {
    if (!game) return;
    game->save();
    game->settings.save(*game);
}
