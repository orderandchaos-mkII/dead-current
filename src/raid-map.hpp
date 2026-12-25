#pragma once
#include "game.hpp"
#include "inventory.hpp"
#include "map-sheet.hpp"

namespace dc {
// front(0) is -Z in the simulation and on every north-up survey.
struct Bearing {
    int degrees;
    explicit Bearing(float yaw):degrees((int(std::round(yaw*180/pi))%360+360)%360) {}
    explicit Bearing(Vec path):Bearing(std::atan2(path.x,-path.z)) {}
    const char *direction() const {
        static constexpr const char *dirs[]={"N","NE","E","SE","S","SW","W","NW"};
        return dirs[((degrees+22)/45)%8];
    }
    string digits() const {return std::to_string(1000+degrees).substr(1);}
};

// Screen bounds use the same 720-line coordinates as all pointer events.
// In the field the X axis runs east, Z runs south. Never stretch a sheet
// to the user's aspect ratio, even at the limit of a pan.
struct MapView {
    static constexpr float maxZoom=5;
    Vec centre{}, last{};
    float zoom=1;
    bool dragging=false;
    float extent=1.f;
    void reset(int area) {
        *this={};
        extent=sheet::extent(area);
    }

    static Bounds panel(float width) {
        return {52,26,width-104-24-std::clamp(width*.31f,334.f,440.f),610};
    }
    static Bounds resume(float width) {
        const Bounds b=panel(width);
        float x=b.x+b.w+24;
        return {x,650,width-52-x,42};
    }
    static Vec middle(Bounds b) {return {b.x+b.w*.5f,b.y+b.h*.5f};}
    float scale(Bounds b) const {
        return (zoom/extent)*std::min((b.h-10)/sheet::height,(b.w-10)/sheet::width);
    }
    Vec screen(Bounds b,Vec point) const {return middle(b)+(point-centre)*scale(b);}
    Vec worldPoint(Bounds b,Vec point) const {return centre+(point-middle(b))*(1/scale(b));}
    void confine(Bounds b) {
        float x=std::max(0.f,(sheet::width*extent-(b.w-10)/scale(b))*.5f);
        float z=std::max(0.f,(sheet::height*extent-(b.h-10)/scale(b))*.5f);
        centre={std::clamp(centre.x,-x,x),std::clamp(centre.z,-z,z)};
    }
    void magnify(Bounds b,Vec pointer,float factor) {
        const Vec target=worldPoint(b,pointer);
        zoom=std::clamp(zoom*factor,1.f,maxZoom*extent);
        centre=centre+(target-worldPoint(b,pointer));
        confine(b);
    }
    void pan(Bounds b,Vec pixels) {
        centre=centre+pixels*(1/scale(b));
        confine(b);
    }
    void locate(Bounds b,Vec point) {
        zoom=std::max(zoom,2.5f);
        centre=point;
        confine(b);
    }
};
} // namespace dc
