// Dead Current / First light. One virtual 1920 x 1080 camera, scaled at print time.
#pragma once
#include "../dead-air/ink.hpp"
#include <thread>
#include <atomic>

namespace first {
using namespace reel;
using V=film::Point;
using P=film::Stroke;
inline V operator+(V a,V b){return {a.x+b.x,a.y+b.y};}
inline V operator-(V a,V b){return {a.x-b.x,a.y-b.y};}
inline V operator*(V a,float b){return {a.x*b,a.y*b};}
inline V mix(V a,V b,float t){return a+(b-a)*t;}
inline V unit(float a){return {cosf(a),sinf(a)};}
inline float sq(float a){return a*a;}
inline float frac(float a){return a-floorf(a);}
constexpr int black=0x07070b, night=0x0c1220,blue=0x002f52, teal=0x087289,
    cyan=0x16ebf7, ice=0xa0fcfc, rag=0xffebdc, rose=0xff006d, raspberry=0xa21051;
inline int blend(int a,int b,float t) {
    t=sat(t);
    return int(lerp(a>>16,b>>16,t))<<16 | int(lerp(a>>8&255,b>>8&255,t))<<8 | int(lerp(a&255,b&255,t));
}
inline V cubic(V a,V b,V c,V d,float t){
    float h=1-t;
    return a*(h*h*h)+b*(3*t*h*h)+c*(3*t*t*h)+d*(t*t*t);
}
struct XYZ {float x,y,z;};
inline XYZ operator+(XYZ a,XYZ b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline XYZ operator*(XYZ a,float b){return {a.x*b,a.y*b,a.z*b};}
inline float dot(XYZ a,XYZ b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline XYZ normal(XYZ a){return a*(1.f/sqrtf(dot(a,a)));}
inline XYZ yaw(XYZ a,float t){return {a.x*cosf(t)+a.z*sinf(t),a.y,a.z*cosf(t)-a.x*sinf(t)};}
inline XYZ pitch(XYZ a,float t){return {a.x,a.y*cosf(t)-a.z*sinf(t),a.z*cosf(t)+a.y*sinf(t)};}

struct Noise {
    static const int size=512;
    vector<float> r;
    Noise():r(size*size){
        for(unsigned i=0;i<r.size();i++)r[i]=rand01(i);
    }
    float at(float x,float y)const{
        int i=int(floorf(x)),j=int(floorf(y));
        float a=x-i,b=y-j;
        a=a*a*(3-2*a);b=b*b*(3-2*b);
        int left=i&511,right=(i+1)&511,top=(j&511)<<9,bottom=((j+1)&511)<<9;
        return lerp(lerp(r[top+left],r[top+right],a),lerp(r[bottom+left],r[bottom+right],a),b);
    }
    float field(float x,float y)const{
        return .51f*at(x,y)+.27f*at(-2.1f*y,2.1f*x)+.14f*at(x*4.6f,y*4.6f)+.08f*at(9.8f*y,-9.8f*x);
    }
};
struct Library {
    Fonts fonts;
    Noise n;
    map<string,Surface> plates;
    Surface plate(string name){
        if(!plates.count(name))plates.emplace(name,png("art/first-light/"+name+".png"));
        return plates[name];
    }
};
struct Camera :Ink {
    Library &lib;
    const Noise &noise;
    int W,H,frameNo;
    float t;
    Camera(Library &lib,int w,int n):Ink(lib.fonts,w,w*9/16,1920),lib(lib),noise(lib.n),W(w),H(w*9/16),frameNo(n),t(n/24.f){}
    void hold(const string &name){
        auto p=lib.plate(name);
        float w=max(1920.f,1080.f*width(p)/height(p));
        image(p,(1920-w)*.5f,(1080-w*height(p)/width(p))*.5f,w);
    }
    void pathLine(const P& p,float size,int colour,float opacity=1,bool close=false){
        if(p.size()<2)return;
        set(colour,opacity);cairo_new_path(c);cairo_move_to(c,p.front().x,p.front().y);
        for(size_t i=1;i<p.size();i++)cairo_line_to(c,p[i].x,p[i].y);
        if(close)cairo_close_path(c);
        cairo_set_line_width(c,size);cairo_stroke(c);
    }
    void stroke(V a,V b,float w,int col,float alpha=1){line(a.x,a.y,b.x,b.y,w,col,alpha);}
    void tapered(V a,V b,float w,int col,float alpha=1){
        float u=b.x-a.x,v=b.y-a.y;
        V side=V{v,-u}*(w*.5f/sqrtf(.0001f+sq(u)+sq(v)));
        poly({a,b+side,b-side},col,alpha);
    }
    void clip(const P &p){path(p);cairo_clip(c);}
    void add(){cairo_set_operator(c,CAIRO_OPERATOR_ADD);}
    void flint(V v,float r,int col,float alpha=1,float squash=1){
        float a=r*.078f;
        poly({v+V{-r,0},v+V{-a,-a},v+V{0,-r*squash},v+V{a,-a},
              v+V{r,0},v+V{a,a},v+V{0,r*squash},v+V{-a,a}},col,alpha);
    }
    void disc(V v,float r,int col,float alpha=1,float w=0){circ(v.x,v.y,r,col,alpha,w);}
    void halo(V v,float r,int col,float alpha){
        Scoped scope(c);
        cairo_rectangle(c,v.x-r,v.y-r,2*r,2*r);cairo_clip(c);glow(v.x,v.y,r,col,alpha);
    }
    void letter(string msg,float x,float y,int col=rag,float size=30,float track=3,float align=0){
        text(msg,x,y,size,col,align,track,1);
    }
    void stars(float secs,float zoom=1,float vanX=960,float vanY=540) {
        for(int i=0;i<1950;i++){
            float depth=.25f+noise.r[8000+i]*1.4f;
            float x=vanX+((noise.r[2000+i]-.5f)*3000+secs*4)*zoom/depth;
            float y=vanY+((noise.r[4000+i]-.5f)*1750-secs)*zoom/depth;
            if(x<-35||x>1955||y<-35||y>1115)continue;
            float r=.45f+1.6f*sq(noise.r[6000+i])/depth;
            int col=i%6?rag:cyan;
            if(i%71==6)flint({x,y},r*6,col,.89f,.74f);
            else circ(x,y,r,col,.26f+noise.r[17000+i]*.58f);
        }
    }
    template<class Fn> void scan(Fn sample){
        auto base=(uint32_t*)bytes(frame);
        int stride=cairo_image_surface_get_stride(frame.get())/4;
        atomic<int> row{0};
        auto draw=[&]{
            for(int first;(first=row.fetch_add(8))<H;){
                for(int y=first;y<min(H,first+8);y++){
                    auto dest=base+y*stride;
                    float j=(y+.5f)*1920/W;
                    for(int x=0;x<W;x++) {
                        float i=(x+.5f)*1920/W;
                        dest[x]=0xff000000u|sample(i,j,dest[x]&0xffffff);
                    }
                }
            }
        };
        vector<thread> pool;
        for(unsigned i=1;i<clamp(thread::hardware_concurrency(),2u,8u);i++)pool.emplace_back(draw);
        draw();
        for(auto &p:pool)p.join();
        cairo_surface_mark_dirty(frame.get());
    }
    void rainfall(float secs,float sideways=0,float opacity=1,float strength=1);
    void label(string over,string title,float start,int px=112,int py=898);
    void endcard(float pos);
    void beam(float pos);
    void collision(float pos);
    void tracking(float pos);
    void sun(float pos,bool jet);
    void earth(float pos);
    void road(float pos);
    void board(const string &key,float pos);
    void noir(const string &key,float pos);
    void expose(const string &key,float pos,bool captions);
};
} // namespace first
