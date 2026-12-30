#pragma once
#include "render.hpp"
namespace dc {
// The lodge set shows the local scavenger from an impossible position just
// behind them. Use the lower left of the scene target before drawing the sky.
// No second depth buffer, readback, other players or recursive scene traversal.
inline void lodgeTelevision(Renderer &r, const Actor &player, int frame, float seconds) {
    #ifdef DC_FULL_DISTRICTS
    if(trial::layout(1).screens.empty())return;
    #endif
    constexpr int w = 192, h = 144;
    if (r.lodgeTick >= 0 && frame >= r.lodgeTick && frame - r.lodgeTick < 12) return;
    r.lodgeTick = frame;
    // Front glass centre of the west cargo-top set in interiors.cjs.
#ifdef DC_FULL_DISTRICTS
    const auto &set=trial::layout(1).screens.front();
    const Vec glass=set.pos;
#else
    constexpr Vec glass{-55.966f, -38.877f};
#endif
    const Vec back = player.pos - glass;
    const Vec away = back * (1.f / std::max(.01f, back.len()));
    Vec camera = player.pos + away * 1.75f + Vec{away.z,-away.x} * 1.16f;
#ifdef DC_FULL_DISTRICTS
    const auto &lodge=trial::layout(1).rooms[4];
    camera.x=clamp(camera.x,lodge.x-lodge.w*.5f+.43f,lodge.x+lodge.w*.5f-.43f);
    camera.z=clamp(camera.z,lodge.z-lodge.d*.5f+.43f,lodge.z+lodge.d*.5f-.43f);
#else
    camera.x = clamp(camera.x,-58.6f,-43.4f);
    camera.z = clamp(camera.z,-42.6f,-29.4f);
#endif
    const Vec aim = glass + back * .55f - camera;
    const float yaw = std::atan2(aim.x, -aim.z);
    const float pitch = std::atan2(.5f + .44f*player.eye() - 2.22f, aim.len());
    glViewport(0, 0, w, h);
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, 0, w, h);
    constexpr float dark[4]{.015f,.024f,.042f,1.f};
    glClearBufferfv(GL_COLOR, 0, dark);
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    // The fixed-exposure feed is legible after dark. Do not reveal other
    // players' portable lights, or apply the viewer's torch and goggles.
    glUniform4f(r.u.lodgeLive, 0, 0, 0, 0);
    glUniform4f(r.u.portable, 0, 0, 0, 0);
    glUniform1i(r.u.mode, 0);
    glUniform1f(r.u.torch, 0);
    glUniform1f(r.u.night, 0);
    glUniform1f(r.u.vision, 0);
    glUniform1f(r.u.flare, 0);
    glUniform4f(r.u.muzzleLight,0,0,0,0);
    glUniform3f(r.u.eye, camera.x, 2.22f, camera.z);
    glUniform2f(r.u.cant,0,0);
    glUniform4f(r.u.rot, std::sin(yaw),std::cos(yaw),std::sin(pitch),std::cos(pitch));
    glUniform2f(r.u.res, w, h);
    glUniform2f(r.u.lens, 2.04f * h / w, 2.04f);
    if constexpr (mapSize::full) glUniform1f(r.u.coordScale, 1.f / mapSize::localUnits);
    for (const auto &b : r.batches) {
        if (b.count && b.level != 2 && b.r < 32 && dist(glass,{b.x,b.z}) < b.r + 2) {
            if constexpr (mapSize::full) glUniform3f(r.u.coordOrigin, b.x, 0.f, b.z);
            r.draw(int(b.start), int(b.count));
        }
    }
    r.bind(r.stream);
    glUniform1i(r.u.mode, 3);
    r.actor(player, seconds, camera);
    r.flush();
    r.bind(r.mesh);
    glDisable(GL_SCISSOR_TEST);
    glActiveTexture(GL_TEXTURE4);
    if (!r.lodgeMap) {
        glGenTextures(1, &r.lodgeMap);
        glBindTexture(GL_TEXTURE_2D, r.lodgeMap);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, w, h);
    glActiveTexture(GL_TEXTURE0);
#ifdef DC_FULL_DISTRICTS
    glUniform4f(r.u.lodgeLive,glass.x+.174f*set.facing.x,set.height,glass.z+.174f*set.facing.z,.32f);
#else
    glUniform4f(r.u.lodgeLive, glass.x+.034f, 1.473f, glass.z+.161f, .32f);
#endif
    glViewport(0, 0, r.width, r.height);
}
}
