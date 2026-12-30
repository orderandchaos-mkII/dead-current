#include "app.hpp"
#include <cctype>
#include <cerrno>
#include <charconv>
#include <cstdio>
#include <fstream>

namespace dc {
namespace {
using std::to_string;
using WindowSize = std::pair<int, int>;
using P = Preferences;
constexpr auto &renderLevels = View::presets;
constexpr const char *qualityHints[] = {
    "Lowest power use. Simple rain and lighting, with a smaller scene buffer.",
    "Lightweight effects and rain. Designed for integrated graphics.",
    "Dynamic shadows, ground mist and smooth ink edges. A good starting point for handhelds.",
    "Adds detailed surfaces, street fittings and equipment, with sharper textures at an angle.",
    "Finer shadows, richer light in fog and wet reflections. Supersampling is optional.",
    "Maximum detail and the finest shadows. Turn off supersampling to reduce GPU load."
};
static_assert(std::size(renderLevels) == std::size(qualityHints));
enum Row {
    Mode,
    Resolution,
    Quality,
    Supersampling,
    VSync,
    Cap,
    Film,
    Outlines,
    Flashes,
    Stats,
    CameraBob,
    Master,
    Effects,
    Weather,
    Chat,
    Mute,
    MuteChat,
    Look,
    Invert,
    ArmSway,
    Rows
};
struct Option {
    const char *key, *name, *description;
    int P::*field;
    int low = 0, high = 1;
};
constexpr Option options[] = {
    {"fullscreen", "Display mode", "Fullscreen uses your desktop resolution. F11 switches modes in game.",
     &P::fullscreen},
    {"width", "Resolution",
     "Choose a window size. Display changes revert after 15 seconds unless you confirm.", &P::width, 960,
     16384},
    {"quality", "Render quality", "",
     &P::quality, 0, int(std::size(renderLevels)) - 1},
    {"supersampling", "Supersampling",
     "Smooth fine edges with extra pixels. Turn off to save GPU time while keeping shadows and detail.",
     &P::supersampling},
    {"vsync", "Vertical sync", "Sync frames to your display to reduce tearing. This can add input latency.",
     &P::vsync},
    {"cap", "Raid frame limit", "Cap frames per second to reduce graphics load. The base runs at 30 FPS.",
     &P::cap, 0, 120},
    {"film", "Film grain + bloom", "Toggle the film pass for a cleaner image. F8 switches this in game.",
     &P::film},
    {"ink", "Ink outlines", "Fine gives silhouettes a soft edge. Bold makes the lines more pronounced.",
     &P::ink, 0, 2},
    {"lightning", "Lightning and muzzle flashes",
     "Reduce lightning, muzzle flashes and light flicker. Weather volume controls thunder.", &P::lightning},
    {"stats", "Performance overlay",
     "Show frame time, scene resolution and connection latency. Toggle with P.", &P::stats},
    {"camera_bob", "Camera bob", "Set to zero to steady the view during movement.", &P::cameraBob, 0, 100},
    {"master", "Master volume", "Sets the output level of the entire mix, including incoming voices.",
     &P::master, 0, 100},
    {"effects", "Effects", "Footsteps, equipment, doors, breathing and creatures.", &P::effects, 0, 100},
    {"environment", "Weather + hum", "Rain, wind, thunder and the electrical hum of machinery.",
     &P::environment, 0, 100},
    {"voice", "Proximity chat", "Volume of nearby players in shared raids. Hold V to speak.", &P::voice, 0,
     100},
    {"mute", "Mute audio", "Silence playback. In shared raids, hold V to transmit even while muted.",
     &P::muted},
    {"mute_chat", "Mute incoming chat", "Block nearby voices in shared raids. Press N in a raid to toggle.",
     &P::muteChat},
    {"sensitivity", "Mouse sensitivity",
     "Adjust horizontal and vertical turning speed. 100% is the default.", &P::sensitivity, 10, 300},
    {"invert_y", "Invert mouse Y", "Move the mouse down to look up.", &P::invertY},
    {"arm_sway", "Arm movement", "Arm and weapon movement while walking, running and turning.",
     &P::armSway, 0, 100},
    {"height", "", "", &P::height, 540, 10922}};
static_assert(std::size(options) == Rows + 1);
constexpr int limits[] = {0, 30, 40, 45, 60, 75, 90, 120};
constexpr float timeout = 15;

bool validSize(int w, int h) {
    return w >= 960 && w <= 16384 && h >= 540 && h <= 10922 && w * 2 >= 3 * h && w * 5 <= 12 * h;
}
string sizeName(int w, int h) {
    return to_string(w) + " x " + to_string(h);
}
bool sameSize(const P &a, const P &b) {
    return a.fullscreen == b.fullscreen && a.width == b.width && a.height == b.height;
}
bool read(std::ifstream &in, P &p) {
    if (in.tellg() < 0 || in.tellg() > 4096 || !in.seekg(0))
        return false;
    string line;
    if (!std::getline(in, line) || line != "version=1")
        return false;
    std::array<bool, std::size(options)> found{};
    while (std::getline(in, line)) {
        auto sep = line.find('=');
        if (sep == string::npos)
            return false;
        auto key = line.substr(0, sep);
        auto opt =
            std::find_if(std::begin(options), std::end(options), [&](auto &s) { return key == s.key; });
        if (opt == std::end(options) || found[opt - options])
            return false;
        found[opt - options] = true;
        const char *end = line.data() + line.size();
        int value = 0;
        auto parsed = std::from_chars(line.data() + sep + 1, end, value);
        if (parsed.ec != std::errc{} || parsed.ptr != end || value < opt->low || value > opt->high)
            return false;
        p.*(opt->field) = value;
    }
    // Earlier version 1 files inherit the defaults for controls added since launch.
    found[Supersampling] = found[Outlines] = found[CameraBob] = found[ArmSway] = true;
    return in.eof() && std::all_of(found.begin(), found.end(), [](bool v) { return v; }) &&
           validSize(p.width, p.height) &&
           std::find(std::begin(limits), std::end(limits), p.cap) != std::end(limits);
}
// Avoid changing the monitor mode. SDL may negotiate a different size or deny
// the request, so check the resulting state before asking the player to keep it.
bool setDisplay(SDL_Window *window, const P &p) {
    if (!window)
        return false;
    bool full = SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN;
    if (full && p.fullscreen)
        return true;
    if (full && (!SDL_SetWindowFullscreen(window, false) || !SDL_SyncWindow(window) ||
                 (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN)))
        return false;
    // Establish the saved window bounds before entering desktop fullscreen,
    // so F11 will restore the size the player selected.
    int w, h;
    if (!SDL_GetWindowSize(window, &w, &h))
        return false;
    if (w != p.width || h != p.height) {
        if ((SDL_GetWindowFlags(window) & SDL_WINDOW_MAXIMIZED) &&
            (!SDL_RestoreWindow(window) || !SDL_SyncWindow(window)))
            return false;
        if (!SDL_SetWindowSize(window, p.width, p.height) || !SDL_SyncWindow(window) ||
            !SDL_GetWindowSize(window, &w, &h))
            return false;
    }
    if (w != p.width || h != p.height)
        return false;
    return !p.fullscreen || (SDL_SetWindowFullscreen(window, true) && SDL_SyncWindow(window) &&
                             (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
}
void mix(App &app, const P &p) {
    auto &a = app.audio;
    a.lock();
    a.mixer.master = p.master / 100.f;
    a.mixer.effects = p.effects / 100.f;
    a.mixer.environment = p.environment / 100.f;
    a.mixer.chat = p.voice / 100.f;
    a.mixer.muted = p.muted;
    a.unlock();
    a.setChatMuted(p.muteChat);
}
struct Area {
    float x, y, w, h = 43;
    float start() const { return x + w * .43f; }
    float end() const { return x + w - 72; }
};
Area area(float width, int i) {
    float w = width * .5f - 68;
    if (i < Master)
        return {52, 119.f + i * 41, w, 39};
    if (i < Look)
        return {width * .5f + 16, 119.f + (i - Master) * 45, w};
    return {width * .5f + 16, 428.f + (i - Look) * 50, w};
}
int rowAt(const App &app) {
    for (int i = 0; i < Rows; ++i) {
        auto r = area(app.ui.w, i);
        if (app.mx >= r.x && app.mx < r.x + r.w && app.my >= r.y && app.my < r.y + r.h)
            return i;
    }
    return -1;
}
bool slider(int i) {
    return (i >= Master && i <= Chat) || i == Look || i == ArmSway || i == CameraBob;
}
} // namespace

void Settings::snapshot(App &app) {
    if (app.window) {
        applied.fullscreen = bool(SDL_GetWindowFlags(app.window) & SDL_WINDOW_FULLSCREEN);
        int w, h;
        if (!applied.fullscreen && SDL_GetWindowSize(app.window, &w, &h) && validSize(w, h)) {
            applied.width = w;
            applied.height = h;
        }
    }
    int interval = 0;
    syncAvailable = app.window && SDL_GL_GetCurrentContext() && SDL_GL_GetSwapInterval(&interval);
    if (syncAvailable)
        applied.vsync = interval != 0;
    const auto level = std::find_if(std::begin(renderLevels), std::end(renderLevels),
                                    [&](auto &p) { return p.id == app.v.quality; });
    if (level != std::end(renderLevels))
        applied.quality = int(level - std::begin(renderLevels));
    applied.supersampling = app.v.supersampling;
    applied.film = app.v.film;
    applied.ink = app.v.ink;
    applied.lightning = app.v.lightning;
    applied.stats = app.showPerf;
    applied.cameraBob = int(std::lround(app.v.gait.camera * 100));
    applied.armSway = int(std::lround(app.v.gait.scale * 100));
    applied.cap = frameLimit;
    applied.sensitivity = int(std::lround(sensitivity * 100));
    applied.invertY = invertY;
    auto &a = app.audio;
    a.lock();
    applied.master = int(std::lround(a.mixer.master * 100));
    applied.effects = int(std::lround(a.mixer.effects * 100));
    applied.environment = int(std::lround(a.mixer.environment * 100));
    applied.voice = int(std::lround(a.mixer.chat * 100));
    applied.muted = a.mixer.muted;
    applied.muteChat = a.muteChat;
    a.unlock();
}

SDL_Rect Settings::displaySizes(App &app) {
    sizes.clear();
    desktopW = desktopH = 0;
    SDL_Rect usable{0, 0, 1280, 720};
    if (app.window) {
        auto id = SDL_GetDisplayForWindow(app.window);
        SDL_GetDisplayUsableBounds(id, &usable);
        int t, l, b, r;
        if (SDL_GetWindowBordersSize(app.window, &t, &l, &b, &r)) {
            usable.w -= l + r;
            usable.h -= t + b;
        }
        if (auto mode = SDL_GetDesktopDisplayMode(id)) {
            desktopW = mode->w;
            desktopH = mode->h;
        }
    }
    constexpr WindowSize presets[] = {{960, 540},   {1024, 576},  {1152, 648},  {1280, 720},  {1280, 800},
                                      {1366, 768},  {1440, 810},  {1440, 900},  {1536, 864},  {1600, 900},
                                      {1680, 1050}, {1920, 1080}, {1920, 1200}, {2048, 1152}, {2560, 1080},
                                      {2560, 1440}, {2560, 1600}, {3440, 1440}, {3840, 2160}, {5120, 2160}};
    for (auto size : presets)
        if (size.first <= usable.w && size.second <= usable.h)
            sizes.push_back(size);
    WindowSize current{applied.width, applied.height};
    if (std::find(sizes.begin(), sizes.end(), current) == sizes.end())
        sizes.insert(std::lower_bound(sizes.begin(), sizes.end(), current), current);
    return usable;
}

bool Settings::load(App &app, const string &file) {
#ifdef DC_WEB
    // A first launch has no preferences file. Seed the view before taking
    // its snapshot so first launch and Reset agree. Saved choices win below.
    app.v.quality = renderLevels[P::defaultQuality].id;
#endif
    path = file;
    if (path.empty()) {
        char *dir = SDL_GetPrefPath("Kestrel", mapSize::profile);
        if (!dir) {
            app.notify("Preferences storage unavailable");
            return false;
        }
        path = string(dir) + "preferences.ini";
        SDL_free(dir);
    }
    snapshot(app);
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in && errno == ENOENT)
        return true;
    P p;
    if (!in || !read(in, p)) {
        path.clear();
        app.notify("Preferences unavailable. Original file preserved.");
        return false;
    }
    auto usable = displaySizes(app);
    if (app.window) {
        if (p.fullscreen && !validSize(desktopW, desktopH))
            p.fullscreen = 0;
        if (p.width > usable.w || p.height > usable.h) {
            // A previous monitor may have been much larger. Keep a usable client area.
            p.width = applied.width;
            p.height = applied.height;
            for (auto size : sizes) {
                if (size.first > usable.w || size.second > usable.h)
                    continue;
                p.width = size.first;
                p.height = size.second;
            }
        }
        if (!sameSize(applied, p) && !setDisplay(app.window, p)) {
            setDisplay(app.window, applied);
            p.fullscreen = applied.fullscreen;
            p.width = applied.width;
            p.height = applied.height;
            app.notify("Saved display mode unavailable. Using current display.");
        }
    }
    draft = p;
    commit(app);
    return true;
}

bool Settings::save(App &app) {
    if (!app.running && editing)
        cancel(app);
    if (path.empty())
        return false;
    // On exit from a trial, write the last confirmed mode and pre-preview mix.
    if (!editing)
        snapshot(app);
    string tmp = path + ".tmp";
    std::ofstream out(tmp, std::ios::binary);
    out << "version=1\n";
    for (auto &s : options)
        out << s.key << '=' << applied.*(s.field) << '\n';
    out.close();
    if (!out || std::rename(tmp.c_str(), path.c_str())) {
        std::remove(tmp.c_str());
        app.notify("Could not save preferences");
        return false;
    }
    return true;
}

void Settings::open(App &app) {
    snapshot(app);
    displaySizes(app);
    draft = applied;
    editing = true;
    remaining = 0;
    focus = enabled(app, Mode) ? Mode : Quality;
    dragging = -1;
}
void Settings::defaults(App &app) {
    draft = {};
    if (!enabled(app, Mode))
        draft.fullscreen = applied.fullscreen;
    if (!syncAvailable)
        draft.vsync = applied.vsync;
    auto best = sizes.front();
    for (auto s : sizes)
        if (s.first <= draft.width && s.second <= draft.height)
            best = s;
    draft.width = app.window ? best.first : applied.width;
    draft.height = app.window ? best.second : applied.height;
    mix(app, draft);
}

WindowSize Settings::outputSize(const App &app) const {
    // The live framebuffer also covers browser canvas sizes and high DPI output.
    if (sameSize(applied, draft) && app.scene.displayWidth > 0 && app.scene.displayHeight > 0)
        return {app.scene.displayWidth, app.scene.displayHeight};
    if (draft.fullscreen && desktopW > 0 && desktopH > 0)
        return {desktopW, desktopH};
    return {draft.width, draft.height};
}

bool Settings::enabled(const App &app, int i) const {
    switch (i) {
    case Mode:
        return app.window && (draft.fullscreen || validSize(desktopW, desktopH));
    case Resolution:
        return app.window && !draft.fullscreen && sizes.size() > 1;
    case Supersampling: {
        const auto [w, h] = outputSize(app);
        return renderLevels[draft.quality].sceneWidth(w, h, app.scene.textureLimit, true) > w;
    }
    case VSync:
        return syncAvailable;
    default:
        return true;
    }
}

void Settings::adjust(App &app, int direction, bool drag) {
    if (!enabled(app, focus))
        return;
    const auto &opt = options[focus];
    int &v = draft.*(opt.field);
    if (focus == Resolution) {
        auto current = std::find(sizes.begin(), sizes.end(), WindowSize{draft.width, draft.height});
        auto n = int(sizes.size());
        auto size = sizes[(current - sizes.begin() + direction + n) % n];
        draft.width = size.first;
        draft.height = size.second;
    } else if (focus == Cap) {
        auto current = std::find(std::begin(limits), std::end(limits), v);
        constexpr int n = std::size(limits);
        v = limits[(current - limits + direction + n) % n];
    } else if (slider(focus)) {
        if (drag) {
            auto r = area(app.ui.w, focus);
            float t = clamp((app.mx - r.start()) / (r.end() - r.start()), 0.f, 1.f);
            v = opt.low + int(std::round(t * (opt.high - opt.low)));
        } else
            v = clamp(v + direction * (app.modifiers & SDL_KMOD_SHIFT ? 1 : 5), opt.low, opt.high);
    } else
        v = (v + direction + opt.high + 1) % (opt.high + 1);
    if (focus >= Master && focus <= MuteChat)
        mix(app, draft);
}

void Settings::commit(App &app) {
    if (syncAvailable && draft.vsync != applied.vsync && !SDL_GL_SetSwapInterval(draft.vsync)) {
        draft.vsync = applied.vsync;
        app.notify("Driver rejected the vertical sync change");
    }
    applied = draft;
    mix(app, applied);
    app.v.quality = renderLevels[applied.quality].id;
    app.v.supersampling = applied.supersampling;
    app.v.film = applied.film;
    app.v.ink = applied.ink;
    app.v.lightning = applied.lightning;
    if (!app.v.lightning)
        app.v.flash = 0;
    app.showPerf = applied.stats;
    app.v.gait.camera = applied.cameraBob / 100.f;
    app.v.gait.scale = applied.armSway / 100.f;
    sensitivity = applied.sensitivity / 100.f;
    invertY = applied.invertY;
    frameLimit = applied.cap;
    editing = false;
    remaining = 0;
}

void Settings::apply(App &app) {
    if (remaining > 0 && SDL_GetTicks() >= deadline) {
        app.notify("Confirmation timed out. Display restored.");
        revert(app);
        return;
    }
    if (remaining <= 0 && !sameSize(applied, draft)) {
        if (!setDisplay(app.window, draft)) {
            app.notify("Display mode unavailable. Select a smaller size.");
            revert(app);
            return;
        }
        remaining = timeout;
        deadline = SDL_GetTicks() + Uint64(timeout * 1000);
        dragging = -1;
        return;
    }
    app.message = 0;
    commit(app);
    if (path.empty())
        app.notify("Settings applied for this session");
    else if (save(app) && app.message <= 0)
        app.notify("Settings saved");
    app.show(app.alive ? Help : Base);
}
void Settings::revert(App &app) {
    if (!setDisplay(app.window, applied))
        app.notify("Could not restore the previous display mode");
    draft.fullscreen = applied.fullscreen;
    draft.width = applied.width;
    draft.height = applied.height;
    remaining = 0;
}
void Settings::cancel(App &app) {
    if (remaining > 0)
        revert(app);
    mix(app, applied);
    editing = false;
    dragging = -1;
}
void Settings::update(App &app, float dt) {
    if (!editing)
        return;
    if (!app.running || app.page != Options) {
        cancel(app);
        return;
    }
    if (remaining > 0) {
        auto now = SDL_GetTicks();
        remaining = now >= deadline ? 0 : std::min(remaining - dt, (deadline - now) * .001f);
        if (remaining <= 0) {
            app.notify("Confirmation timed out. Display restored.");
            revert(app);
        }
    }
}

bool Settings::event(App &app, const SDL_Event &e) {
    if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST || e.type == SDL_EVENT_MOUSE_BUTTON_UP)
        dragging = -1;
    if (remaining > 0) {
        if (e.type != SDL_EVENT_KEY_DOWN)
            return false;
        if (!e.key.repeat) {
            if (e.key.scancode == SDL_SCANCODE_ESCAPE)
                revert(app);
            else if (e.key.scancode == SDL_SCANCODE_RETURN || e.key.scancode == SDL_SCANCODE_KP_ENTER)
                apply(app);
        }
        return true;
    }
    if (e.type == SDL_EVENT_WINDOW_RESIZED || e.type == SDL_EVENT_WINDOW_DISPLAY_CHANGED) {
        bool untouched = sameSize(applied, draft);
        int w, h;
        if (app.window && !(SDL_GetWindowFlags(app.window) & SDL_WINDOW_FULLSCREEN) &&
            SDL_GetWindowSize(app.window, &w, &h) && validSize(w, h)) {
            applied.width = w;
            applied.height = h;
            if (untouched) {
                draft.width = w;
                draft.height = h;
            }
        }
        displaySizes(app);
    }
    if (e.type == SDL_EVENT_MOUSE_MOTION) {
        if (dragging >= 0) {
            focus = dragging;
            adjust(app, 0, true);
        } else if (int i = rowAt(app); i >= 0)
            focus = i;
        return true;
    }
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_MOUSE_WHEEL) {
        int i = rowAt(app);
        if (i < 0)
            return false;
        focus = i;
        if (e.type == SDL_EVENT_MOUSE_WHEEL) {
            if (e.wheel.y)
                adjust(app, e.wheel.y > 0 ? 1 : -1);
        } else if (e.button.button == SDL_BUTTON_RIGHT)
            adjust(app, -1);
        else if (e.button.button == SDL_BUTTON_LEFT) {
            auto r = area(app.ui.w, i);
            if (slider(i) && app.mx >= r.start() - 10 && app.mx <= r.end() + 10) {
                dragging = i;
                adjust(app, 0, true);
            } else if (slider(i))
                adjust(app, app.mx < r.start() ? -1 : 1);
            else
                adjust(app, app.mx >= r.x + r.w - 220 && app.mx < r.x + r.w - 174 ? -1 : 1);
        }
        return true;
    }
    if (e.type != SDL_EVENT_KEY_DOWN)
        return false;
    auto key = e.key.scancode;
    if (e.key.repeat && key != SDL_SCANCODE_UP && key != SDL_SCANCODE_DOWN && key != SDL_SCANCODE_LEFT &&
        key != SDL_SCANCODE_RIGHT)
        return true;
    dragging = -1;
    switch (key) {
    case SDL_SCANCODE_ESCAPE:
        cancel(app);
        app.show(app.alive ? Help : Base);
        break;
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_RETURN:
        apply(app);
        break;
    case SDL_SCANCODE_R:
        defaults(app);
        break;
    case SDL_SCANCODE_UP:
    case SDL_SCANCODE_DOWN:
    case SDL_SCANCODE_TAB: {
        bool back = key == SDL_SCANCODE_UP || (key == SDL_SCANCODE_TAB && (e.key.mod & SDL_KMOD_SHIFT));
        do {
            focus = (focus + (back ? Rows - 1 : 1)) % Rows;
        } while (!enabled(app, focus));
        break;
    }
    case SDL_SCANCODE_F11:
    case SDL_SCANCODE_F8:
    case SDL_SCANCODE_P:
        focus = key == SDL_SCANCODE_F11 ? Mode : key == SDL_SCANCODE_F8 ? Film : Stats;
        adjust(app, 1);
        break;
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_SPACE:
        adjust(app, key == SDL_SCANCODE_LEFT ? -1 : 1);
        break;
    default:
        break;
    }
    return true;
}

void Settings::draw(App &app) {
    auto &ui = app.ui;
    float width = ui.w, right = width - 52, half = width * .5f;
    constexpr Color ground{.021f, .025f, .054f}, plate{.063f, .106f, .13f}, inactive{.39f, .48f, .50f};
    bool changed = false;
    for (auto &o : options)
        changed |= applied.*(o.field) != draft.*(o.field);
    ui.rect(0, 0, width, 720, ground, .82f);
    for (int i = 0; i < 3; ++i)
        ui.rect(52 + i * 7, 32, 4, 22, orange);
    ui.text(86, 27, "SETTINGS", 29);
    if (changed)
        ui.text(260, 36, "UNSAVED CHANGES", 14, orange);
    if (!app.alive) ui.text(right,35,"DEAD CURRENT    /    LOCAL PREFERENCES",15,gray,1);
    ui.rect(52, 72, width - 104, 1, gray, .32f);
    ui.text(52, 91, "DISPLAY", 15, mint);
    ui.text(half + 16, 91, "AUDIO", 15, mint);
    ui.text(half + 16, 402, "MOUSE + ARMS", 15, mint);
    if (app.scene.width > 0)
        ui.text(half - 16, 92, "CURRENT SCENE    /    " + sizeName(app.scene.width, app.scene.height), 12,
                gray, 1);
    ui.text(right, 403, "SHIFT + ARROWS    /    1% STEPS", 12, gray, 1);
    if (remaining <= 0 && app.button(right - 128, 81, 128, "TEST   L  /  R", false, 30)) {
        if (!app.audio.out)
            app.notify("Audio output unavailable");
        else if (draft.muted || !draft.master || !draft.effects)
            app.notify("Enable master and effects volume to test");
        else {
            auto &m = app.audio.mixer;
            app.audio.lock();
            m.play(m.bank[int(Sound::Note)], {-1, 1, 8500, 0}, .48f);
            m.play(m.bank[int(Sound::Note)], {1, 1, 8500, .48f}, .48f, 1.19f);
            app.audio.unlock();
        }
    }
    const auto &profile = renderLevels[draft.quality];
    const auto [outputW, outputH] = outputSize(app);
    const int sceneW = profile.sceneWidth(outputW, outputH, app.scene.textureLimit, draft.supersampling);
    const string sceneSize = sizeName(sceneW, std::max(1, sceneW * outputH / outputW));
    for (int i = 0; i < Rows; ++i) {
        auto r = area(width, i);
        auto &opt = options[i];
        const int v = draft.*(opt.field);
        float end = r.x + r.w;
        bool on = enabled(app, i), selected = i == focus && remaining <= 0;
        bool edited = v != applied.*(opt.field) || (i == Resolution && draft.height != applied.height);
        Color value = !on ? inactive : edited ? orange : mint;
        ui.rect(r.x, r.y, r.w, r.h, selected ? Color{.133f, .179f, .217f} : plate, selected ? .97f : .83f);
        ui.rect(r.x, r.y + r.h - 1, r.w, 1, selected ? orange : gray, selected ? .75f : .15f);
        if (selected || edited)
            ui.rect(r.x, r.y, 3, r.h, orange);
        r.y += (r.h - 43) * .5f;
        ui.text(r.x + 15, r.y + 13, opt.name, 16, on ? white : inactive);
        if (slider(i)) {
            float t = float(v - opt.low) / (opt.high - opt.low);
            float track = r.end() - r.start();
            ui.rect(r.start(), r.y + 20, track, 4, steel);
            ui.rect(r.start(), r.y + 20, track * t, 4, value);
            ui.rect(r.start() + track * t - 3, r.y + 13, 6, 18, selected ? white : value);
            ui.text(end - 14, r.y + 13, to_string(v) + "%", 15, value, 1);
        } else if (i == Supersampling && !on) {
            ui.text(end - 16, r.y + 14, profile.canSupersample() ? "AT LIMIT" : "ULTRA / CINEMATIC",
                    14, inactive, 1);
        } else if (i != Mode && opt.high == 1) {
            if (i == Supersampling)
                ui.text(end - 122, r.y + 14, sceneSize, 14, edited ? orange : gray, 1);
            ui.text(end - 70, r.y + 14, !on ? "N/A" : v ? "ON" : "OFF", 14, !on || !v ? gray : value, 1);
            ui.rect(end - 56, r.y + 13, 40, 17, on && v ? value : steel);
            ui.rect(end - (on && v ? 32 : 53), r.y + 16, 13, 11, on && v ? ink : gray);
        } else {
            string text;
            if (i == Mode)
                text = !app.window ? "BROWSER" : v ? "FULLSCREEN" : "WINDOWED";
            else if (i == Resolution)
                text = !app.window || draft.fullscreen ? sizeName(outputW, outputH)
                                                       : sizeName(draft.width, draft.height);
            else if (i == Quality) {
                text = renderLevels[v].name;
                for (auto &c : text) c = char(std::toupper((unsigned char)c));
            } else if (i == Cap)
                text = v ? to_string(v) + " FPS" : "UNCAPPED";
            else if (i == Outlines)
                text = v == 2 ? "BOLD" : v ? "FINE" : "OFF";
            if (on) {
                ui.text(end - 198, r.y + 10, "<", 20, gray, .5f);
                ui.text(end - 22, r.y + 10, ">", 20, gray, .5f);
            }
            ui.text(end - 110, r.y + 14, text, 14, value, .5f);
        }
    }
    ui.rect(52, 583, width - 104, 48, ground, .78f);
    ui.rect(52, 583, 3, 48, mint);
    ui.text(68, 587, options[focus].name, 14, mint);
    if (focus == Quality || focus == Supersampling)
        ui.text(right - 16, 587, "SCENE ON APPLY    " + sceneSize, 14, gray, 1);
    string hint = focus == Quality ? qualityHints[draft.quality] : options[focus].description;
    if (!app.window && (focus == Mode || focus == Resolution))
        hint = "The game fits the browser window. Resize it or use the fullscreen button to change the output.";
    else if (focus == Resolution && draft.fullscreen)
        hint = "Fullscreen follows your desktop. Select Windowed to choose a different size.";
    else if (focus == Supersampling && !enabled(app, focus))
        hint = profile.canSupersample() ? "The preset or GPU has reached its resolution limit at this display size."
                                        : "Choose Ultra or Cinematic to render above display resolution.";
    else if (!enabled(app, focus))
        hint = "Unavailable on this display or graphics driver.";
    ui.text(68, 607, hint, 15);
    if (remaining > 0) {
        float x = half - 240;
        ui.rect(0, 0, width, 720, ground, .76f);
        ui.rect(x, 258, 480, 204, plate);
        ui.rect(x, 258, 480 * remaining / timeout, 3, orange);
        ui.text(x + 24, 284, "KEEP DISPLAY CHANGES?", 23);
        ui.text(x + 24, 332, "Restoring previous display in " + to_string(int(std::ceil(remaining))) + " s",
                16, gray);
        if (app.button(x + 24, 390, 196, "ESC    REVERT", false, 46))
            revert(app);
        else if (app.button(x + 236, 390, 220, "ENTER    KEEP", true, 46))
            apply(app);
        return;
    }
    if (app.button(52, 640, 156, changed ? "ESC    CANCEL" : "ESC    BACK", false, 46)) {
        cancel(app);
        app.show(app.alive ? Help : Base);
    }
    ui.text(230, 656, "Arrows to adjust     /     Drag sliders", 14, gray);
    if (app.button(right - 386, 640, 168, "R    DEFAULTS", false, 46))
        defaults(app);
    if (app.button(right - 204, 640, 204, "ENTER    APPLY", true, 46))
        apply(app);
}
} // namespace dc
