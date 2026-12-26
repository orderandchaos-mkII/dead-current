#include "benchmark.hpp"
#include "navigation.hpp"
#include <chrono>
#include <iostream>
#include <memory>
namespace dc {
// Headless validation exercises the very same decoder as the mixer,
// including when the executable is launched from inside a Finder bundle.
static int voiceCheck() {
    const auto *base=SDL_GetBasePath();
    if (!base) throw std::runtime_error(SDL_GetError());
    const string directory=string(base)+"assets/";
    auto cast=dialogue::readLibrary(directory+"cast.dcv");
    Mixer mixer(directory,false);
    for (const auto &clip:mixer.commands)
        if (std::none_of(clip.begin(),clip.end(),[](int x){return std::abs(x-128)>10;}))
            throw std::runtime_error("Missing or silent patrol performance in "+directory);
    for (const auto &clip:mixer.phoneBank)
        if (clip.empty())throw std::runtime_error("Missing telephone audio in "+directory);
    std::cout<<mixer.commands.size()<<" patrol recordings, "<<mixer.phoneBank.size()<<" telephone clips\n";
    if (!cast) {
        for (const auto &clip:mixer.lines) if (clip.empty())
            throw std::runtime_error("Missing voice wheel performances in "+directory);
        std::cout<<mixer.lines.size()<<" voice wheel recordings in "<<directory<<"dialogue.dcv\n";
        return 0;
    }
    size_t frames=0,mouth=0;
    array<int,dialogue::roles> n{};
    for (const auto &entry:cast->entries) {
        auto pcm=cast->decode(entry.key);
        if (!pcm || pcm->size()!=entry.samples ||
            std::none_of(pcm->begin(),pcm->end(),[](float x){ return std::abs(x)>.003f; }))
            throw std::runtime_error("Bad or silent recording "+entry.id);
        frames+=pcm->size();
        n[entry.role]++;
        mouth+=entry.mouth;
    }
    std::cout<<cast->entries.size()<<" decoded recordings in "<<directory<<"cast.dcv\n"
             <<frames<<" mono samples at "<<dialogue::rate<<" Hz, "<<mouth<<" Undertide screams.\n"
             <<"Bank CRC "<<cast->fingerprint<<" | lines by role";
    for (auto count:n) std::cout<<" "<<count;
    std::cout<<"\n";
    return 0;
}
static int play(string host, int port, bool solo, int quality, bool noFlash, bool bench, bool night, int area,
                bool logVoices, bool playLive, bool walkLive, bool playHere) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO))
        throw std::runtime_error(SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
#ifdef __APPLE__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
    auto window = SDL_CreateWindow(mapSize::trial?"Dead Current  /  District Playtest":"Dead Current", 1280, 720,
                                   SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    if (!window)
        throw std::runtime_error(SDL_GetError());
    SDL_SetWindowMinimumSize(window, 960, 540);
    SDL_SetWindowAspectRatio(window, 1.5f, 2.4f);
    auto ctx = SDL_GL_CreateContext(window);
    if (!ctx)
        throw std::runtime_error(SDL_GetError());
    SDL_GL_SetSwapInterval(1);
    {
        const auto assets=string(SDL_GetBasePath())+"assets/";
        App app(bench ? 1986u : std::random_device{}(),assets);
        app.logVoices=logVoices;
        app.game.night = night;
        app.game.selectDistrict(area);
        app.window = window;
        app.online = !solo;
        app.scene.init(assets);
        app.ui.init(assets);
#ifdef DC_FULL_DISTRICTS
        if (!bench && (playLive || walkLive)) app.initLiveHotReload(assets);
#endif
        if (!bench) app.settings.load(app);
        if (quality >= 0) app.v.quality = quality;
        if (noFlash) app.v.lightning = false;
        if (bench)
            benchmark(app);
        else {
            app.audio.start();
            if (!app.audio.out)
                std::cerr << "Audio unavailable: " << SDL_GetError() << "\n";
            if (!solo)
                app.net.join(host, uint16_t(port),app.game.cast.get());
            else
                app.load();
#ifdef DC_FULL_DISTRICTS
            if (solo && (playLive || walkLive)) {
                app.enterLivePlay(walkLive, playHere);
            }
#endif
#ifdef DC_DISTRICT_TRIAL
            app.show(Briefing);
#endif
            uint64_t before = SDL_GetTicksNS();
            while (app.running) {
                uint64_t now = SDL_GetTicksNS();
                float dt = float(now - before) * 1e-9f;
                before = now;
                app.timings.push_back(dt * 1000);
                app.elapsed += dt;
                if (app.elapsed >= 1) {
                    auto &times = app.timings;
                    std::sort(times.begin(), times.end());
                    app.fps = times.size() / app.elapsed;
                    app.p95 = times[size_t(.95 * times.size())];
                    app.elapsed = 0;
                    times.clear();
                }
                int w, h;
                SDL_GetWindowSizeInPixels(window, &w, &h);
                app.ui.w = 720.f * std::max(1, w) / std::max(1, h);
                SDL_Event e;
                while (SDL_PollEvent(&e))
                    app.event(e);
                app.update(std::min(.2f, dt));
                if (w <= 0 || h <= 0 || SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) {
                    SDL_Delay(12);
                    continue;
                }
                auto saved = app.game.a;
                if (app.online && app.alive) {
                    if (app.net.prediction.valid) {
                        app.me() = app.net.prediction.actor;
                        app.me().swing=app.net.prediction.viewSwing();
                    }
                    float t = clamp(float(app.net.since * 30), 0.f, 1.f);
                    for (int i = 0; i < actors; i++)
                        if (i != app.id || app.game.a[i].fall.active()) {
                            auto &a = app.game.a[i];
                            auto &prev = app.net.previous[i];
                            if (prev.hp > 0 && dist(a.pos, prev.pos) < 3) {
                                if(a.fall.active() && (!prev.fall.active() || a.fall.wall!=prev.fall.wall))continue;
                                // A dropped snapshot can put the two legal
                                // endpoints on opposite sides of a corner.
                                // Never draw a straight shortcut through it.
                                if(a.faction==2) {
                                    if(prev.faction!=2 || prev.visitor()!=a.visitor() ||
                                       (!a.named() && hollow(prev)!=hollow(a)))continue;
                                    const auto bits=app.game.bits;
                                    const auto hull=nav::body(a);
                                    if(a.leap || prev.leap) {
                                        if(!nav::leapClear(prev.pos,a.pos,prev.floor(bits)+prev.jump,
                                                           a.floor(bits)+a.jump,bits,hull))continue;
                                    } else if(!nav::horrorWalk(prev.pos,a.pos,bits,
                                                hull.lifted(std::max(a.jump,prev.jump))))continue;
                                }
                                a.pos = prev.pos + (a.pos - prev.pos) * t;
                                a.deck=prev.deck+(a.deck-prev.deck)*t;
                                if(a.fall.active()) {
                                    a.fall.interpolate(prev.fall,t);
                                    a.yaw=prev.yaw+t*std::remainder(a.yaw-prev.yaw,2*pi);
                                    a.jump=prev.jump+(a.jump-prev.jump)*t;
                                }
                                if(a.faction!=2 && !a.fall.active() && !prev.fall.active()) {
                                    // Elevation can transfer from jump to deck on
                                    // landing. Interpolate both on the same clock.
                                    a.jump=prev.jump+(a.jump-prev.jump)*t;
                                    if(a.vault.active() && prev.vault.active() &&
                                       a.vault.frame>prev.vault.frame && a.vault.frame-prev.vault.frame<=6)
                                        a.vault.frame=uint8_t(prev.vault.frame+t*(a.vault.frame-prev.vault.frame)+.5f);
                                }
                                // Smooth the intervening 60 Hz poses. Deliver a
                                // confirmed impact alongside its sound immediately.
                                if(i<clients && a.swing.frame && !a.swing.contact &&
                                   prev.swing.grip==a.swing.grip && prev.swing.frame<a.swing.frame &&
                                   a.swing.frame-prev.swing.frame<=4)
                                    a.swing.frame=uint8_t(prev.swing.frame+t*(a.swing.frame-prev.swing.frame)+.5f);
                                if (prev.faction==2 && a.faction==2) {
                                    if(a.leap && prev.leap && a.leap>prev.leap && a.leap-prev.leap<=6)
                                        a.leap=uint8_t(prev.leap+t*(a.leap-prev.leap)+.5f);
                                    a.jump=prev.jump+(a.jump-prev.jump)*t;
                                    a.glance=int8_t(prev.glance+t*(a.glance-prev.glance));
                                    // Kiln uses the gaze byte for two different clocks.
                                    // Never tween a stride into a strike or restart
                                    // the landing halfway through a snapshot.
                                    if(a.visitor()!=Visitor::Kiln ||
                                       (prev.visitor()==Visitor::Kiln && prev.action()==a.action()))
                                        a.focusHeight=int8_t(prev.focusHeight+t*(a.focusHeight-prev.focusHeight));
                                    if (prev.action()==a.action())
                                        a.animate(a.action(),prev.progress()+(a.progress()-prev.progress())*t);
                                }
                                if (prev.braced && a.braced) {
                                    a.duck=prev.duck+(a.duck-prev.duck)*t;
                                    a.lean=prev.lean+(a.lean-prev.lean)*t;
                                    a.pitch=prev.pitch+(a.pitch-prev.pitch)*t;
                                }
                                if ((prev.creeping() && a.creeping()) || (prev.faction==2 && a.faction==2) ||
                                    (prev.braced && a.braced)) {
                                    const int steps=(int(a.stride)-prev.stride+64)&63;
                                    if (steps<32) a.stride=uint8_t((prev.stride+int(t*steps+.5f))&63);
                                    a.yaw=prev.yaw+t*std::remainder(a.yaw-prev.yaw,2*pi);
                                }
                            }
                        }
                }
                app.scene.render(app.game, app.id, app.v, w, h);
                app.game.a = saved;
                app.draw();
                SDL_GL_SwapWindow(window);
                if (int cap = app.alive ? app.settings.frameLimit : 30) {
                    uint64_t target = 1000000000ULL / cap, delta = SDL_GetTicksNS() - now;
                    if (delta < target)
                        SDL_DelayNS(target - delta);
                }
            }
            app.save();
            app.settings.save(app);
        }
    }
    SDL_GL_DestroyContext(ctx);
    SDL_DestroyWindow(window);
    return 0;
}
} // namespace dc
int main(int argc, char **argv) {
    try {
        bool server = false, solo = true, noFlash = false, bench = false, night = false;
        bool logVoices=false, playLive=false, walkLive=false, playHere=false;
        std::string host;
        int port = 29786, quality = -1, area = 0;
        for (int i = 1; i < argc; i++) {
            std::string arg = argv[i];
            if (arg == "--voice-check") return dc::voiceCheck();
            if (arg == "--voice-log") {logVoices=true;continue;}
            if (arg == "--play-live") {playLive=true; area=2; continue;}
            if (arg == "--walk-live") {walkLive=true; area=2; continue;}
            if (arg == "--play-here") {playHere=true; continue;}
            if (arg == "--map" && i + 1 < argc) {
                std::string map = argv[++i];
                if (map == "switchyard")
                    area = 0;
                else if (map == "breakwater")
                    area = 1;
                else if (map == "meridian-ward" || map == "meridian")
                    area = 2;
#ifdef DC_HIGHCROSS
                else if (map == "highcross")
                    area = 3;
#endif
#ifdef DC_BLACKPINE
                else if (map == "blackpine" || map == "blackpine-works")
                    area = 4;
#endif
                else
                    throw std::runtime_error("Unknown district for this build: " + map);
            } else if (arg == "--night")
                night = true;
            else if (arg == "--benchmark")
                bench = true;
            else if (arg == "--server")
                server = true;
            else if (arg == "--connect" && i + 1 < argc) {
                solo = false;
                host = argv[++i];
            } else if (arg == "--port" && i + 1 < argc)
                port = std::stoi(argv[++i]);
            else if (arg == "--eco")
                quality = dc::View::Eco;
            else if (arg == "--low")
                quality = dc::View::Low;
            else if (arg == "--high")
                quality = dc::View::High;
            else if (arg == "--ultra")
                quality = dc::View::Ultra;
            else if (arg == "--no-flash")
                noFlash = true;
            else {
                std::cout << "dead-current [--server | --connect HOST | --benchmark] [--port 29786] [--eco "
                             "| --low | --high | --ultra] [--map switchyard|breakwater|meridian"
#ifdef DC_HIGHCROSS
                             "|highcross"
#endif
#ifdef DC_BLACKPINE
                             "|blackpine"
#endif
                             "] [--night] [--no-flash] [--voice-log] [--voice-check]\n";
                return arg == "--help" ? 0 : 1;
            }
        }
        if (int(server) + int(!solo) + int(bench) > 1)
            throw std::runtime_error("Choose one launch mode");
        if (port < 1 || port > 65535)
            throw std::runtime_error("Port out of range");
        if(dc::mapSize::trial && (server || !solo))
            throw std::runtime_error("District playtests use a private offline profile.");
        if (server || !solo) {
            if (enet_initialize())
                throw std::runtime_error("ENet unavailable");
            std::atexit(enet_deinitialize);
        }
        if (server)
            dc::serve(uint16_t(port), night, area);
        int result = dc::play(host, port, solo, quality, noFlash, bench, night, area, logVoices, playLive, walkLive, playHere);
        SDL_Quit();
        return result;
    } catch (const std::exception &e) {
        std::cerr << "Dead Current: " << e.what() << "\n";
        return 1;
    }
}
