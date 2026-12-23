// Graphics shared by the negative, the trailer titles and the cover.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <vector>
#include <map>
#include <cairo-ft.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <jpeglib.h>
#include "../lettering.hpp"
#include "../seven/block.hpp"

namespace reel {
using namespace std;
namespace fs=std::filesystem;
using Surface=shared_ptr<cairo_surface_t>;
using Path=vector<film::Stroke>;
using It=film::Point;
constexpr float pi=3.14159265f;
constexpr int ink=0x08091a,paper=0xfff5de,mint=0x67ffe0,pink=0xff3065,ash=0xc6d2d9;
inline void check(bool ok,string why){if(!ok)throw runtime_error(why);}
inline float sat(float t){return clamp(t,0.f,1.f);}
inline float smooth(float t,float a=0,float b=1){
    float u=sat((t-a)/(b-a));return u*u*(3.f-2.f*u);
}
inline float out(float t){float u=1-sat(t);return 1-u*u*u*u;}
inline float lerp(float a,float b,float f){return a+(b-a)*f;}
inline unsigned hash32(unsigned a){
    a^=a>>16;a*=0x7feb352dU;a^=a>>15;a*=0x846ca68bU;return a^(a>>16);
}
inline float rand01(unsigned n){return (hash32(n)&65535)/65535.f;}
inline Surface surface(cairo_surface_t *p){
    check(cairo_surface_status(p)==CAIRO_STATUS_SUCCESS,"Bad image");
    return Surface(p,cairo_surface_destroy);
}
inline Surface png(string path){
    auto p=cairo_image_surface_create_from_png(path.c_str());
    check(cairo_surface_status(p)==CAIRO_STATUS_SUCCESS,"Cannot read "+path);
    return surface(p);
}
inline Surface blank(int w,int h){return surface(cairo_image_surface_create(CAIRO_FORMAT_ARGB32,w,h));}
inline int width(const Surface &a){return cairo_image_surface_get_width(a.get());}
inline int height(const Surface &a){return cairo_image_surface_get_height(a.get());}
inline unsigned char *bytes(const Surface &a){
    cairo_surface_flush(a.get());
    return cairo_image_surface_get_data(a.get());
}
inline Surface jpeg(const fs::path &file){
    jpeg_decompress_struct d{};jpeg_error_mgr e;
    d.err=jpeg_std_error(&e);
    FILE *in=fopen(file.c_str(),"rb");check(in,"Missing "+file.string());
    jpeg_create_decompress(&d);jpeg_stdio_src(&d,in);jpeg_read_header(&d,true);
    d.out_color_space=JCS_EXT_BGRA;
    jpeg_start_decompress(&d);
    auto a=blank(d.output_width,d.output_height);
    auto pixels=bytes(a);
    while(d.output_scanline<d.output_height){
        JSAMPROW row=pixels+4*d.output_width*d.output_scanline;
        jpeg_read_scanlines(&d,&row,1);
    }
    jpeg_finish_decompress(&d);jpeg_destroy_decompress(&d);fclose(in);
    cairo_surface_mark_dirty(a.get());return a;
}
inline void still(const Surface &a,const fs::path &out){
    FILE *f=fopen(out.c_str(),"wb");check(f,"Cannot write "+out.string());
    jpeg_compress_struct c{};jpeg_error_mgr e;c.err=jpeg_std_error(&e);
    jpeg_create_compress(&c);jpeg_stdio_dest(&c,f);
    c.image_width=width(a);c.image_height=height(a);c.input_components=4;c.in_color_space=JCS_EXT_BGRA;
    jpeg_set_defaults(&c);
    c.comp_info[0].v_samp_factor=c.comp_info[0].h_samp_factor=1;
    jpeg_set_quality(&c,95,true);jpeg_start_compress(&c,true);
    auto pixels=bytes(a);
    while(c.next_scanline<c.image_height){
        JSAMPROW row=pixels+4*c.image_width*c.next_scanline;
        jpeg_write_scanlines(&c,&row,1);
    }
    jpeg_finish_compress(&c);jpeg_destroy_compress(&c);check(!fclose(f),"Failed writing "+out.string());
}

struct Fonts {
    FT_Library lib;
    FT_Face faces[2]{};
    cairo_font_face_t *font[2]{};
    Fonts(){
        check(!FT_Init_FreeType(&lib),"No FreeType");
        const char *path[]={"assets/fonts/Inter-SemiBold.ttf","assets/fonts/OverpassMono-Bold.ttf"};
        for(int i=0;i<2;++i){
            check(!FT_New_Face(lib,path[i],0,&faces[i]),path[i]);
            font[i]=cairo_ft_font_face_create_for_ft_face(faces[i],FT_LOAD_NO_HINTING);
        }
    }
    ~Fonts(){
        for(int i=0;i<2;++i){cairo_font_face_destroy(font[i]);FT_Done_Face(faces[i]);}
        FT_Done_FreeType(lib);
    }
};
struct Scoped {
    cairo_t *c;
    explicit Scoped(cairo_t *c):c(c){cairo_save(c);}
    ~Scoped(){cairo_restore(c);}
};
inline film::Letter glyph(char c){
    seven::Glyph g;
    switch(c){
        case '0':g={74,"M15 0L59 0L74 15L74 85L59 100L15 100L0 85L0 15ZM24 24L24 76L29 81L45 81L50 76L50 24L45 19L29 19Z"};break;
        case '2':g={72,"M0 36L0 16L16 0L56 0L71 15L71 46L59 59L24 69L24 80L72 80L72 100L0 100L0 62L10 52L47 42L47 24L43 20L29 20L24 25L24 36Z"};break;
        case '.':g={23,"M0 78L23 78L23 100L0 100Z"};break;
        case '-':g={47,"M0 43L47 43L47 63L0 63Z"};break;
        default:g=seven::block(c);
    }
    film::Letter v{float(g.width),{}};
    const char *p=g.strokes;
    while(*p){
        char op=*p++;
        if(op=='Z')continue;
        if(op=='M')v.path.emplace_back();
        check(op=='M'||op=='L',"Bad glyph");
        char *end;
        float x=strtof(p,&end);p=end;
        float y=strtof(p,&end);p=end;
        v.path.back().push_back({x,y});
    }
    return v;
}
struct Line {
    Path lines;
    float extent=0;
    Line(const string &text,bool logo){
        float tracking=logo?9:7;
        for(char c:text){
            auto g=logo?film::letter(c):glyph(c);
            if(c=='T')extent-=1;
            for(auto p:g.path){
                for(auto &a:p)a.x+=extent+.139f*(50-a.y);
                lines.push_back(std::move(p));
            }
            extent+=g.advance+tracking;
        }
        extent-=tracking;
    }
};

struct Ink {
    Fonts &f;
    Surface frame;
    cairo_t *c;
    Ink(Fonts &f,int w,int h,float space):f(f),frame(blank(w,h)),c(cairo_create(frame.get())){
        cairo_scale(c,w/space,w/space);
        cairo_set_fill_rule(c,CAIRO_FILL_RULE_EVEN_ODD);
        cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
        auto opts=cairo_font_options_create();
        cairo_font_options_set_antialias(opts,CAIRO_ANTIALIAS_GRAY);
        cairo_font_options_set_hint_style(opts,CAIRO_HINT_STYLE_NONE);
        cairo_font_options_set_hint_metrics(opts,CAIRO_HINT_METRICS_OFF);
        cairo_set_font_options(c,opts);cairo_font_options_destroy(opts);
    }
    ~Ink(){cairo_destroy(c);}
    void set(int rgb,float a=1){
        cairo_set_source_rgba(c,(rgb>>16&255)/255.,(rgb>>8&255)/255.,(rgb&255)/255.,sat(a));
    }
    void paint(int rgb,float a=1){set(rgb,a);cairo_paint(c);}
    void rect(float x,float y,float w,float h,int rgb,float a=1){
        set(rgb,a);cairo_rectangle(c,x,y,w,h);cairo_fill(c);
    }
    void path(const film::Stroke &p){
        cairo_move_to(c,p[0].x,p[0].y);
        for(size_t i=1;i<p.size();i++)cairo_line_to(c,p[i].x,p[i].y);
        cairo_close_path(c);
    }
    void poly(const film::Stroke &p,int rgb,float a=1){set(rgb,a);path(p);cairo_fill(c);}
    void line(float x,float y,float u,float v,float w,int rgb,float a=1){
        set(rgb,a);cairo_move_to(c,x,y);cairo_line_to(c,u,v);cairo_set_line_width(c,w);cairo_stroke(c);
    }
    void circ(float x,float y,float r,int rgb,float a=1,float w=0,float from=0,float to=2*pi){
        set(rgb,a);cairo_arc(c,x,y,r,from,to);
        if(w>0){cairo_set_line_width(c,w);cairo_stroke(c);}else cairo_fill(c);
    }
    struct Stop {float t;int colour;float a;};
    void shade(cairo_pattern_t *p,initializer_list<Stop> stops){
        for(auto s:stops)cairo_pattern_add_color_stop_rgba(p,s.t,(s.colour>>16&255)/255.,
            (s.colour>>8&255)/255.,(s.colour&255)/255.,sat(s.a));
        cairo_set_source(c,p);cairo_paint(c);cairo_pattern_destroy(p);
    }
    void grad(float x,float y,float u,float v,initializer_list<Stop> stops){
        shade(cairo_pattern_create_linear(x,y,u,v),stops);
    }
    void glow(float x,float y,float r,int rgb,float a){
        shade(cairo_pattern_create_radial(x,y,0,x,y,r),{{0,rgb,a},{.62f,rgb,a*.26f},{1,rgb,0}});
    }
    void image(const Surface &a,float x,float y,float w,float alpha=1){
        Scoped state(c);cairo_translate(c,x,y);cairo_scale(c,w/width(a),w/width(a));
        cairo_rectangle(c,0,0,width(a),height(a));cairo_clip(c);
        cairo_set_source_surface(c,a.get(),0,0);
        auto source=cairo_get_source(c);cairo_pattern_set_extend(source,CAIRO_EXTEND_PAD);
        cairo_pattern_set_filter(source,CAIRO_FILTER_BILINEAR);
        cairo_paint_with_alpha(c,sat(alpha));
    }
    // Mixed case copy and small optical labels. Tracking is for ASCII only.
    void text(const string &msg,float x,float y,float sz,int rgb,float align=0,float spacing=0,
              int face=0,float alpha=1,float fit=0){
        Scoped state(c);
        set(rgb,alpha);cairo_set_font_face(c,f.font[face]);cairo_set_font_size(c,sz);
        auto measure=[&](const string &s){cairo_text_extents_t t;cairo_text_extents(c,s.c_str(),&t);return t.x_advance;};
        float w=0;
        if(spacing==0)w=measure(msg);
        else {for(char ch:msg)w+=measure(string(1,ch))+spacing;w-=spacing;}
        cairo_translate(c,x,y);
        if(fit>0&&w>fit)cairo_scale(c,fit/w,1);
        cairo_move_to(c,-align*w,0);
        if(spacing==0)cairo_show_text(c,msg.c_str());
        else for(char ch:msg){cairo_show_text(c,string(1,ch).c_str());cairo_rel_move_to(c,spacing,0);}
    }
    // A solid face, twin registered impressions and torn threads of unprinted paper.
    void block(string msg,float x,float y,float cap,int colour=paper,float align=0,
               float fit=0,bool logo=false,bool depth=true){
        if(cap<=0)return;
        Line p(msg,logo);
        Scoped state(c);cairo_translate(c,x,y);
        float scale=cap*(logo?.0093f:.0086f);
        if(fit>0)scale=min(scale,fit/p.extent);
        cairo_scale(c,scale,cap*.01);cairo_translate(c,-align*p.extent,0);
        auto shape=[&](float dx,float dy){
            cairo_translate(c,dx,dy);
            for(auto &q:p.lines)path(q);
            cairo_translate(c,-dx,-dy);
        };
        if(depth){
            shape(2,5.4);set(ink,.94);cairo_set_line_width(c,7.5);cairo_stroke_preserve(c);cairo_fill(c);
            shape(0,0);set(ink,.96);cairo_set_line_width(c,6);cairo_stroke_preserve(c);cairo_fill(c);
            shape(-2.6,1);set(logo?mint:0x24bab0);cairo_fill(c);
            shape(3.6,3.6);set(colour==pink?0xb31958:pink);cairo_fill(c);
        }
        shape(0,0);set(colour);cairo_fill_preserve(c);cairo_clip(c);
        if(cap>=60){
            set(ink,.37);
            for(int j=1;j<=p.extent*.31f;j++){
                float at=rand01(j*13)*p.extent,b=rand01(j*71)*101;
                float l=rand01(j*53)*3+.29f;
                if(j%43==0)l*=27;
                path({{at,b},{at+l,b-l*.046f},{at+l*.23f,b+.29f+1.27f*rand01(j*3)}});
            }
            cairo_fill(c);
            grad(0,0,0,100,{{0,0xffffff,.09f},{.69f,0xffffff,0},{1,colour==pink?0x58053b:0x70244a,.115f}});
        }
    }
    void stripes(float x,float y,float h,int colour,float a=1){
        for(int j=0;j<3;++j){
            float u=x+h*.43f*j;
            poly({{u,y+h},{u+.31f*h,y},{u+.56f*h,y},{u+.25f*h,y+h}},colour,a);
        }
    }
    void dots(float x,float y,float w,float h,float step,float r,int colour,float a){
        Scoped state(c);cairo_rectangle(c,x,y,w,h);cairo_clip(c);
        for(int i=0;i<=int(h/step);i++){
            for(float u=x+step*(i%2)*.5f;u<x+w;u+=step){
                cairo_new_sub_path(c);cairo_arc(c,u,y+i*step,r,0,2*pi);
            }
            set(colour,a);cairo_fill(c);
        }
    }
};
} // namespace reel
