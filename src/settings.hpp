#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <utility>
#include <vector>

namespace dc {
struct App;

// Display sizes are window coordinates. Fullscreen uses the desktop mode and
// retains the last window size for the trip back.
struct Preferences {
#ifdef DC_WEB
    static constexpr int defaultQuality = 2; // Medium, capped at 1600
#else
    static constexpr int defaultQuality = 1; // Low, capped at 960
#endif
    int fullscreen = 0, width = 1280, height = 720, quality = defaultQuality, vsync = 1, cap = 0;
    int supersampling = 1, film = 1, ink = 1, lightning = 1, stats = 0;
    int master = 76, effects = 100, environment = 100, voice = 100, muted = 0, muteChat = 0;
    int sensitivity = 100, invertY = 0, cameraBob = 35, armSway = 100;
};

struct Settings {
    float sensitivity = 1;
    bool invertY = false;
    int frameLimit = 0;

    bool load(App &app, const std::string &file = {});
    bool save(App &app);
    void open(App &app);
    bool event(App &app, const SDL_Event &e);
    void update(App &app, float dt);
    void draw(App &app);

  private:
    std::string path;
    Preferences applied, draft;
    std::vector<std::pair<int, int>> sizes;
    int focus = 0, dragging = -1, desktopW = 0, desktopH = 0;
    bool editing = false, syncAvailable = false;
    float remaining = 0;
    Uint64 deadline = 0;

    void snapshot(App &app);
    SDL_Rect displaySizes(App &app);
    std::pair<int, int> outputSize(const App &app) const;
    void defaults(App &app);
    bool enabled(const App &app, int row) const;
    void adjust(App &app, int direction, bool drag = false);
    void apply(App &app);
    void commit(App &app);
    void revert(App &app);
    void cancel(App &app);
};
} // namespace dc
