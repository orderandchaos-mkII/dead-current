#pragma once
#include "app.hpp"
#include <iostream>
#include <chrono>
namespace dc {
// Same scripted camera on every machine. Isolate rendering from pathfinding and networking.
inline void benchmark(App &app, int frames = 240) {
    struct Pass {
        const char *name;
        Vec start;
        float yaw, pitch;
    };
    const Pass passes[] = {{"approach", {0, 76}, 0, .07f},
                           {"pines", {-43, 44}, 0, .12f},
                           {"factory", {0, 10}, 0, .08f},
                           {"relay", {-2, 53}, 0, .18f},
                           {"flood", {41, 55}, 0, .16f}};
    app.command(Action::Deploy);
    app.update(.016f);
    app.message = 0;
    if (app.window)
        SDL_GL_SetSwapInterval(0);
    std::cerr << "Renderer " << glGetString(GL_RENDERER) << " / " << glGetString(GL_VERSION) << "\n";
    std::cout
        << "scene,width,height,frames,mean_fps,p50_ms,p95_ms,p99_ms,max_ms,mean_draws,mean_triangles\n";
    for (auto scene : passes) {
        vector<double> ms;
        ms.reserve(frames);
        double draws = 0, tris = 0;
        app.me().pos = scene.start;
        app.game.haunt.choirAt = 0;
        app.game.haunt.breachAt = 0;
        app.game.haunt.breach = {41, 43};
        int w = 1280, h = 720;
        if (app.window)
            SDL_GetWindowSizeInPixels(app.window, &w, &h);
        for (int j = -std::min(frames, 40); j < frames; j++) {
            if (app.window) {
                SDL_Event e;
                while (SDL_PollEvent(&e))
                    if (e.type == SDL_EVENT_QUIT ||
                        (e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_ESCAPE))
                        return;
            }
            if (!j)
                glFinish();
            auto start = std::chrono::steady_clock::now();
            float t = float(j) / frames;
            app.v.time = 30 + t * 5;
            app.game.time = 120 + int(t * 300);
            app.v.yaw = scene.yaw + std::sin(t * 2 * pi) * .63f;
            app.v.pitch = scene.pitch + .103f * std::cos(t * 2 * pi);
            app.v.flash = app.v.lightning ? std::max(0.f, .84f - std::abs(t - .55f) * 33) : 0;
            app.scene.render(app.game, 0, app.v, w, h);
            app.draw();
            if (app.window)
                SDL_GL_SwapWindow(app.window);
            if (j == frames - 1)
                glFinish();
            if (j < 0)
                continue;
            ms.push_back(std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start)
                             .count());
            draws += app.scene.draws;
            tris += app.scene.tris;
        }
        std::sort(ms.begin(), ms.end());
        double sum = 0;
        for (auto v : ms)
            sum += v;
        std::cout << scene.name << "," << app.scene.width << "," << app.scene.height << "," << ms.size()
                  << "," << 1000 * frames / sum << "," << ms[frames / 2] << "," << ms[frames * 95 / 100]
                  << "," << ms[frames * 99 / 100] << "," << ms.back() << "," << draws / frames << ","
                  << tris / frames << std::endl;
    }
}
} // namespace dc
