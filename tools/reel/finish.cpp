// 2560x1152 offscreen camera -> 1920x1080 presentation master.
// The game supplies all environments, light, motion, rain, line work and bloom.
#include <png.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <thread>
#include "lettering.hpp"
#include "edit.hpp"

namespace film {
using namespace dc::showreel;
constexpr int w=1920,h=1080,top=108,srcW=2560,srcH=1152;
namespace fs=std::filesystem;
const fs::path source="captures/local/showreel/raw",dest="captures/local/showreel/frames";
struct RGB {
    float r,g,b;
    RGB operator*(float q)const { return {r*q,g*q,b*q}; }
    RGB operator+(RGB c)const { return {r+c.r,g+c.g,b+c.b}; }
};
RGB mix(RGB a, RGB b, float u) { return a*(1-u)+b*u; }
float ease(float x) { x=std::clamp(x,0.f,1.f);return x*x*(3-2*x); }
uint8_t byte(float x) { return uint8_t(std::clamp(x+.5f,0.f,255.f)); }
float hash(uint32_t x){
    x^=x>>16; x*=0x7feb352d; x^=x>>15; x*=0x846ca68b; x^=x>>16;
    return (x>>8)*(1.f/16777216);
}
std::string name(int frame) {
    std::ostringstream s;
    s<<std::setfill('0')<<std::setw(4)<<frame;
    return s.str();
}

// Exact 4:3 reduction with a two-lobe windowed sinc. Six taps are enough
// for every phase. Take both passes in float before quantising a single time.
struct Kernel {
    std::array<int,6> p;
    std::array<float,6> k;
    Kernel(int n,int size){
        auto sinc=[](float q){ float x=q*3.14159265f;return x==0?1.f:std::sin(x)/x; };
        const float mid=(n+.5f)*4/3-.5f;
        float total=0;
        for(int j=0;j<6;++j) {
            int i=int(mid)-2+j;
            float d=(i-mid)*.75f;
            p[j]=std::clamp(i,0,size-1);
            k[j]=std::abs(d)>=2?0:sinc(d)*sinc(.5f*d);
            total+=k[j];
        }
        for(float &v:k)v/=total;
    }
};
struct Negative {
    std::vector<uint8_t> raw;
    std::vector<RGB> plate,work;
    std::vector<Kernel> horizontal;
    std::vector<uint8_t> output;
    Negative():raw(srcW*srcH*4),plate(w*srcH),work(w*(h-2*top)),output(w*h*3){
        for(int x=0;x<w;x++)horizontal.emplace_back(x,srcW);
    }
    void read(int frame){
        std::ifstream in(source/(name(frame)+".rgba"),std::ios::binary);
        if(!in.read((char*)raw.data(),raw.size()) || in.peek()!=EOF)
            throw std::runtime_error("Bad film frame "+name(frame));
        for(int y=0;y<srcH;++y){
            auto row=raw.data()+(srcH-1-y)*4*srcW;
            for(int x=0;x<w;++x){
                const Kernel &filter=horizontal[x];
                RGB sum{};
                for(int j=0;j<6;++j){
                    auto px=row+4*filter.p[j];
                    sum=sum+RGB{float(px[0]),float(px[1]),float(px[2])}*filter.k[j];
                }
                plate[y*w+x]=sum;
            }
        }
        for(int y=0;y<h-2*top;++y){
            Kernel filter(y,srcH);
            for(int x=0;x<w;++x){
                RGB sum{};
                for(int j=0;j<6;++j)sum=sum+plate[filter.p[j]*w+x]*filter.k[j];
                work[y*w+x]=sum;
            }
        }
    }
    void finish(int f,const Type &logo){
        if(at(f)==Black) {
            std::fill(output.begin(),output.end(),0);
            return;
        }
        read(f);
        const bool end=at(f)==Title;
        const float fade=ease((f+.66f)/7)*ease((719-f)/13.f);
        float sync=end?std::exp((edges[Title]-f)*.72f):0;
        for(int y=top;y<h-top;y++){
            const float v=(y-.5f*h)/(h*.4f);
            const float row=hash((y/15)*97+f*503)-.5f;
            const int roll=(end && f<637)?int(std::round(row*142*sync)):0;
            const float bg=end ? .98f-.56f*ease((y-337.f)/338.f):1.f;
            const float key=1.14f+.07f*(at(f)==Choir);
            const float slip=sync*(.75f+row*.5f);
            const int separation=4+int(slip*37);
            for(int x=0;x<w;x++){
                const float u=(x-.5f*w)/(w*.5f);
                const float vignette=1-.044f*(u*u+v*v);
                RGB c=work[(y-top)*w+x];
                // Short toe on the blacks, open mids, restrained colour separation.
                float l=.23f*c.r+.63f*c.g+.14f*c.b;
                float lift=key*(1-.95f*ease(l/218.f));
                float value=l+(l-47.f)*lift*.19f;
                const float saturation=1.06f+.14f*lift;
                c=mix({l,l,l},c,saturation)+RGB{1,1,1}*(value-l);
                c=(c+RGB{2.2f,2.85f,5.25f})*(vignette*bg);
                if(end && y>=Type::y0 && y<Type::y0+Type::height){
                    const int a=x+roll;
                    const float shadow=logo(a-5,y-11);
                    const float cool=logo(a+separation,y-1);
                    const float hot=logo(a-separation,y+1);
                    const float white=logo(a,y);
                    if(shadow+cool+hot+white>0) {
                        float paper=hash(0x65fc55u+y*234009u+x*281u);
                        float strand=hash((y/2)*719791u+(x/6)*59u);
                        float worn=.96f+.039f*paper-.03f*(y%3==0)-.037f*strand;
                        if(strand<.032f)worn-=.45f*paper;
                        if(paper<.014f)worn*=.47f;
                        c=mix(c,{9,6,24},shadow*.88f);
                        c=mix(c,{57,255,209},cool*.94f);
                        c=mix(c,{255,46,105},hot*.97f);
                        c=mix(c,RGB{255,255,231}*worn,white*(1-.62f*sync));
                    }
                }
                const int i=(y*w+x)*3;
                output[i]=byte(c.r*fade);
                output[i+1]=byte(c.g*fade);
                output[i+2]=byte(c.b*fade);
            }
        }
    }
    void save(int frame){
        png_image img{};
        img.version=PNG_IMAGE_VERSION;
        img.width=w; img.height=h; img.format=PNG_FORMAT_RGB;
        img.flags=PNG_IMAGE_FLAG_FAST;
        auto file=dest/(name(frame)+".png");
        if(!png_image_write_to_file(&img,file.c_str(),0,output.data(),w*3,nullptr))
            throw std::runtime_error(img.message);
    }
};
} // namespace film

int main(int argc,char **argv){
    using namespace film;
    const int start=argc>1?std::stoi(argv[1]):0;
    const int stop=argc>2?std::stoi(argv[2]):720;
    const int step=argc>3?std::stoi(argv[3]):1;
    const int jobs=argc>4?std::stoi(argv[4]):3;
    if(start<0 || stop>720 || start>=stop || step<=0 || jobs<1 || jobs>8)return 2;
    fs::create_directories(dest);
    const Type type;
    std::atomic<int> frame=start;
    std::atomic<bool> failed=false;
    auto worker=[&](){
        try {
            Negative roll;
            while(!failed){
                int n=frame.fetch_add(step);
                if(n>=stop)break;
                roll.finish(n,type);
                roll.save(n);
                if(n%60==0)std::cout<<"Processed "<<n<<std::endl;
            }
        } catch(std::exception const &e){
            failed=true;
            std::cerr<<e.what()<<std::endl;
        }
    };
    std::vector<std::thread> threads;
    for(int i=0;i<jobs;++i)threads.emplace_back(worker);
    for(auto &t:threads)t.join();
    return failed?1:0;
}
