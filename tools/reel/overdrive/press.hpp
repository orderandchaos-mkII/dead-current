#pragma once
#include "../seven/display.hpp"
#include <cairo-ft.h>
#include <webp/decode.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
namespace od {
using namespace std;
constexpr double pi=3.141592653589793;
constexpr float rad=pi/180;
constexpr int paper=0xfff3d8, black=0x0d081a, dark=0x13112a, hot=0xff275e, mint=0x50ffd7, gold=0xffc452;
constexpr const char *tmp="build/overdrive/";
constexpr const char *out="captures/local/overdrive/";
float sat(float q){return clamp(q,0.f,1.f);}
float smooth(float a,float b,float x){float s=sat((x-a)/(b-a));return s*s*(3-2*s);}
float fast(float a,float b,float x){float s=1-sat((x-a)/(b-a));return 1-s*s*s;}
float frac(float x){return x-floorf(x);}
float lerp(float x,float y,float a){return x+a*(y-x);}
float rnd(uint32_t v){v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;v^=v>>16;return (v>>8)*0x1p-24f;}
int channel(float a){return clamp(int(a+.5f),0,255);}
int rgb(float r,float g,float b){return (channel(r)<<16)|(channel(g)<<8)|channel(b);}
int blend(int c,int p,float k){
 int a=int(sat(k)*256),b=256-a;
 return (((((c&0xff00ff)*uint32_t(b)+(p&0xff00ff)*uint32_t(a))>>8)&0xff00ff)|
         ((((c&0xff00)*b+(p&0xff00)*a)>>8)&0xff00));
}
int red(int c){return c>>16&255;}
int green(int c){return c>>8&255;}
int blue(int c){return c&255;}
string upper(string s){for(auto &c:s)c=toupper((unsigned char)c);return s;}
string pad(int n,int width=2){string s=to_string(n);return string(max(0,width-int(s.size())),'0')+s;}
string number(int n){if(n<1000)return to_string(n);return number(n/1000)+","+pad(n%1000,3);}
string contents(string p){
 ifstream file(p,ios::binary);if(!file)throw runtime_error("Missing "+p);
 return {istreambuf_iterator<char>(file),{}};
}
struct Pt{
 float x,y;
 Pt operator+(Pt b)const{return {x+b.x,y+b.y};}
 Pt operator-(Pt b)const{return {x-b.x,y-b.y};}
 Pt operator*(float k)const{return {x*k,y*k};}
};
struct Art{
 cairo_surface_t *s=nullptr;
 int w=0,h=0;
 explicit Art(const string &file){
  if(file.size()>5&&file.substr(file.size()-5)==".webp"){
   auto bytes=contents(file);auto src=(const uint8_t*)bytes.data();
   auto decoded=WebPDecodeBGRA(src,bytes.size(),&w,&h);
   if(!decoded)throw runtime_error(file);
   s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,w,h);
   auto dst=(uint32_t*)cairo_image_surface_get_data(s);
   for(int i=0;i<w*h;i++){
    int a=decoded[4*i+3];
    dst[i]=(uint32_t(a)<<24)|uint32_t(rgb(decoded[4*i+2]*a/255.f,decoded[4*i+1]*a/255.f,decoded[4*i]*a/255.f));
   }
   cairo_surface_mark_dirty(s);WebPFree(decoded);
  }else s=cairo_image_surface_create_from_png(file.c_str());
  if(cairo_surface_status(s))throw runtime_error(file+" read failure");
  w=cairo_image_surface_get_width(s);h=cairo_image_surface_get_height(s);cairo_surface_flush(s);
 }
 ~Art(){if(s)cairo_surface_destroy(s);}
 Art(const Art&)=delete;
};
map<string,unique_ptr<Art>> gallery;
void art(string name,string path){gallery.emplace(name,make_unique<Art>(path));}
const Art& art(string name){return *gallery.at(name);}
// Keep the underlying FreeType data alive for the lifetime of Cairo's
// scaled font cache, even when the rendering thread has finished.
struct Font{
 struct Source{
  FT_Library library{};
  FT_Face face{};
  ~Source(){if(face)FT_Done_Face(face);if(library)FT_Done_FreeType(library);}
 };
 cairo_font_face_t *f;
 explicit Font(string file){
  static cairo_user_data_key_t key;
  auto src=make_unique<Source>();
  if(FT_Init_FreeType(&src->library)||FT_New_Face(src->library,file.c_str(),0,&src->face))throw runtime_error(file);
  f=cairo_ft_font_face_create_for_ft_face(src->face,FT_LOAD_NO_HINTING|FT_LOAD_NO_BITMAP);
  if(cairo_font_face_status(f)||cairo_font_face_set_user_data(f,&key,src.get(),[](void *p){delete static_cast<Source*>(p);})){
   cairo_font_face_destroy(f);throw runtime_error("Could not attach font "+file);
  }
  src.release();
 }
 ~Font(){cairo_font_face_destroy(f);}
};
cairo_font_face_t* font(int kind=0){
 thread_local Font mono("assets/fonts/OverpassMono-Bold.ttf"),headline("docs/fonts/Anton-Regular.ttf"),body("assets/fonts/Inter-SemiBold.ttf");
 return (kind==1?headline:kind==2?body:mono).f;
}
void stop(cairo_pattern_t *g,float t,int c,float a=1){
 cairo_pattern_add_color_stop_rgba(g,t,red(c)/255.,green(c)/255.,blue(c)/255.,sat(a));
}
struct Canvas{
 int w,h;
 vector<uint32_t> pix;
 cairo_surface_t *s;
 cairo_t *p;
 Canvas(int width,int height):w(width),h(height),pix(w*h,0xff0c0915){
  s=cairo_image_surface_create_for_data((uint8_t*)pix.data(),CAIRO_FORMAT_ARGB32,w,h,4*w);
  p=cairo_create(s);
  cairo_set_fill_rule(p,CAIRO_FILL_RULE_EVEN_ODD);
  cairo_set_line_join(p,CAIRO_LINE_JOIN_ROUND);
  cairo_font_options_t *opts=cairo_font_options_create();
  cairo_font_options_set_hint_style(opts,CAIRO_HINT_STYLE_NONE);
  cairo_font_options_set_antialias(opts,CAIRO_ANTIALIAS_GRAY);
  cairo_font_options_set_hint_metrics(opts,CAIRO_HINT_METRICS_OFF);
  cairo_set_font_options(p,opts);cairo_font_options_destroy(opts);
 }
 Canvas(const Canvas&)=delete;
 ~Canvas(){cairo_destroy(p);cairo_surface_destroy(s);}
 void flush(){cairo_surface_flush(s);}
 void dirty(){cairo_surface_mark_dirty(s);}
 void check(){if(cairo_status(p)!=CAIRO_STATUS_SUCCESS)throw runtime_error(cairo_status_to_string(cairo_status(p)));}
 void save(string file){check();flush();if(cairo_surface_write_to_png(s,file.c_str()))throw runtime_error(file);}
 void push(){cairo_save(p);}
 void pop(){cairo_restore(p);}
 void tr(float x,float y){cairo_translate(p,x,y);}
 void turn(float d){cairo_rotate(p,d*rad);}
 void size(float x,float y){cairo_scale(p,x,y);}
 void shear(float slant){cairo_matrix_t m{1,0,-slant,1,0,0};cairo_transform(p,&m);}
 void ink(int c,float a=1){cairo_set_source_rgba(p,red(c)/255.,green(c)/255.,blue(c)/255.,sat(a));}
 void move(float x,float y){cairo_move_to(p,x,y);}
 void to(float x,float y){cairo_line_to(p,x,y);}
 void fill(int c,float a=1){ink(c,a);cairo_fill(p);}
 void stroke(int c,float w,float a=1,bool hold=false){
  ink(c,a);cairo_set_line_width(p,w);if(hold)cairo_stroke_preserve(p);else cairo_stroke(p);
 }
 void gradient(float x0,float y0,float x1,float y1,initializer_list<array<float,3>> stops){
  auto g=cairo_pattern_create_linear(x0,y0,x1,y1);
  for(auto v:stops)stop(g,v[0],v[1],v[2]);
  cairo_set_source(p,g);cairo_fill(p);cairo_pattern_destroy(g);
 }
 void glow(float x,float y,float r,int c,float a=.5f){
  auto g=cairo_pattern_create_radial(x,y,0,x,y,r);
  stop(g,0,c,a);stop(g,.35,c,a*.54f);stop(g,.67f,c,a*.13f);stop(g,1,c,0);
  cairo_set_source(p,g);cairo_rectangle(p,x-r,y-r,r*2,r*2);cairo_fill(p);cairo_pattern_destroy(g);
 }
 void poly(initializer_list<Pt> pts){
  bool first=true;for(auto q:pts){if(first)move(q.x,q.y);else to(q.x,q.y);first=false;}cairo_close_path(p);
 }
 void box(float x,float y,float w,float h,int c,float a=1){cairo_rectangle(p,x,y,w,h);fill(c,a);}
 void clip(float x,float y,float w,float h){cairo_rectangle(p,x,y,w,h);cairo_clip(p);}
 void line(float x,float y,float u,float v,int c,float w=1,float a=1){move(x,y);to(u,v);stroke(c,w,a);}
 void line(Pt q,Pt r,int c,float w=1,float a=1){line(q.x,q.y,r.x,r.y,c,w,a);}
 void ring(float x,float y,float r,int c,float w=1,float a=1,float from=0,float span=360){
   cairo_arc(p,x,y,r,from*rad,(from+span)*rad);stroke(c,w,a);
 }
 void disc(float x,float y,float r,int c,float a=1){cairo_arc(p,x,y,r,0,2*pi);fill(c,a);}
 void image(const Art &im,float x,float y,float width,float height,float a=1){
  // Use an independent read-only view of the source pixels on each thread.
  auto view=cairo_image_surface_create_for_data(cairo_image_surface_get_data(im.s),cairo_image_surface_get_format(im.s),im.w,im.h,cairo_image_surface_get_stride(im.s));
  push();tr(x,y);size(width/im.w,height/im.h);
  cairo_set_source_surface(p,view,0,0);cairo_surface_destroy(view);
  cairo_pattern_set_filter(cairo_get_source(p),CAIRO_FILTER_BILINEAR);
  clip(0,0,im.w,im.h);cairo_paint_with_alpha(p,sat(a));pop();
 }
 void text(string str,float x,float y,float height,int c,float align=0,float tracking=0,
           int kind=0,float a=1,float limit=0){
  if(str.empty()||a<=0)return;
  push();tr(x,y);cairo_set_font_face(p,font(kind));cairo_set_font_size(p,height);
  cairo_text_extents_t e{},base{};
  cairo_text_extents(p,"H",&base);
  cairo_set_font_size(p,height*height/base.height);
  cairo_text_extents(p,str.c_str(),&e);
  float width=e.width+(str.size()-1)*tracking;
  if(limit>0 && width>limit)size(limit/width,1);
  ink(c,a);float dx=-width*align-e.x_bearing;
  if(!tracking){move(dx,height*.5f);cairo_show_text(p,str.c_str());}
  else for(char cc:str){
   char t[2]={cc,0};cairo_text_extents(p,t,&e);move(dx,height*.5f);cairo_show_text(p,t);dx+=tracking+e.x_advance;
  }
  pop();
 }
 void logo(float x,float y,float width,int c,float alpha=1){
  static const string outline=[](){
   auto xml=contents("docs/media/wordmark.svg");auto j=xml.find(" d=\"")+4;return xml.substr(j,xml.find('"',j)-j);
  }();
  push();tr(x,y);size(width/887,width/887);tr(-443.5,-53);seven::outline(p,outline.c_str());fill(c,alpha);pop();
 }
 void sigil(float x,float y,float d,int c){
  push();tr(x,y);size(d/56,d/56);tr(-28,-28);
  seven::outline(p,"M0 49L13 7L24 3L17 27L25 27L33 3L43 3L36 24L43 24L48 7L56 5L43 47L31 53L37 33L30 33L24 53L13 53L20 35L9 48Z");fill(c);pop();
 }
};
} // namespace od
