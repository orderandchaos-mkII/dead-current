#include "app.hpp"
#include "raid-clock.hpp"
#include <iostream>
#include <stdexcept>
#include <zlib.h>

using namespace dc;
namespace {
#define CHECK(e) do { if(!(e)) throw std::runtime_error(std::to_string(__LINE__) + " " + #e); } while(false)
void key(App &app,SDL_Scancode code,bool repeat=false) {
    SDL_Event e{};
    e.type=SDL_EVENT_KEY_DOWN;
    e.key.scancode=code;
    e.key.repeat=repeat;
    app.event(e);
}
void pointer(App &app,Uint32 type,int x,int y) {
    SDL_Event e{};
    e.type=type;
    if(type==SDL_EVENT_MOUSE_MOTION) {
        e.motion.x=x;e.motion.y=y;
    } else {
        e.button.button=SDL_BUTTON_LEFT;
        e.button.x=x;e.button.y=y;
    }
    app.event(e);
}
void checkSheet(const string &root,int area) {
    static_assert(std::size(sheet::files)==districtCount);
    const auto &district=districts[area];
    vector<uint8_t> image(sheet::palette+sheet::cols*sheet::rows);
    gzFile file=gzopen((root+sheet::files[area]).c_str(),"rb");
    CHECK(file);
    CHECK(gzread(file,image.data(),image.size())==int(image.size()));
    CHECK(gzgetc(file)==-1 && gzeof(file));
    CHECK(gzclose(file)==Z_OK);
    // A swapped district, a mirrored axis or an outdated crop can all
    // decode cleanly. Each live landmark should land on its printed roof.
    for(auto &room:district.rooms) {
        int x=int((room.x/sheet::extent(area)+sheet::width*.5f)*sheet::density);
        int y=int((room.z/sheet::extent(area)+sheet::height*.5f)*sheet::density);
        CHECK(x>=0 && x<sheet::cols && y>=0 && y<sheet::rows);
        CHECK(image[sheet::palette+y*sheet::cols+x]/16==sheet::OpenRoof);
    }
    for(float width:{1080.f,1280.f,1728.f}) {
        const Bounds b=MapView::panel(width);
        MapView view;
        view.reset(area);
        for(auto points:{district.spawns,district.approaches})for(Vec point:points) {
            Vec q=view.screen(b,point);
            CHECK(b.hit(q.x,q.z) && dist(view.worldPoint(b,q),point)<.001f);
        }
        for(auto &exit:district.exits) {
            view.locate(b,exit);
            const Vec q=view.screen(b,exit);
            CHECK(q.x>b.x+10 && q.x<b.x+b.w-10 && q.z>b.y+10 && q.z<b.y+b.h-10);
        }
        view.reset(area);
        auto cursor=view.screen(b,{-15,17});
        view.magnify(b,cursor,4);
        CHECK(dist(view.worldPoint(b,cursor),{-15,17})<.001f);
        view.magnify(b,cursor,100);
        CHECK(view.zoom==MapView::maxZoom*view.extent);
        view.pan(b,{8000,-8000});
        Vec corner=view.worldPoint(b,{b.x+b.w-5,b.y+5});
        CHECK(corner.x<=sheet::width*.5f*view.extent+.01f && corner.z>=-sheet::height*.5f*view.extent-.01f);
        view.magnify(b,cursor,.01f);
        CHECK(view.zoom==1 && view.centre.len()<.001f);
    }
}
void checkSession(int area) {
    auto instance=std::make_unique<App>(1986);
    auto &app=*instance;
    auto &game=app.game;
    key(app,SDL_SCANCODE_M);
    CHECK(app.page==RaidMap && app.mapReturn==Base);
    key(app,SDL_SCANCODE_M,true);
    CHECK(app.page==RaidMap);
    CHECK(game.bits.district==mapSize::first);
    for(int retired:{-1,0,1,2,districtCount})CHECK(!game.selectDistrict(retired));
    CHECK(game.bits.district==mapSize::first);
    key(app,SDL_SCANCODE_LEFT);
    CHECK(game.bits.district==mapSize::blackpine);
    key(app,SDL_SCANCODE_RIGHT);
    CHECK(game.bits.district==mapSize::first);
    if(area!=mapSize::first)key(app,SDL_SCANCODE_RIGHT);
    CHECK(game.bits.district==area);
    CHECK(app.mapView.extent==sheet::extent(area));
    app.online=true;
    key(app,SDL_SCANCODE_LEFT);
    CHECK(game.bits.district==area);
    app.online=false;
    key(app,SDL_SCANCODE_ESCAPE);
    CHECK(app.page==Base);
    key(app,SDL_SCANCODE_RETURN);
    key(app,SDL_SCANCODE_M);
    key(app,SDL_SCANCODE_RETURN);
    CHECK(app.page==RaidMap && !app.alive);
    key(app,SDL_SCANCODE_M);
    CHECK(app.page==Briefing);
    key(app,SDL_SCANCODE_RETURN);
    app.update(.016f);
    CHECK(app.page==Raid && app.alive && game.bits.district==area);
    key(app,SDL_SCANCODE_O);
    key(app,SDL_SCANCODE_T);
    key(app,SDL_SCANCODE_M);
    CHECK(app.page==Raid && app.speaking);
    key(app,SDL_SCANCODE_ESCAPE);
    app.ads=app.fire=app.fired=true;
    key(app,SDL_SCANCODE_M);
    CHECK(app.page==RaidMap && app.mapReturn==Raid);
    CHECK(!app.ads && !app.fire && !app.fired && !app.speaking && !app.watchHold);
    const int start=game.time;
    const Vec here=app.me().pos;
    const float yaw=app.v.yaw;
    key(app,SDL_SCANCODE_F);
    CHECK(app.mapView.zoom>1);

    key(app,SDL_SCANCODE_RIGHT);
    key(app,SDL_SCANCODE_TAB);
    key(app,SDL_SCANCODE_O);
    key(app,SDL_SCANCODE_SPACE);
    app.update(.05f);
    CHECK(app.alive && app.page==RaidMap && !app.watchHold && game.bits.district==area);
    CHECK(game.time>start && dist(app.me().pos,here)<.001f && !app.me().jump);
    CHECK(app.v.yaw==yaw);
    key(app,SDL_SCANCODE_HOME);
    CHECK(app.mapView.zoom==1 && !app.mapView.centre.len());
    pointer(app,SDL_EVENT_MOUSE_MOTION,446,330);
    SDL_Event e{};
    e.type=SDL_EVENT_MOUSE_WHEEL;e.wheel.y=1;
    for(int n=0;n<3;n++)app.event(e);
    CHECK(app.mapView.zoom>2);
    const auto centre=app.mapView.centre;
    pointer(app,SDL_EVENT_MOUSE_BUTTON_DOWN,446,330);
    pointer(app,SDL_EVENT_MOUSE_MOTION,406,350);
    CHECK(app.mapView.dragging && !app.fire && !app.click);
    CHECK(app.mapView.centre.x>centre.x && app.mapView.centre.z<centre.z);
    e.type=SDL_EVENT_WINDOW_FOCUS_LOST;app.event(e);
    CHECK(!app.mapView.dragging && !app.focused);
    key(app,SDL_SCANCODE_M);
    CHECK(app.page==RaidMap);
    e.type=SDL_EVENT_WINDOW_FOCUS_GAINED;app.event(e);
    key(app,SDL_SCANCODE_ESCAPE);
    CHECK(app.page==Raid && app.focused && !app.fire);
    key(app,SDL_SCANCODE_M);
    const auto back=MapView::resume(app.ui.w);
    pointer(app,SDL_EVENT_MOUSE_BUTTON_DOWN,back.x+20,back.y+18);
    pointer(app,SDL_EVENT_MOUSE_BUTTON_UP,back.x+20,back.y+18);
    CHECK(app.page==Raid && !app.click && !app.fire && !app.fired);
    key(app,SDL_SCANCODE_H);key(app,SDL_SCANCODE_M);key(app,SDL_SCANCODE_M);
    CHECK(app.page==Help);
    key(app,SDL_SCANCODE_ESCAPE);
    key(app,SDL_SCANCODE_M);
    game.haunt.captive=app.id;
    app.update(0);
    CHECK(app.page==Raid);
    key(app,SDL_SCANCODE_M);
    CHECK(app.page==Raid);
    game.haunt.captive=-1;
    key(app,SDL_SCANCODE_M);
    CHECK(app.page==RaidMap);
    const RaidClock clock(game.time);
    const int service=serviceExit(game.bits), call=(service+1)%4;
    auto &pack=app.pack();
    pack.exits=1<<((service+2)%4);
    pack.calling=0;
    game.conditions.onCall=1<<call;
    game.conditions.serviceUntil=game.time+143;
    CHECK(clock.exitTicks(game,0,call)==-1 && clock.exitTicks(game,0,service)==-1);
    CHECK(clock.exitTicks(game,0,(service+2)%4)==clock.left);
    pack.calling=(1<<call)|(1<<service);
    CHECK(clock.exitTicks(game,0,service)==143 && clock.exitTicks(game,0,call)==clock.left);
    game.conditions.serviceUntil=game.time;
    CHECK(clock.exitTicks(game,0,service)==-1);
    pack.exits|=1<<service;
    CHECK(clock.exitTicks(game,0,service)==clock.left);
    CHECK(game.command(0,{Action::Abandon}));
    app.update(.01f);
    CHECK(!app.alive && app.page==Debrief);
}
}

int main(int argc,char **argv) {
    CHECK(argc==2);
    const char *cardinal[]={"N","E","S","W"};
    for(int i=0;i<4;i++) {
        float yaw=i*pi*.5f;
        CHECK(Bearing(front(yaw)).degrees==90*i);
        CHECK(Bearing(yaw).direction()==string(cardinal[i]));
        CHECK(Bearing(yaw-2*pi).degrees==90*i);
    }
    for(int area:dc::mapSize::rotation) {
        checkSheet(argv[1],area);
        checkSession(area);
    }
    std::cout<<"District sheets, compass, projection, input, live clock and private exits passed.\n";
}
