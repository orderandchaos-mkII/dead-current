#include "archive.hpp"
#include "app.hpp"
#include "relay.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <zlib.h>

using namespace dc;
namespace {
#define CHECK(expr)                                                                                        \
    do {                                                                                                   \
        if (!(expr))                                                                                       \
            throw std::runtime_error(std::to_string(__LINE__) + " " + #expr);                              \
    } while (false)
struct TempFile {
    string path = (std::filesystem::temp_directory_path() /
                   ("dc-folio-" + std::to_string(std::random_device{}()) + ".bin"))
                      .string();
    ~TempFile() { std::remove(path.c_str()); }
};

// One full body and two alternates. All other slots are deliberately blank.
void fixture(const string &path) {
    vector<uint8_t> data(folio::header);
    std::memcpy(data.data(), "DCF8", 4);
    for (int i = 0; i < folio::slots; ++i) {
        int view = folio::group(i);
        if (i % folio::count == 0) {
            vector<uint8_t> indexed(folio::bytes(view), 1);
            indexed[3] = uint8_t(10 + view);
            indexed[4] = 85;
            indexed[5] = 213;
            auto pos = data.size();
            auto length = compressBound(indexed.size());
            data.resize(pos + length);
            CHECK(compress(data.data() + pos, &length, indexed.data(), indexed.size()) == Z_OK);
            data.resize(pos + length);
        }
        for (int j = 0; j < 4; ++j)
            data[4 + 4 * i + j] = uint8_t(data.size() >> (8 * j));
    }
    std::ofstream out(path, std::ios::binary);
    CHECK(out.write(reinterpret_cast<const char *>(data.data()), data.size()));
}
void storage(const string &path) {
    vector<uint8_t> rgb;
    for (int view = 0; view < 3; ++view) {
        CHECK(folio::read(path, 0, view, rgb));
        CHECK(rgb.size() == size_t(3 * folio::width * folio::height(view)));
        CHECK(rgb[0] == 10 + view && rgb[1] == 85 && rgb.back() == 213);
    }
    CHECK(!folio::read(path, 0, 3, rgb) && rgb.empty());
    CHECK(!folio::read(path, -1, 0, rgb));
    CHECK(!folio::read(path, folio::count, 0, rgb));
    CHECK(!folio::available(path, 1, 1));
    TempFile malformed;
    std::ofstream(malformed.path) << "DCF8";
    CHECK(!folio::available(malformed.path, 0, 0));
    TempFile truncated;
    fixture(truncated.path);
    std::filesystem::resize_file(truncated.path, folio::header);
    CHECK(!folio::available(truncated.path, 0, 0));
    TempFile corrupt;
    fixture(corrupt.path);
    std::fstream out(corrupt.path, std::ios::in | std::ios::out | std::ios::binary);
    out.seekp(folio::header);
    out.put(0);
    out.close();
    CHECK(!folio::read(corrupt.path, 0, 0, rgb));
    CHECK(folio::read(corrupt.path, 0, 1, rgb));
}
void navigation(const string &path) {
    App app(1986);
    auto &ui = app.ui;
    ui.platePath = path;
    auto key = [&](SDL_Scancode code, bool repeat=false) {
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.scancode = code;
        e.key.repeat = repeat;
        app.event(e);
    };
    auto click = [&](int x, int y) {
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.x = x;
        e.button.y = y;
        app.event(e);
        if (app.page == Base)
            app.base();
        else if (app.page == FieldGuide)
            app.fieldGuide();
        else if (app.page == Relay)
            app.relayLog();
        else
            app.archive();
        ui.data.clear();
    };
    click(422, 666);
    CHECK(app.page == Archive && !app.click);
    CHECK(!ui.plate(0, 0, 0, 0, 240, 360) && ui.plateIndex == -1);
    click(150, 200);
    click(150, 310);
    CHECK(app.page == Shop && app.vendor == 1);
    app.visit(3);
    CHECK(app.vendor == 0 && app.contract == 3);
    app.mx = 412;
    app.my = 166;
    app.click = true;
    app.trade();
    CHECK(app.page == Archive && app.archiveId == 0 && app.archiveView == 0);
    click(150, 310);
    CHECK(app.page == Shop && app.vendor == 0 && app.contract == 3);
    app.show(Archive);
    click(1148, 474);
    CHECK(app.archiveView == 1);
    click(1100, 522);
    CHECK(app.archiveView == 2);
    key(SDL_SCANCODE_SPACE);
    CHECK(app.archiveView == 0);
    key(SDL_SCANCODE_2);
    CHECK(app.archiveView == 1);
    key(SDL_SCANCODE_RIGHT);
    CHECK(app.archiveId == 1 && app.archiveView == 0);
    key(SDL_SCANCODE_2);
    CHECK(app.archiveView == 0);
    click(788, 37);
    CHECK(app.archiveId == 9);
    click(150, 145 + 36 * 6);
    CHECK(app.archiveId == 15);
    key(SDL_SCANCODE_RIGHT);
    CHECK(app.archiveId==15 && app.archiveView==0 && app.archiveForm==1);
    key(SDL_SCANCODE_LEFT);
    CHECK(app.archiveId==15 && app.archiveForm==0);
    // The tape deck is independent of the illustration pack. The fixture
    // intentionally leaves both Hollow pictures blank.
    auto &m=app.audio.mixer;
    auto playing=[&](Sound s) {
        return std::count_if(m.voices.begin(),m.voices.end(),
                             [&](const auto &v) { return v.data==&m.bank[int(s)]; });
    };
    click(1100,522);
    CHECK(app.archiveView==2 && app.archiveForm==0 && !playing(Sound::BreathRasp));
    key(SDL_SCANCODE_Q);
    key(SDL_SCANCODE_Q,true);
    CHECK(playing(Sound::BreathRasp)==1);
    key(SDL_SCANCODE_E);
    CHECK(!playing(Sound::BreathRasp) && playing(Sound::RushTell)==1);
    key(SDL_SCANCODE_E);
    CHECK(!playing(Sound::RushTell));
    key(SDL_SCANCODE_LEFT);
    CHECK(app.archiveForm==3 && app.archiveId==15);
    key(SDL_SCANCODE_RIGHT);
    CHECK(app.archiveForm==0 && app.archiveId==15);
    click(604,591);
    CHECK(app.archiveForm==2 && app.archiveEnvelope==2);
    const auto yaw=app.archiveYaw, bearing=app.archiveBearing;
    click(550,301);
    CHECK(app.archiveDrag);
    SDL_Event motion{};
    motion.type=SDL_EVENT_MOUSE_MOTION;
    motion.motion.xrel=20;
    app.event(motion);
    CHECK(app.archiveYaw==yaw && app.archiveBearing>bearing+.2f);
    key(SDL_SCANCODE_A);
    CHECK(std::abs(bearing-app.archiveBearing)<.0001f);
    click(841,316);
    CHECK(playing(Sound::BreathHalo)==1);
    click(881,376);
    CHECK(!playing(Sound::BreathHalo) && playing(Sound::ArcTell)==1);
    float block[960];
    for (size_t i=0;i<=m.bank[int(Sound::ArcTell)].size();i+=480) m.mix(block,480);
    app.archive();
    CHECK(!playing(Sound::ArcTell)); // Viewing the model never auto-replays.
    key(SDL_SCANCODE_E);
    SDL_Event focus{};
    focus.type=SDL_EVENT_WINDOW_FOCUS_LOST;
    app.event(focus);
    CHECK(!playing(Sound::ArcTell) && !app.archiveDrag);
    focus.type=SDL_EVENT_WINDOW_FOCUS_GAINED;
    app.event(focus);
    key(SDL_SCANCODE_Q);
    key(SDL_SCANCODE_RIGHT);
    CHECK(!playing(Sound::BreathHalo) && app.archiveForm==3);
    key(SDL_SCANCODE_Q);
    CHECK(playing(Sound::BreathCanker)==1);
    click(959, 37);
    CHECK(app.archiveId == folio::authority && app.archiveView==0 && !playing(Sound::BreathCanker));
    click(975, 666);
    CHECK(app.archiveId == folio::authority-1);
    click(1155, 666);
    CHECK(app.archiveId == folio::authority);
    click(454, 37);
    key(SDL_SCANCODE_LEFT);
    CHECK(app.archiveId == folio::count - 1);
    SDL_Event wheel{};
    wheel.type = SDL_EVENT_MOUSE_WHEEL;
    wheel.wheel.y = -1;
    app.event(wheel);
    CHECK(app.archiveId == 0);
    click(132, 666);
    CHECK(app.page == Base);
    app.show(Archive);
    key(SDL_SCANCODE_ESCAPE);
    CHECK(app.page == Base);
    click(583,665);
    CHECK(app.page==Relay && app.leaf==0);
    // The public log follows TIMELINE.md. Only the recovery is behind the final unlock.
    CHECK(relay::openLeaves==8);
    CHECK(string(relay::records[0].source).find("22 NOV 1980")==0);
    CHECK(string(relay::records[3].title)=="The Rip");
    CHECK(string(relay::records[3].source)=="26 NOV 1980   /   02:18");
    CHECK(string(relay::records[6].source).find("1982")==0);
    CHECK(string(relay::records[relay::openLeaves-1].source).find("26 NOV 1991")==0);
    CHECK(string(relay::records[relay::last].source).find("26 NOV 1991")==0);
    key(SDL_SCANCODE_LEFT);
    CHECK(app.leaf==relay::openLeaves-1);
    key(SDL_SCANCODE_RIGHT);
    CHECK(app.leaf==0);
    for(int mask=0;mask<=storyMask;++mask) {
        for(int i=0;i<relay::total;++i){
            const bool unlocked=i<relay::openLeaves ||
                (i==relay::last ? mask==storyMask : bool(mask & (1<<(i-relay::openLeaves))));
            CHECK(relay::available(i,mask)==unlocked);
            CHECK(relay::available(i,mask|(jobMask^storyMask))==unlocked);
        }
    }
    for(int mask:{0,1,7,(1<<8)-1,storyMask,jobMask}) {
        app.user().done=mask;
        app.leaf=0;
        for (int i=1;i<relay::total;i++) {
            bool unlocked=i<relay::openLeaves ||
                (i==relay::last ? (mask&storyMask)==storyMask : bool(mask & (1<<(i-relay::openLeaves))));
            CHECK(relay::available(i,mask)==unlocked);
            if (unlocked) {
                key(SDL_SCANCODE_DOWN);
                CHECK(app.leaf==i && folio::count>relay::records[i].plate);
            }
        }
        key(SDL_SCANCODE_DOWN);
        CHECK(app.leaf==0);
    }
    app.user().done=0;
    click(100,relay::rowTop(relay::openLeaves)+10);
    CHECK(app.page==Shop && app.contract==0);
    app.user().done=1;
    app.mx=153; app.my=574; app.click=true;
    app.trade();
    CHECK(app.page==Relay && app.leaf==relay::openLeaves);
    app.user().done=0;
    app.relayLog();
    CHECK(app.leaf==0);
    key(SDL_SCANCODE_ESCAPE);
    CHECK(app.page==Base);
    app.show(Archive);
    click(1150,37);
    CHECK(app.archiveId==folio::preview);
    click(146,200);
    CHECK(app.archiveId==folio::preview+1);
    click(790,36);
    click(141,594);
    CHECK(app.page==FieldGuide && app.report==4);
    key(SDL_SCANCODE_RIGHT);
    CHECK(app.report==5);
    for(int j=6;j<15;++j) {
        key(SDL_SCANCODE_RIGHT);
        CHECK(app.report==j);
    }
    key(SDL_SCANCODE_RIGHT);
    CHECK(app.report==0);
    key(SDL_SCANCODE_RETURN);
    CHECK(app.page==Archive && app.archiveId==15 && app.archiveView==2 && app.archiveForm==0);
    auto reel=[&]() {
        const vector<float> *track=nullptr;
        for(const auto &voice:m.voices)if(voice.owner==-2 && voice.data) {
            CHECK(!track && !voice.data->empty());
            track=voice.data;
        }
        return track;
    };
    for(int j=9;j<folio::authority;++j)if(folio::creature(j)) {
        click(150,145+36*(j-9));
        key(SDL_SCANCODE_3);
        app.archive();
        ui.data.clear();
        CHECK(app.archiveId==j && app.archiveView==2 && !reel());
        app.v.time+=2;
        key(SDL_SCANCODE_Q);
        const auto *idle=reel();
        CHECK(idle && app.archiveClip==0 && app.archiveStart==app.v.time);
        key(SDL_SCANCODE_Q,true);
        CHECK(reel()==idle);
        app.v.time+=1;
        key(SDL_SCANCODE_E);
        CHECK(reel() && reel()!=idle && app.archiveClip==(j==10?1:3) && app.archiveStart==app.v.time);
        key(SDL_SCANCODE_E);
        CHECK(!reel());
        key(SDL_SCANCODE_E);
        click(145,592);
        CHECK(app.page==FieldGuide && !reel());
        click(145,590);
        CHECK(app.page==Archive && app.archiveId==j && app.archiveView==2 && !reel());
        key(SDL_SCANCODE_Q);
    }
    app.alive = true;
    app.show(Archive);
    app.archive();
    CHECK(app.page == Help);
}
} // namespace

int main(int argc, char **argv) {
    try {
        TempFile file;
        fixture(file.path);
        storage(file.path);
        navigation(file.path);
        if (argc > 1) {
            vector<uint8_t> rgb;
            int heads = 0;
            for (int id = 0; id < folio::count; ++id) {
                CHECK(folio::read(argv[1], id, 0, rgb));
                if (folio::available(argv[1], id, 1)) {
                    CHECK(folio::read(argv[1], id, 1, rgb));
                    ++heads;
                }
                CHECK(folio::read(argv[1], id, 2, rgb) == (id < 3));
            }
            CHECK(heads == folio::count);
            for(int id=0;id<folio::places;id++) {
                CHECK(folio::read(argv[1],id,folio::district,rgb));
                CHECK(rgb.size()==3*folio::width*folio::width);
            }
            CHECK(!folio::available(argv[1],folio::places,folio::district));
            static_assert(folio::papers==FerrySlip-RelaySlip+1);
            vector<vector<uint8_t>> slips;
            for(int id=0;id<folio::papers;++id) {
                CHECK(folio::read(argv[1],id,folio::paper,rgb));
                CHECK(rgb.size()==3*folio::width*folio::width);
                for(const auto &other:slips)CHECK(other!=rgb);
                slips.push_back(rgb);
            }
            CHECK(!folio::available(argv[1],folio::papers,folio::paper));
            for(int view:{folio::study,folio::formHead}) {
                vector<vector<uint8_t>> prints;
                CHECK(folio::read(argv[1],15,view==folio::study?0:1,rgb));
                prints.push_back(rgb);
                for (int id=0;id<=folio::forms;id++) {
                    CHECK(folio::read(argv[1],id,view,rgb)==(id>0 && id<folio::forms));
                    if(rgb.empty())continue;
                    CHECK(rgb.size()==3*folio::width*folio::height(view));
                    for(const auto &other:prints)CHECK(other!=rgb);
                    prints.push_back(rgb);
                }
                CHECK(prints.size()==folio::forms);
            }
            std::cout << "Decoded " << folio::count << " full bodies, " << heads << " headshots and 3 first editions\n";
        }
        std::cout << "Field archive navigation, lookup and corruption checks passed\n";
    } catch (const std::exception &e) {
        std::cerr << "Archive test failed at " << e.what() << '\n';
        return 1;
    }
}
