#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <png.h>
#include <stdexcept>
#include <string>
#include <vector>
namespace seven {
namespace fs=std::filesystem;
using std::string;
using std::vector;
using std::clamp;
constexpr int w=1920,h=1080,border=70;
const fs::path library="captures/local",work=library/"seven",raw=work/"raw",prints=work/"frames";
struct RGB {
    float r,g,b;
    RGB operator*(float v)const{return {r*v,g*v,b*v};}
    RGB operator+(RGB a)const{return {r+a.r,g+a.g,b+a.b};}
    RGB operator-(RGB a)const{return {r-a.r,g-a.g,b-a.b};}
    float value()const{return .27f*r+.58f*g+.15f*b;}
};
inline RGB rgb(int n){return {float(n>>16),float((n>>8)&255),float(n&255)};}
inline float sat(float t){return clamp(t,0.f,1.f);}
inline float ease(float t){t=sat(t);return t*t*(3.f-2.f*t);}
inline RGB mix(RGB a,RGB b,float t){return a+(b-a)*t;}
inline RGB mono(float v){return {v,v,v};}
inline uint8_t byte(float x){return uint8_t(clamp(x+.5f,0.f,255.f));}
inline float grain(uint32_t v){
    v^=v>>16;v*=0x7feb352d;v^=v>>15;v*=0x846ca68b;v^=v>>16;
    return (v>>8)*(1.f/16777216);
}
inline float tooth(int x,int y){
    uint32_t j=x+3179u*y;
    return grain(j)+grain(j^57209)+grain(j+1927)-1.5f;
}
inline float noise(float x,float y){
    int a=int(std::floor(x)),b=int(std::floor(y));
    float u=ease(x-a),v=ease(y-b);
    uint32_t z=a+3893u*b;
    return (grain(z)*(1-u)+grain(z+1)*u)*(1-v)+(grain(z+3893)*(1-u)+grain(z+3894)*u)*v;
}
inline string number(int value){
    char s[16];std::snprintf(s,sizeof(s),"%04d",value);
    return s;
}
struct Image {
    int width=w,height=h;
    vector<uint8_t> data;
    Image():data(w*h*3){}
    explicit Image(fs::path path){
        png_image img{};img.version=PNG_IMAGE_VERSION;
        if(!png_image_begin_read_from_file(&img,path.c_str()))throw std::runtime_error(path.string());
        img.format=PNG_FORMAT_RGB;
        width=img.width;height=img.height;data.resize(PNG_IMAGE_SIZE(img));
        if(!png_image_finish_read(&img,nullptr,data.data(),0,nullptr))throw std::runtime_error(img.message);
    }
    void save(const fs::path &path)const{
        png_image img{};img.version=PNG_IMAGE_VERSION;img.width=width;img.height=height;
        img.format=PNG_FORMAT_RGB;img.flags=PNG_IMAGE_FLAG_FAST;
        if(!png_image_write_to_file(&img,path.c_str(),0,data.data(),width*3,nullptr))
            throw std::runtime_error(path.string()+" "+img.message);
    }
    void set(int x,int y,RGB c){
        uint8_t *p=&data[3*(x+y*width)];
        p[0]=byte(c.r);p[1]=byte(c.g);p[2]=byte(c.b);
    }
    RGB pixel(int x,int y)const{
        auto p=&data[3*(x+y*width)];
        return {float(p[0]),float(p[1]),float(p[2])};
    }
    RGB sample(float x,float y)const{
        x=clamp(x,0.f,width-1.001f);y=clamp(y,0.f,height-1.001f);
        int i=int(x),j=int(y);
        return mix(mix(pixel(i,j),pixel(i+1,j),x-i),mix(pixel(i,j+1),pixel(i+1,j+1),x-i),y-j);
    }
    float alpha(int x,int y)const{
        return x<0 || x>=width || y<0 || y>=height ? 0.f : data[3*(x+y*width)]*(1.f/255.f);
    }
};
} // namespace seven
