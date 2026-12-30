#include "app.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace dc;
namespace {
#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        if (!(expr))                                                                                       \
            throw std::runtime_error(std::to_string(__LINE__) + " " + #expr);                              \
    } while (false)

struct Temp {
    std::string path = (std::filesystem::temp_directory_path() /
                        ("dead-current-test-" + std::to_string(std::random_device{}()) + ".ini"))
                           .string();
    ~Temp() {
        std::remove(path.c_str());
        std::remove((path + ".tmp").c_str());
    }
    std::string read() const {
        std::ifstream in(path);
        return {std::istreambuf_iterator<char>(in), {}};
    }
};
void key(App &app, SDL_Scancode code, SDL_Keymod mod = SDL_KMOD_NONE) {
    SDL_Event e{};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.scancode = code;
    e.key.mod = mod;
    app.event(e);
}
void mouse(App &app, float x, float y, Uint32 type = SDL_EVENT_MOUSE_BUTTON_DOWN) {
    int w = int(app.ui.w), h = 720;
    if (app.window)
        CHECK(SDL_GetWindowSize(app.window, &w, &h));
    SDL_Event e{};
    e.type = type;
    if (type == SDL_EVENT_MOUSE_MOTION) {
        e.motion.x = x * w / app.ui.w;
        e.motion.y = y * h / 720;
    } else {
        e.button.x = x * w / app.ui.w;
        e.button.y = y * h / 720;
        e.button.button = SDL_BUTTON_LEFT;
    }
    app.event(e);
}
void click(App &app, float x, float y) {
    mouse(app, x, y);
    mouse(app, x, y, SDL_EVENT_MOUSE_BUTTON_UP);
}
void noWindow() {
    Temp temp;
    App app(1986);
    auto &settings = app.settings;
    CHECK(settings.load(app, temp.path));
    CHECK(app.v.ink == 1);
    click(app, 124, 668);
    app.base();
    CHECK(app.page == Options && !app.click);
    app.ui.data.clear();
    for (float width : {1080.f, 1280.f, 1728.f}) {
        app.ui.w = width;
        click(app, width * .5f - 214, 425);
        settings.draw(app);
        CHECK(!app.ui.data.empty());
        for (auto v : app.ui.data)
            CHECK(v.x >= -1 && v.y >= -1 && v.x <= 1 && v.y <= 1);
        app.ui.data.clear();
        key(app, SDL_SCANCODE_RETURN);
        CHECK(app.v.ink == 0 && app.v.film && app.v.lightning && !app.showPerf);
        app.show(Options);
        click(app, width * .5f - 38, 425);
        key(app, SDL_SCANCODE_RETURN);
        CHECK(app.v.ink == 1);
        app.show(Options);
    }
    app.ui.w = 1280;
    mouse(app, 1030, 140);
    CHECK(std::abs(app.audio.mixer.master - .5f) < .015f);
    mouse(app, 1200, 230, SDL_EVENT_MOUSE_MOTION);
    CHECK(app.audio.mixer.master == 1);
    mouse(app, 1200, 230, SDL_EVENT_MOUSE_BUTTON_UP);
    key(app, SDL_SCANCODE_LEFT, SDL_KMOD_SHIFT);
    CHECK(app.audio.mixer.master == .99f);
    click(app, 1140, 362);
    CHECK(app.audio.muteChat);
    key(app, SDL_SCANCODE_F8);
    key(app, SDL_SCANCODE_DOWN);
    key(app, SDL_SCANCODE_RIGHT);
    key(app, SDL_SCANCODE_F11);
    CHECK(app.v.film && app.v.ink == 1 && app.page == Options);
    key(app, SDL_SCANCODE_ESCAPE);
    CHECK(app.page == Base && app.v.film && app.v.ink == 1 && !app.audio.muteChat &&
          app.audio.mixer.master == .76f);
    app.show(Options);
    key(app, SDL_SCANCODE_RIGHT);
    key(app, SDL_SCANCODE_DOWN);
    key(app, SDL_SCANCODE_RIGHT);
    key(app, SDL_SCANCODE_F8);
    key(app, SDL_SCANCODE_DOWN);
    key(app, SDL_SCANCODE_RIGHT);
    key(app, SDL_SCANCODE_P);
    click(app, 554, 466);
    app.v.flash = 1;
    click(app, 1140, 362);
    click(app, 902, 231);
    click(app, 1155, 452);
    click(app, 1190, 501);
    click(app, 298, 549);
    click(app, 1029, 549);
    key(app, SDL_SCANCODE_RETURN);
    CHECK(app.page == Base && app.showPerf && !app.v.film && !app.v.lightning && !app.v.flash);
    CHECK(app.v.ink == 2 && app.v.quality == 2 && settings.frameLimit == 30);
    CHECK(settings.invertY && settings.sensitivity > 2.95f);
    CHECK(app.audio.muteChat && app.audio.mixer.environment == 0);
    CHECK(!std::filesystem::exists(temp.path + ".tmp"));
    App second(1987);
    CHECK(second.settings.load(second, temp.path));
    CHECK(second.v.ink == 2 && second.v.quality == 2 && second.showPerf && !second.v.film &&
          !second.v.lightning);
    CHECK(second.audio.muteChat && second.audio.mixer.environment == 0);
    CHECK(second.settings.invertY && second.settings.sensitivity == settings.sensitivity);
    CHECK(second.settings.frameLimit == 30);
    CHECK(second.v.gait.camera == 0 && second.v.gait.scale == .5f);
    second.show(Raid);
    SDL_Event motion{};
    motion.type = SDL_EVENT_MOUSE_MOTION;
    motion.motion.yrel = 10;
    second.event(motion);
    CHECK(std::abs(second.v.pitch - .021f * second.settings.sensitivity) < .0001f);
    second.alive = true;
    key(second, SDL_SCANCODE_N);
    CHECK(!second.audio.muteChat);
    auto &m=second.audio.mixer;
    auto &sample=m.bank[int(Sound::Pulse)];
    CHECK(sample.size()>=Mixer::speechFrame);
    m.talk(1,second.me().pos,second.me(),second.game.bits,sample.data());
    CHECK(std::any_of(m.voices.begin(),m.voices.end(),[](auto &v){return v.data && v.owner==1;}));
    key(second, SDL_SCANCODE_N);
    CHECK(second.audio.muteChat);
    for (const auto &v:m.voices) CHECK(!v.data || v.owner<0);
    key(second, SDL_SCANCODE_ESCAPE);
    CHECK(second.page == Help);
    click(second, 1140, 666);
    second.footer();
    CHECK(second.page == Options && !second.click);
    key(second, SDL_SCANCODE_R);
    key(second, SDL_SCANCODE_TAB);
    key(second, SDL_SCANCODE_M);
    key(second, SDL_SCANCODE_H);
    CHECK(second.page == Options && !second.audio.muteChat);
    click(second, 1140, 320);
    CHECK(second.audio.mixer.muted && !second.fire);
    key(second, SDL_SCANCODE_ESCAPE);
    CHECK(second.page == Help && !second.audio.mixer.muted && second.audio.muteChat);
    CHECK(second.settings.invertY && second.v.ink == 2 && second.v.quality == 2 &&
          second.settings.frameLimit == 30);
    key(second, SDL_SCANCODE_ESCAPE);
    CHECK(second.page == Raid && !second.fire);
    second.show(Options);
    key(second, SDL_SCANCODE_R);
    key(second, SDL_SCANCODE_RETURN);
    CHECK(second.v.gait.camera == .35f && second.v.gait.scale == 1);
    CHECK(second.page == Help && !second.settings.invertY && second.settings.sensitivity == 1);
    CHECK(second.v.film && second.v.ink == 1 && second.v.lightning && second.v.quality == 1 &&
          !second.showPerf);
    CHECK(!second.audio.muteChat && second.audio.mixer.environment == 1 && second.settings.frameLimit == 0);
}
void qualityLevels() {
    Temp temp;
    App app(1986);
    CHECK(app.settings.load(app, temp.path));
    CHECK(app.v.quality == View::Low && app.v.sceneWidth(1728) == 960);
    auto step = [&](SDL_Scancode direction, int quality, int width) {
        app.show(Options);
        key(app, direction);
        key(app, SDL_SCANCODE_RETURN);
        CHECK(app.v.quality == quality && app.v.sceneWidth(1728) == width && app.v.showDevice());
    };
    step(SDL_SCANCODE_RIGHT, View::Medium, 1600);
    CHECK(app.v.detailTier() == 0 && app.v.sceneWidth(1280) == 1280);
    step(SDL_SCANCODE_RIGHT, View::High, 1728);
    CHECK(app.v.detailTier() == 1 && app.v.sceneWidth(3840) == 1920 && app.v.sceneWidth(1280) == 1280);
    CHECK(temp.read().find("quality=3\n") != string::npos);
    App restored(1987);
    CHECK(restored.settings.load(restored, temp.path));
    CHECK(restored.v.quality == View::High);
    step(SDL_SCANCODE_RIGHT, View::Ultra, 1920);
    CHECK(app.v.detailTier() == 2 && app.v.sceneWidth(3840) == 2560 && app.v.sceneWidth(1280) == 1422);
    CHECK(restored.settings.load(restored, temp.path));
    CHECK(restored.v.quality == View::Ultra && restored.v.showDevice());
    restored.show(Options);
    key(restored, SDL_SCANCODE_LEFT);
    key(restored, SDL_SCANCODE_ESCAPE);
    CHECK(restored.v.quality == View::Ultra);
    step(SDL_SCANCODE_RIGHT, View::Cinematic, 2592);
    CHECK(app.v.detailTier() == 3 && app.v.sceneWidth(3840) == 3840 && app.v.sceneWidth(1280) == 1920);
    CHECK(restored.settings.load(restored, temp.path));
    CHECK(restored.v.quality == View::Cinematic && restored.v.showDevice());
    step(SDL_SCANCODE_RIGHT, View::Eco, 768);
    step(SDL_SCANCODE_LEFT, View::Cinematic, 2592);
    app.show(Options);
    key(app, SDL_SCANCODE_DOWN); // Supersampling
    key(app, SDL_SCANCODE_DOWN);
    key(app, SDL_SCANCODE_RIGHT);
    key(app, SDL_SCANCODE_RIGHT);
    key(app, SDL_SCANCODE_RETURN);
    CHECK(app.settings.frameLimit == 40);
    CHECK(restored.settings.load(restored, temp.path) && restored.settings.frameLimit == 40);
    app.show(Options);
    key(app, SDL_SCANCODE_R);
    key(app, SDL_SCANCODE_RETURN);
    CHECK(app.v.quality == View::Low && temp.read().find("quality=1\n") != string::npos);
    View camera;
    camera.quality = View::Survey;
    CHECK(!camera.showDevice() && camera.detailTier() == 0 && camera.sceneWidth(3840) == 3840);
    camera.quality = View::Capture;
    CHECK(camera.showDevice() && camera.detailTier() == 0 && camera.sceneWidth(3840) == 3840);
    camera.quality = View::Ultra;
    camera.cleanPlate = true;
    CHECK(!camera.showDevice() && camera.sceneWidth(1920) == 2133);
    CHECK(camera.sceneWidth(1920, 1080, 2048) == 2048);
    CHECK(camera.sceneWidth(1080, 1920, 2048) == 1152);
    CHECK(camera.sceneWidth(1080, 1920, 4096) == 1200);
    int previous = 0;
    for (const auto &profile : View::presets) {
        CHECK(profile.maxWidth > previous);
        CHECK(profile.shadowSide == 1 || profile.shadowSide % 24 == 0);
        CHECK(profile.id != View::Survey && profile.id != View::Capture);
        CHECK(View::profileFor(profile.id).maxWidth == profile.maxWidth);
        previous = profile.maxWidth;
    }
}
void supersampling() {
    Temp temp;
    App app(1986);
    CHECK(app.settings.load(app, temp.path));
    CHECK(app.v.supersampling);
    app.scene.displayWidth = 1280;
    app.scene.displayHeight = 800;
    app.v.quality = View::Ultra;
    auto toggle = [&] {
        app.show(Options);
        key(app, SDL_SCANCODE_DOWN);
        key(app, SDL_SCANCODE_SPACE);
    };
    toggle();
    key(app, SDL_SCANCODE_ESCAPE);
    CHECK(app.v.supersampling && app.v.sceneWidth(1280) == 1422);
    toggle();
    key(app, SDL_SCANCODE_RETURN);
    CHECK(!app.v.supersampling && app.v.sceneWidth(1280) == 1280 && app.v.detailTier() == 2);
    CHECK(app.v.sceneWidth(1080, 1920, 2048) == 1080 && app.v.sceneWidth(3840) == 2560);
    CHECK(temp.read().find("supersampling=0\n") != string::npos);
    app.show(Options);
    key(app, SDL_SCANCODE_RIGHT);
    key(app, SDL_SCANCODE_RETURN);
    App restored(1987);
    CHECK(restored.settings.load(restored, temp.path));
    CHECK(restored.v.quality == View::Cinematic && restored.v.detailTier() == 3);
    CHECK(!restored.v.supersampling && restored.v.sceneWidth(1280) == 1280);

    // A capped canvas and a lower preset both preserve the saved preference.
    auto clickRow = [&] {
        app.show(Options);
        click(app, 554, 261);
        key(app, SDL_SCANCODE_RETURN);
    };
    app.scene.displayWidth = 3840;
    app.scene.displayHeight = 2160;
    clickRow();
    CHECK(!app.v.supersampling);
    app.scene.displayWidth = 1280;
    app.scene.displayHeight = 800;
    app.scene.textureLimit = 1280;
    clickRow();
    CHECK(!app.v.supersampling);
    app.scene.textureLimit = 4096;
    app.v.quality = View::High;
    clickRow();
    CHECK(!app.v.supersampling);
    app.v.quality = View::Cinematic;
    clickRow();
    CHECK(app.v.supersampling && app.v.sceneWidth(1280) == 1920);
    clickRow();
    CHECK(!app.v.supersampling);
    app.show(Options);
    key(app, SDL_SCANCODE_R);
    key(app, SDL_SCANCODE_RETURN);
    CHECK(app.v.supersampling && app.v.quality == View::Low);
    CHECK(temp.read().find("supersampling=1\n") != string::npos);
    for (int quality : {View::Eco, View::Low, View::Medium, View::High, View::Survey, View::Capture}) {
        View v;
        v.quality = quality;
        int width = v.sceneWidth(2560);
        v.supersampling = false;
        CHECK(v.sceneWidth(2560) == width);
    }
}
void invalidFiles() {
    Temp temp;
    App app(1986);
    CHECK(app.settings.load(app, temp.path));
    CHECK(app.settings.save(app));
    auto saved = temp.read();
    auto replace = [&](std::string from, std::string to) {
        auto s = saved;
        s.replace(s.find(from), from.size(), to);
        return s;
    };
    // Legacy preferences keep the existing look and the player's mix.
    auto legacy = replace("effects=100", "effects=57");
    for (const std::string field : {"ink=1\n", "supersampling=1\n"})
        legacy.erase(legacy.find(field), field.size());
    std::ofstream(temp.path) << legacy;
    app.v.ink = 0;
    app.v.supersampling = false;
    CHECK(app.settings.load(app, temp.path));
    CHECK(app.v.supersampling && app.v.ink == 1 && app.audio.mixer.effects == .57f);
    CHECK(app.settings.save(app) && temp.read() == replace("effects=100", "effects=57"));
    for (auto bad : {replace("version=1", "version=2"), replace("cap=0", "cap=92"), saved.substr(0, 40),
                     saved + "master=52\n", replace("width=1280", "width=8192"),
                     replace("quality=1", "quality=6"), replace("quality=1", "quality=-1"),
                     replace("supersampling=1", "supersampling=2"), saved + "supersampling=0\n",
                     replace("supersampling=1", "supersampling=-1"),
                     replace("ink=1", "ink=3"), replace("ink=1", "ink=-1"), saved + "ink=0\n",
                     replace("master=76", "master=101"), replace("sensitivity=100", "sensitivity=nan"),
                     replace("film=1", "film=-1"), saved + std::string(5000, 'x')}) {
        std::ofstream(temp.path) << bad;
        CHECK(!app.settings.load(app, temp.path));
        CHECK(!app.settings.save(app));
        CHECK(temp.read() == bad);
        CHECK(app.settings.sensitivity == 1 && app.audio.mixer.master == .76f);
    }
}
void displayTrial() {
    Temp temp;
    App app(1986);
    app.window = SDL_CreateWindow("Display test", 1184, 666, SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE);
    CHECK(app.window);
    CHECK(app.settings.load(app, temp.path));
    auto width = [&] {
        int w, h;
        CHECK(SDL_GetWindowSize(app.window, &w, &h));
        return w;
    };
    auto trial = [&] {
        click(app, 425, 190);
        key(app, SDL_SCANCODE_RETURN);
        CHECK(app.page == Options && width() != 1184);
    };
    app.show(Options);
    trial();
    CHECK(app.settings.save(app));
    CHECK(temp.read().find("width=1184") != string::npos);
    app.settings.update(app, 16.f);
    CHECK(width() == 1184);
    trial();
    key(app, SDL_SCANCODE_ESCAPE);
    CHECK(app.page == Options && width() == 1184);
    trial();
    app.show(Base);
    app.settings.update(app, .1f);
    CHECK(width() == 1184);
    app.show(Options);
    trial();
    int keep = width();
    key(app, SDL_SCANCODE_RETURN);
    CHECK(app.page == Base && width() == keep);
    CHECK(SDL_SetWindowSize(app.window, 1184, 666));
    CHECK(app.settings.load(app, temp.path) && width() == keep);
    auto saved = temp.read();
    auto set = [&](std::string field, std::string value) {
        size_t begin = saved.find(field + "=") + field.size() + 1;
        saved.replace(begin, saved.find('\n', begin) - begin, value);
    };
    set("width", "3840");
    set("height", "2160");
    std::ofstream(temp.path) << saved;
    CHECK(app.settings.load(app, temp.path));
    SDL_Rect usable{};
    CHECK(SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(app.window), &usable));
    CHECK(width() <= usable.w);
    // Closing during the countdown discards pending graphics settings and the live mix.
    int confirmed = width();
    app.show(Options);
    click(app, 903, 140);
    CHECK(app.audio.mixer.master < .02f);
    click(app, 602, 425);
    click(app, 425, 190);
    key(app, SDL_SCANCODE_RETURN);
    CHECK(app.page == Options && width() != confirmed);
    SDL_Event quit{};
    quit.type = SDL_EVENT_QUIT;
    app.event(quit);
    app.update(.016f);
    CHECK(!app.running && width() == confirmed && app.audio.mixer.master == .76f);
    CHECK(app.settings.save(app));
    CHECK(temp.read().find("width=" + std::to_string(confirmed) + "\n") != string::npos);
    CHECK(temp.read().find("master=76\n") != string::npos);
    CHECK(app.v.ink == 1 && temp.read().find("ink=1\n") != string::npos);
    SDL_DestroyWindow(app.window);
    app.window = nullptr;
}
void levels() {
    Mixer m;
    auto audible = [&] {
        std::array<float, 64> dst{};
        m.mix(dst.data(), int(dst.size() / 2));
        return std::any_of(dst.begin(), dst.end(), [](float v) { return std::abs(v) > .00001f; });
    };
    CHECK(audible());
    m.environment = 0;
    CHECK(!audible());
    m.play(m.bank[int(Sound::Thunder)], {0, 1, 8000, 0}, 1);
    CHECK(!audible());
    m.play(m.bank[int(Sound::Note)], {0, 1, 8000, 0}, 1);
    CHECK(audible());
    m.effects = 0;
    CHECK(!audible());
    m.play(m.bank[int(Sound::Note)], {0, 1, 8000, 0}, 1, 1, 0);
    CHECK(audible());
    m.chat = 0;
    CHECK(!audible());
    m.environment = 1;
    m.muted = true;
    CHECK(!audible());
}
} // namespace

int main() {
    try {
        noWindow();
        qualityLevels();
        supersampling();
        invalidFiles();
        levels();
        CHECK(SDL_SetHintWithPriority(SDL_HINT_VIDEO_DRIVER, "dummy", SDL_HINT_OVERRIDE));
        CHECK(SDL_Init(SDL_INIT_VIDEO));
        displayTrial();
        SDL_Quit();
        std::cout << "Settings, audio buses and display rollback passed\n";
    } catch (const std::exception &e) {
        std::cerr << "Settings test failed at " << e.what() << '\n';
        SDL_Quit();
        return 1;
    }
}
