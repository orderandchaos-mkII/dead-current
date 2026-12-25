#pragma once
#include "stills.hpp"
#include "field-guide.hpp"

namespace dc {
inline void castStills(App &app, const string &folder) {
    auto press=[&](SDL_Scancode code, bool held=true) {
        SDL_Event e{};
        e.type=held ? SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP;
        e.key.scancode=code;
        app.event(e);
    };
    auto shot=[&](string name,int w=1280) {
        screenStill(app,folder+name,w);
    };
    app.v.time=2;
    shot("safehouse");
    app.show(FieldGuide);
    for (int i=0;i<bestiary::count;++i) {
        app.report=i;
        shot(i?"guide-"+std::to_string(i):"horror-guide");
    }
    app.show(Base);
    press(SDL_SCANCODE_W);
    if(app.page!=Closet)throw std::runtime_error("Cannot edit character");
    press(SDL_SCANCODE_RIGHT);
    press(SDL_SCANCODE_RIGHT);
    press(SDL_SCANCODE_U);
    for(int i=0;i<7;++i)press(SDL_SCANCODE_UP);
    if(app.fitting.part!=wear::Face || app.fitting.look.line(wear::Coat)!=wear::Courier)
        throw std::runtime_error("Cannot preview an uncovered character");
    shot("roster");
    press(SDL_SCANCODE_DOWN);
    press(SDL_SCANCODE_DOWN);
    press(SDL_SCANCODE_RIGHT);
    press(SDL_SCANCODE_1);
    shot("roster-small",960);
    press(SDL_SCANCODE_RETURN);
    if(app.page!=Base || app.user().wardrobe.voice!=1)throw std::runtime_error("Cannot set voice");
    app.show(Briefing);
    app.deploy();
    app.update(.021f);
    app.message=0;
    if(app.page!=Raid || app.character()!=1)throw std::runtime_error("Wrong voice");
    press(SDL_SCANCODE_T);
    press(SDL_SCANCODE_2);
    if(!app.speaking || app.quadrant!=1)throw std::runtime_error("Cannot choose voice");
    shot("voice-wheel");
    shot("voice-wheel-small",960);
    press(SDL_SCANCODE_T,false);
    app.update(.021f);
    shot("voice-line");
}
} // namespace dc
