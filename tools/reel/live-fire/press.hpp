#pragma once
#include "../overdrive/model.hpp"
#include <jpeglib.h>
#include <stdexcept>
#include <utility>

namespace live {
using namespace od;
const string workdir="build/weapon-promo/", base="captures/local/weapon-promo/Night-Shift/";
constexpr int ink=0x0b081b, milk=0xfff5e4, redInk=0xff285c, ice=0x61ffe0;
struct Clip {
    int first,until;
    string name;
    int start,slow;
};
struct Sup {
    int first,until;
    string name;
    int colour;
    string kind;
};
struct Negative {
    int w,h;
    vector<uint32_t> data;
    cairo_surface_t *view=nullptr;
    explicit Negative(string path) {
        FILE *fp=fopen(path.c_str(),"rb");
        if(!fp)throw runtime_error("Missing negative "+path);
        jpeg_decompress_struct c{};
        jpeg_error_mgr errors;
        c.err=jpeg_std_error(&errors);
        jpeg_create_decompress(&c);
        jpeg_stdio_src(&c,fp);jpeg_read_header(&c,TRUE);
        c.out_color_space=JCS_EXT_BGRA;
        jpeg_start_decompress(&c);
        w=c.output_width;h=c.output_height;
        data.resize(w*h);
        while(c.output_scanline<c.output_height){
            JSAMPROW row=reinterpret_cast<JSAMPROW>(data.data()+w*c.output_scanline);
            jpeg_read_scanlines(&c,&row,1);
        }
        jpeg_finish_decompress(&c);jpeg_destroy_decompress(&c);fclose(fp);
        view=cairo_image_surface_create_for_data(reinterpret_cast<uint8_t*>(data.data()),
             CAIRO_FORMAT_RGB24,w,h,w*4);
    }
    Negative(const Negative &)=delete;
    ~Negative(){cairo_surface_destroy(view);}
    void place(Canvas &c,float x,float y,float z=1,float a=1)const {
        c.push();c.tr(x,y);c.size(z,z);
        cairo_set_source_surface(c.p,view,0,0);
        auto pattern=cairo_get_source(c.p);
        cairo_pattern_set_filter(pattern,CAIRO_FILTER_BILINEAR);
        cairo_pattern_set_extend(pattern,CAIRO_EXTEND_PAD);
        cairo_paint_with_alpha(c.p,a);
        c.pop();
    }
};
string path(const string &name,int frame,bool tall){
    return base+(tall?"negative-vertical/":"negative/")+name+"/"+pad(frame,3)+".jpg";
}
struct Timeline {
    vector<Clip> cuts;
    vector<Sup> names;
    explicit Timeline(bool tall){
        ifstream in(workdir+(tall?"portrait.txt":"wide.txt"));
        Clip cut;
        while(in>>cut.first>>cut.until>>cut.name>>cut.start>>cut.slow)cuts.push_back(cut);
        ifstream list(workdir+"names.txt");
        Sup s;
        while(list>>s.first>>s.until>>s.name>>hex>>s.colour>>dec){
            getline(list>>ws,s.kind);names.push_back(s);
        }
        if(cuts.empty() || cuts.back().until!=2304||names.size()!=8)throw runtime_error("Run cut.py first");
    }
    const Clip& get(int n)const{
        for(auto &c:cuts)if(n>=c.first&&n<c.until)return c;
        throw runtime_error("Outside timeline");
    }
};
void border(Canvas &c,int color,float size,float alpha=1){
    c.ink(color,alpha);cairo_set_line_width(c.p,size);cairo_stroke_preserve(c.p);
}
void block(Canvas &c,const string &word,float x,float y,float w,float h,int fill,int shade,
           float key=.10f,float slant=.144f){
    c.push();c.tr(x,y);c.shear(slant);
    auto print=[&](float dx,float dy){seven::word(c.p,word,dx,dy,w,h,6);};
    print(-key*h*.40f,key*h*1.18f);border(c,ink,key*h*1.45f);c.fill(shade);
    print(0,0);border(c,ink,key*h);c.fill(fill);
    c.pop();
}
void logo(Canvas &c,float x,float y,float w) {
    c.logo(x-3,y+16,w,ink);c.logo(x-2,y+11,w,redInk);
    c.logo(x,y+5,w,ink);c.logo(x,y,w,milk);
}
void dots(Canvas &c,float x,float y,float w,float h,int colour,float opacity,float space){
    c.push();c.tr(x,y);c.turn(-17);
    int nx=int(w/space),ny=int(h/space);
    for(int i=-ny;i<=ny;++i)for(int j=-nx;j<=nx;++j){
        float a=1-(i*i)/float(ny*ny)-(j*j)/float(nx*nx);
        if(a<.05f)continue;
        cairo_new_sub_path(c.p);cairo_arc(c.p,space*(j+.5f*(i&1)),space*i,space*.44f*a,0,2*pi);
    }
    c.fill(colour,opacity);c.pop();
}
void stripes(Canvas &c,float x,float y,float w,float h,int colour,float alpha=1){
    c.push();c.tr(x,y);c.shear(.27f);
    float gap=w/5.1f;
    for(int k=0;k<3;k++)c.box((2*k-2.56f)*gap,-h*.5f,gap*1.13f,h,colour,alpha);
    c.pop();
}
void bar(Canvas &c,float x,float y,float w,float h,int col){
    c.push();c.tr(x,y);c.shear(.172f);
    c.poly({{-w*.5f-5,-h*.5f+3},{w*.5f+3,-h*.5f-4},{w*.5f+1,h*.5f+3},{-w*.5f-4,h*.5f+6}});
    c.fill(ink);
    c.box(-w*.5f,-h*.5f,w,h,col);
    c.pop();
}
void title(Canvas &c,const Sup &s,int n){
    const bool tall=c.w<c.h;
    const float phase=fast(0,10,n-s.first),tail=smooth(s.until-9,s.until,n);
    const float a=sat(phase-tail);
    if(a<=.002f)return;
    const float w=(s.name.length()*65.f+33)*(tall?1.16f:1);
    const float h=tall?98:88;
    const float inset=tall?78:103;
    const float x=inset+(tall?0:12*(n-s.first)/float(s.until-s.first));
    const float y=tall?319:848;
    c.push();
    c.tr(x,y);
    c.turn(-3.6f);
    c.tr(-133*(1-phase)-282*tail,0);
    cairo_push_group(c.p);
    c.push();c.shear(.23f);
    c.poly({{-320,-67},{w+75,-69},{w+31,48},{-330,78}});
    c.fill(ink,.61f);
    c.poly({{-300,18},{w+46,17},{w+31,54},{-300,77}});
    c.fill(ink,.97f);
    for(int j=0;j<24;j++){
        float length=6+54*rnd(j+395),y=-67+116*rnd(27+j*61);
        c.box(w+42,y,length,1+j%3,ink,.39f);
    }
    c.pop();
    dots(c,w+12,0,152,101,ink,.44f,9);
    c.push();c.tr(w*.5f,0);
    const float bounce=.055f*(1-smooth(s.first+5,s.first+17,n));
    c.size(1+bounce,1+bounce);
    block(c,s.name,0,-5,w,h,milk,s.colour,.091f,.152f);
    c.pop();
    const float sub=smooth(3,12,n-s.first);
    const float width=std::max(w*.79f,21.f*s.kind.length()+40.f);
    c.push();c.tr(-9-47*(1-sub),h*.5f+46);
    bar(c,width*.5f,0,width,45,s.colour);
    c.shear(.105f);
    c.text(s.kind,width*.5f,0,23,ink,.5,2.45f,0,1,width-22);
    stripes(c,width+38,0,46,45,s.colour);
    c.pop();
    cairo_pop_group_to_source(c.p);cairo_paint_with_alpha(c.p,a);c.pop();
}
// A single slanted ink cut carries the motion over major edit points.
// It crosses the screen in seven frames and never obscures a discharge.
void slash(Canvas &c,int n,int cut,int colour){
    float t=(n-cut+4.f)/9.f;
    if(t<0||t>=1)return;
    float width=c.w,height=c.h;
    float x=lerp(-.31f*width,1.4f*width,t);
    c.push();c.tr(x,height*.5f);c.shear(.237);
    c.box(-.093f*width,-height,.159f*width,2*height,ink,.84f);
    c.box(.053f*width,-height,.018f*width,2*height,colour);
    c.box(-.13f*width,-height,.007f*width,2*height,milk,.81f);
    for(int i=0;i<34;++i){
        float v=(rnd(1057+i)-.5f)*height;
        c.box(-width*(.1f+.21f*rnd(293+i)),v,width*.205f,1+5*rnd(i+177),colour,.85f*rnd(i+82));
    }
    c.pop();
}
} // namespace live
