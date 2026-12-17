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
        app.ui.w=float(w);
        app.scene.render(app.game,app.id,app.v,w,720);
        app.draw();
        Sheet frame(w,720);
        frame.take(0,0,w,720);
        frame.save(folder+name);
    };
    app.v.time=2;
    shot("safehouse");
    app.show(FieldGuide);
    for (int i=0;i<bestiary::count;++i) {
        app.report=i;
        shot(i?"guide-"+std::to_string(i):"horror-guide");
    }
    app.show(Base);
    press(SDL_SCANCODE_R);
    if(app.page!=Roster)throw std::runtime_error("Cannot choose raider");
    shot("roster");
    press(SDL_SCANCODE_RIGHT);
    press(SDL_SCANCODE_1);
    shot("roster-small",960);
    press(SDL_SCANCODE_RETURN);
    if(app.page!=Base || app.user().raider!=1)throw std::runtime_error("Cannot set raider");
    app.show(Briefing);
    app.deploy();
    app.update(.021f);
    app.message=0;
    if(app.page!=Raid || app.character()!=1)throw std::runtime_error("Wrong raider");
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
