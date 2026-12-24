#pragma once
#include "render.hpp"

namespace dc::drawing {
struct Point { float x,y; };

// Use the solid texel of the UI atlas. The figure, gauges and type all
// go into the normal UI batch, after the camera and weather passes.
struct Strokes {
    Ui &ui;
    explicit Strokes(Ui &target):ui(target) {}
    void quad(Point a,Point b,Point c,Point d,Color ink,float opacity=1) const {
        auto vertex=[&](Point p) {
            ui.data.push_back({p.x*2/ui.w-1,1-p.y*2/ui.h,8.f/1024,484.f/uiAtlasHeight,
                               ink.x,ink.y,ink.z,opacity});
        };
        vertex(a);vertex(b);vertex(c);
        vertex(c);vertex(d);vertex(a);
    }
    void stroke(Point a,Point b,float width,Color col,float opacity=1) const {
        const float dx=b.x-a.x, dy=b.y-a.y;
        const float length=std::sqrt(dx*dx+dy*dy);
        if(length<.001f)return;
        const float x=dx*width/(2*length), y=dy*width/(2*length);
        // Slightly extend square caps to close the joins at corners.
        a.x-=x*.43f; a.y-=y*.43f; b.x+=x*.43f; b.y+=y*.43f;
        quad({a.x-y,a.y+x},{a.x+y,a.y-x},{b.x+y,b.y-x},{b.x-y,b.y+x},col,opacity);
    }
    void arc(Point p,float r,float start,float span,float width,Color col) const {
        if(span<=0)return;
        const int steps=std::max(3,int(std::ceil(span*std::sqrt(r)/30)));
        auto edge=[&](int step,float size) {
            float radians=(start+span*step/steps)*(pi/180);
            return Point{p.x+size*std::sin(radians),p.y-size*std::cos(radians)};
        };
        Point a=edge(0,r-width*.5f),b=edge(0,r+width*.5f);
        for(int i=1;i<=steps;++i) {
            Point c=edge(i,r+width*.5f),d=edge(i,r-width*.5f);
            quad(a,b,c,d,col);
            a=d;b=c;
        }
    }
};
} // namespace dc::drawing
