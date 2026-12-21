#pragma once
#include "stills.hpp"
#include "archive.hpp"

namespace dc {
// Advance the ordinary one-shot voice on the silent capture device. Both
// the warning pose and the trace on the tape use this same playhead.
inline void recordingStills(App &app, const string &folder) {
    constexpr int w=stillWidth, h=stillHeight;
    ultraStill(app.v,false);
    auto key=[&](SDL_Scancode code) {
        SDL_Event e{};
        e.type=SDL_EVENT_KEY_DOWN;
        e.key.scancode=code;
        app.event(e);
    };
    app.show(Archive);
    app.archiveId=15;
    app.archiveView=0;
    key(SDL_SCANCODE_3);
    constexpr const char *names[]={"rasp","venin","halo","canker"};
    constexpr float angles[]={-.29f,.18f,-.22f,.26f};
    for (int form=0;form<4;++form) {
        if (form) key(SDL_SCANCODE_RIGHT);
        if (app.archiveView!=2 || app.archiveForm!=form)
            throw std::runtime_error("Cannot select Hollow recording");
        app.archiveBearing=angles[form];
        app.v.time=1.2f+form*1.3f;
        key(SDL_SCANCODE_E);
        auto &m=app.audio.mixer;
        auto &wave=m.bank[int(Sound::RushTell)+form];
        float block[960];
        for (int remaining=int(wave.size()*.7f);remaining>0;remaining-=480)
            m.mix(block,std::min(480,remaining));
        if (std::none_of(m.voices.begin(),m.voices.end(),[&](const auto &v) {return v.data==&wave;}))
            throw std::runtime_error("Missing Hollow warning playback");
        app.scene.render(app.game,0,app.v,w,h);
        app.draw();
        if (glGetError()!=GL_NO_ERROR) throw std::runtime_error("Recording render failed");
        Sheet frame(w,h);
        frame.take(0,0,w,h);
        frame.save(folder+"recording-"+names[form]);
        for(int v=0;v<=1;++v) {
            key(v?SDL_SCANCODE_2:SDL_SCANCODE_1);
            app.scene.render(app.game,0,app.v,w,h);
            app.draw();
            int view=form ? (v?folio::formHead:folio::study) : v;
            if (app.archiveView!=v || app.archiveForm!=form ||
                app.ui.plateIndex!=folio::slot(form?form:15,view) || glGetError()!=GL_NO_ERROR)
                throw std::runtime_error("Missing Hollow illustration");
            frame.take(0,0,w,h);
            frame.save(folder+(v?"head-":"body-")+names[form]);
        }
        key(SDL_SCANCODE_3);
    }
    key(SDL_SCANCODE_ESCAPE);
}
} // namespace dc
