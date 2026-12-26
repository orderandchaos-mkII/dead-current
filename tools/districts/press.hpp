#pragma once
// Screen-print primitives shared by the two district atlases. All distances
// are in artwork space. Composition and downsampling precede GPU mipmaps.
#include "../../src/highcross-prints.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_SYNTHESIS_H
#include <zlib.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace std;
using Ink=uint32_t;
// The 1991 municipal print contract. These six inks are shared between the
// city and the works. Grey values belong to metal, graticules and shadows.
constexpr Ink black=0x090B13, white=0xF6F8FF, rubine=0xD10052,
              hotPink=0xFF42AB, electric=0x008FFF, acid=0xB1FC1A;
constexpr Ink soot=0x202635, grey=0x4D586B, steel=0x738394, light=0xB8C6D3;
constexpr Ink lettering(Ink stock){
    return stock==black||stock==rubine?white:black;
}
// A second district can reuse a tab colour with the field reversed.
// The letter or number always carries the same information as the colour.
struct Livery { Ink tab,field; };
constexpr int edge=dc::hcPrints::edge;
using Sheet=array<uint8_t,edge*edge*3>;
FT_Library library;
FT_Face text,mono;
uint32_t hashXY(int x,int y,int key=0){
    uint32_t u=unsigned(x)*0x9e3779b9u+unsigned(y)*0x85ebca6bu+unsigned(key)*0x165667b1u;
    u^=u>>16;u*=0x7feb352du;u^=u>>15;u*=0x846ca68bu;
    return u^(u>>16);
}
uint8_t byteOf(float a){return uint8_t(clamp(int(lroundf(a)),0,255));}
Ink mix(Ink a,Ink b,int f){
    Ink c=0;
    for(int k:{0,8,16})c|=((((a>>k)&255)*(255-f)+((b>>k)&255)*f+127)/255)<<k;
    return c;
}
struct Print {
    static constexpr int ss=2;
    int w,h;
    vector<Ink> pixels;
    Print(int width,int height,Ink stock) : w(width*ss),h(height*ss),pixels(w*h,stock){}
    void rect(float x,float y,float width,float height,Ink c){
        const int l=clamp(int(roundf(x*ss)),0,w),r=clamp(int(roundf((x+width)*ss)),0,w);
        if(l>=r)return;
        for(int j=max(0,int(roundf(y*ss)));j<min(h,int(roundf((y+height)*ss)));++j)
            fill(pixels.begin()+j*w+l,pixels.begin()+j*w+r,c);
    }
    void disc(float x,float y,float r,Ink c){
        for(int j=max(0,int((y-r)*ss));j<=min(h-1,int((y+r)*ss));++j){
            float d=(j+.5f)/ss-y;
            if(abs(d)>=r)continue;
            float a=sqrtf(r*r-d*d);
            rect(x-a,float(j)/ss,2*a,1.f/ss,c);
        }
    }
    void line(float x,float y,float x1,float y1,float d,Ink c){
        float len=hypotf(x1-x,y1-y);
        if(!len)return;
        if(x==x1){rect(x-d/2,min(y,y1),d,abs(y-y1),c);return;}
        if(y==y1){rect(min(x,x1),y-d/2,abs(x-x1),d,c);return;}
        for(int j=max(0,int((min(y,y1)-d)*ss));j<min(h,int((max(y,y1)+d)*ss)+1);++j)
            for(int i=max(0,int((min(x,x1)-d)*ss));i<min(w,int((max(x,x1)+d)*ss)+1);++i){
                float u=(i+.5f)/ss-x,v=(j+.5f)/ss-y;
                float along=(u*(x1-x)+v*(y1-y))/len;
                if(along>=0 && along<=len && abs(u*(y1-y)-v*(x1-x))<=.5f*d*len)
                    pixels[j*w+i]=c;
            }
    }
    // Top-aligned capitals. Measure once, shrink to the grid if needed.
    void type(float x,float y,float cap,const string &str,Ink c,float span=2000,bool machine=false,int heavy=0){
        auto face=machine?mono:text;
        float k=0;
        int size=max(3,int(cap*ss*1.36));
        for(int pass=0;pass<2;++pass){
            FT_Set_Pixel_Sizes(face,0,size);
            float cursor=0;
            for(unsigned char ch:str){
                if(FT_Load_Char(face,ch,FT_LOAD_NO_HINTING))throw runtime_error("Unreadable type");
                auto glyph=face->glyph;
                float spacing=glyph->advance.x/64.f;
                if(heavy)FT_GlyphSlot_Embolden(glyph);
                if(pass){
                    if(FT_Render_Glyph(glyph,FT_RENDER_MODE_NORMAL))throw runtime_error("Glyph raster");
                    auto &m=glyph->bitmap;
                    int a=int(roundf(x*ss+cursor))+glyph->bitmap_left;
                    int b=int(roundf(y*ss+size*.731f))-glyph->bitmap_top;
                    for(int j=0;j<int(m.rows);++j)for(int i=0;i<int(m.width);++i){
                        if(unsigned(a+i)>=unsigned(w) || unsigned(b+j)>=unsigned(h))continue;
                        auto &dst=pixels[(b+j)*w+a+i];
                        dst=mix(dst,c,m.buffer[j*m.pitch+i]);
                    }
                }
                cursor+=spacing+size*(machine?.012f:heavy?.008f:-.021f);
            }
            if(!pass){k=min(1.f,span*ss/max(cursor,1.f));size=max(3,int(size*k));}
        }
    }
    void arrow(float x,float y,float size,float angle,Ink c){
        float u=cosf(angle)*size,v=sinf(angle)*size,t=.128f*size;
        line(x-u*.45f,y-v*.45f,x+u*.41f,y+v*.41f,t,c);
        for(float f:{-1.f,1.f})
            line(x+.0f*u-.36f*v*f,y+.0f*v+.36f*u*f,x+.44f*u,y+.44f*v,t,c);
    }
    // Parallel way bars share the negative space of the H.
    void emblem(float x,float y,float r,Ink c){
        for(int i=0;i<2;++i)for(int j=0;j<2;++j)
            rect(x+r*(i*.64f+j*.196f),y,r*.148f,r,c);
        rect(x+r*.327f,y+r*.419f,r*.34f,r*.16f,c);
    }
    void serial(float x,float y,int id,Ink c){
        int n=0;
        for(int i=0;i<19;++i){int d=1+hashXY(i,0,id)%4;rect(x+n,y,d,11,c);n+=d+2;}
    }
    void rows(float x,float y,float width,int lines,Ink c,int id){
        for(int j=0;j<lines;j++){
            int a=0;while(a<width-8){
                int n=5+hashXY(j,a,id)%20;rect(x+a,y+j*5,min(float(n),width-a),1.7f,c);a+=n+3;
            }
        }
    }
    Sheet finish(int id){
        Sheet out;
        for(int y=0;y<edge;++y)for(int x=0;x<edge;++x){
            int sum[3]={},count=0;
            for(int j=y*h/edge;j<(y+1)*h/edge;++j)
                for(int i=x*w/edge;i<(x+1)*w/edge;++i){
                    const auto px=pixels[j*w+i];
                    sum[0]+=int(px>>16);sum[1]+=int((px>>8)&255);sum[2]+=int(px&255);++count;
                }
            auto grain=hashXY(x,y,id);
            float dirt=(grain%13==0?int((grain>>8)%9)-5:0);
            if((id<=15 || id>=24) && grain%113==1)dirt-=27;
            for(int k=0;k<3;k++)out[(y*edge+x)*3+k]=byteOf(float(sum[k])/count+dirt);
        }
        return out;
    }
};
constexpr float right=0,left=3.141593f,up=-1.570796f,down=1.570796f;
float noise(int x,int y,int nx,int ny,int salt){
    float u=x*float(nx)/edge,v=y*float(ny)/edge;
    int i=int(u),j=int(v);u-=i;v-=j;
    u=u*u*(3-2*u);v=v*v*(3-2*v);
    auto sample=[&](int a,int b){return float(hashXY(a%nx,b%ny,salt)&255)/255.f;};
    float a=sample(i,j),b=sample(i,j+1);
    return a+(sample(i+1,j)-a)*u+v*(b-a+(sample(i+1,j+1)-b-sample(i+1,j)+a)*u);
}
}
