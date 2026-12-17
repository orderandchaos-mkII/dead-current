// Contact print and conform. 35 mm transport, low-contrast toe on
// night exteriors and occasional edge fog at a physical splice.
#include "poster.hpp"
#include "cut.hpp"
#include <atomic>
#include <thread>
#include <memory>
#include <mutex>

namespace seven {
using std::shared_ptr;
std::array<shared_ptr<Image>,10> art;
float luminance[256];
void prepare(bool rebuild){
    fs::create_directories(prints);
    auto prepareCard=[&](int k) {
        auto dst=work/("card-"+std::to_string(k)+".png");
        if(rebuild || !fs::exists(dst))(k?poster(k):logo()).save(dst);
        art[k]=std::make_shared<Image>(dst);
    };
    prepareCard(0);
    for(auto id:order)prepareCard(id);
    for(int i=0;i<256;++i){
        const float x=i/255.f;
        luminance[i]=6+244*(x+.129f*std::sin(3.14f*x)-.038f*std::sin(6.28f*x));
    }
}
inline RGB grade(RGB src,float boost,float shadow){
    float l=src.value(), sat1=1.11f+.09f*ease((l-61)/62);
    auto print=[&](float v){return luminance[byte((l+(v-l)*sat1-14)*boost)];};
    RGB c{print(src.r),print(src.g),print(src.b)};
    c=c+RGB{.7f,0,4.5f}*shadow+RGB{5.f,2.5f,-6.f}*ease(l/143);
    return c;
}
inline void reel(Image &image,int f,float dust) {
    for(int i=0;i<13*dust;i++){
        unsigned seed=f*9127u+i*997;
        int u=int(grain(seed+1)*w), v=int(border+grain(seed+2)*(h-2*border));
        bool light=grain(seed+3)>.47;
        float size=(i==0?4:2.2f)*grain(seed+4)+.33f;
        for(int y=std::max(border,v-7);y<std::min(h-border,v+7);y++)
            for(int x=std::max(0,u-7);x<std::min(w,u+7);x++){
                float a=sat(size+.6f-std::sqrt(float((x-u)*(x-u))+.68f*(y-v)*(y-v))+.72f*tooth(x,y));
                image.set(x,y,mix(image.pixel(x,y),light?paper:night,a*.44f));
            }
    }
}
// Optical bloom from bright edges. Convolve once on an eight-pixel
// grid to keep the red and blue haloes behind the small lettering.
struct Glow {
    static constexpr int nx=w/8,ny=h/8;
    vector<RGB> tile=vector<RGB>(nx*ny);
    explicit Glow(const Image &in){
        vector<RGB> tmp(nx*ny);
        for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
            RGB c{};
            for(int y=0;y<4;y++)for(int x=0;x<4;x++){
                auto p=in.pixel(((8*i+2*x+1)*in.width)/w,((8*j+2*y+1)*in.height)/h);
                float e=ease((std::max({p.r,p.g,p.b})-172)/73);
                c=c+p*(e*.0625f);
            }
            tile[j*nx+i]=c;
        }
        for(int repeat=0;repeat<2;repeat++){
            for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
                RGB c{};
                for(int t=-4;t<=4;t++)c=c+tile[j*nx+clamp(i+t,0,nx-1)];
                tmp[j*nx+i]=c*(1.f/9);
            }
            for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
                RGB c{};
                for(int t=-2;t<=2;t++)c=c+tmp[clamp(j+t,0,ny-1)*nx+i];
                tile[j*nx+i]=c*.2f;
            }
        }
    }
    RGB halo(float x,float y)const{
        x=clamp(x*nx-.5f,0.f,nx-1.001f);
        y=clamp(y*ny-.5f,0.f,ny-1.001f);
        int i=int(x),j=int(y),n=i+j*nx;
        return mix(mix(tile[n],tile[n+1],x-i),mix(tile[n+nx],tile[n+nx+1],x-i),y-j);
    }
};
void finish(int f){
    const int j=cut(f);
    const auto c=edit[j];
    const int age=f-c.at;
    const int length=edit[j+1].at-c.at;
    const bool card=c.roll==Card, title=c.roll==Title, graphic=card||title;
    const float u=age/float(length-1);
    Image out;
    if(c.roll==Dark){out.save(prints/(number(f)+".png"));return;}
    auto src=graphic?art[c.id]:std::make_shared<Image>(source(c,age));
    if((src->width!=1920 || src->height!=1080) && !((c.roll==Porter || c.roll==Wings)
        && src->width==1280 && src->height==720))
        throw std::runtime_error("Wrong capture size "+number(f));
    Glow glow(*src);
    const int contact=age+c.first;
    float incoming=0;
    if(c.roll==Action) {
        auto kick=[&](int num) {
            return contact<num?0.f:std::exp(-.29f*(contact-num));
        };
        incoming=kick(20)+kick(c.id==3?56:c.id==4?36:c.id==9?48:500);
    }
    float flicker=grain(f*971u)-.5f;
    float scale=1.007f;
    float tip=0,roll=0,expose=1.12f;
    float burn=0,ybase=0,xbase=0;
    if(c.roll==Porter){
        scale=(c.at==0?1.516f:c.at==12?1.27f:1.17f)+u*.137f;
        if(c.at==0)xbase=-75;
        if(c.at==12)tip=.034f*(1-u);
        burn=age==0&&c.at==12?.22f:0;
        expose=1.039f;
    } else if(card){
        scale=1.008f+.022f*u+(age==0?.054f:age==1?.02f:0);
        tip=age==0?-.012f:.0019f*std::sin(u*5.61f);
        burn=age==0?.167f:age==1?.051f:0;
    } else if(title) {
        scale=1.006f+.037f*ease(u)+(age<3?.115f*std::exp(-1.35f*age):0.f);
        burn=age==0?.36f:age==1?.08f:0;
    } else if(c.roll==Field) {
        bool close=c.first>=19;
        expose=c.id==3||c.id==5?1.31f:c.id==7?1.071f:1.105f;
        if(close) {
            scale=1.04f+.135f*u;
            if(c.id==1)scale+=.096f;
            if(c.id==4){scale+=.059f;ybase=57;}
            tip=(1-u)*.025f;
        } else {
            scale=1.024f;
            tip=.019f*(1-u)*(c.id%2?1:-1);
            burn=age==0?.144f:0;
        }
    } else if(c.roll==Action){
        if(c.id==1 || c.id==5 || c.id==3)expose=1.275f;
        scale+=.017f+.038f*incoming;
        if(c.id==4 || c.id==2)scale-=.014f;
        if(c.id==7)ybase=16;
        if(c.id==9)expose=1.18f;
        if(c.at==600 || c.at==631 || c.at==616)scale+=.13f;
        burn=.151f*incoming;
        roll=(.021f*std::sin(.73f*f)) * incoming;
    } else if(c.roll==Wings) {
        scale=1.023f;
        expose=1.18f;
        tip=(1-u)*-.031f;
    }
    float fade=title?1.f-ease((age-51)/8.f):1;
    float sx=src->width/float(w)/scale;
    float dx=(grain(4313u+f*11)-.5f)*(graphic?2.76f:1.2f)+incoming*15.4f*std::sin(1.63f*f);
    float dy=(grain(1391u+f*17)-.5f)*(graphic?3.35f:1.6f)+incoming*10.7f*std::sin(1.022f*f);
    float cp=std::cos(roll+tip)*sx,sp=std::sin(roll+tip)*sx;
    float centreX=(w*.5f+dx+xbase)*src->width/w;
    float centreY=(h*.5f+dy+ybase)*src->height/h;
    float shine=.99f+flicker*(graphic?.032f:.018f);
    const float leak=j%2?1:-1;
    float scratchX=grain(f/8+21)*w;
    float scratchGain=grain(f/8+331)>.883f?.14f:0;
    for(int y=border;y<h-border;y++){
        float line=(y-540.f);
        float sy=centreY+line*cp;
        float signal=0;
        if(graphic && age<4)signal=std::exp(-age*1.21f);
        if(c.roll==Field && c.first==0 && age>=18)signal=(age-17)*.137f;
        float ux=centreX-line*sp+signal*(grain(y/23+f*199)-.5f)*33;
        float split=signal*17.4f;
        float scan=(y%4==0?.959f:y%4==2?1.026f:1.f);
        if(graphic)scan=1+(scan-1)*.734f;
        float tracking=sat(1-std::abs((y+f*27)%1220-814.f)*.024f);
        scan+=tracking*.021f;
        float scratch=scratchX+line*.004f+grain(f+13)+std::sin(.012f*y)*.67f;
        float gate=sat(std::min(y-border+1,h-border-y)*.56f);
        for(int x=0;x<w;x++){
            float a=x-960.f;
            float v=sy+sp*a, t=ux+cp*a;
            RGB pixel=src->sample(t,v);
            float rr=(a*a*1.02e-6f+line*line*1.9e-6f);
            if(!graphic){
                // A small unsharp pass after the 720p lenses. Never
                // sharpen the holdout or push blood blooms into white.
                if(src->width<1600){
                    RGB soft=(src->sample(t-.82f,v)+src->sample(t+.82f,v)+
                              src->sample(t,v-.82f)+src->sample(t,v+.82f))*.25f;
                    pixel=pixel+(pixel-soft)*.397f;
                }
                pixel=grade(pixel,expose,rr)*(1-.162f*rr);
            }
            if(!graphic) {
                float shadows=1-ease((pixel.value()-23)/92);
                pixel=pixel+RGB{2.7f,-.6f,7.2f}*shadows;
                float yellow=std::min(pixel.r,pixel.g)-pixel.b;
                pixel=pixel+RGB{6,0,2}*sat(yellow/48);
            }
            if(split>.12f){
                pixel.r=mix(pixel,src->sample(t+split,v),.82f).r;
                pixel.b=mix(pixel,src->sample(t-split,v),.82f).b;
            }
            auto bloom=glow.halo(t/src->width,v/src->height);
            float exposure=graphic?(title?.191f:.108f):.253f;
            pixel=pixel+bloom*(exposure*(1-sat(.0028f*pixel.value())));
            if(burn>0){
                float side=1.f+leak*a*.001f;
                float flare=burn*(.09f+.24f*side*side*side);
                pixel=pixel+RGB{185,37,117}*flare;
            }
            float ss=sat(1.38f-std::abs(scratch-x))*scratchGain;
            float n=tooth(x+f*1789,y-f*997);
            float scaleN=graphic?5:4;
            float pushed=.85f-std::abs(pixel.value()-114.f)*.002f;
            pixel=(pixel*(shine*scan)+mono(scaleN*n*pushed+ss*(124+n*75)))*fade;
            out.set(x,y,pixel*gate);
        }
    }
    if(f<710)reel(out,f,graphic?1.32f:.71f);
    out.save(prints/(number(f)+".png"));
}
// Use the graded frames for the contact sheet, including the final crop.
void gallery() {
    Image sheet;
    sheet.height=2*h;
    sheet.data.resize(3*sheet.width*sheet.height);
    int index=0;
    for(int i=0;i<cuts;i++) {
        const auto &c=edit[i];
        if(c.roll!=Card && c.roll!=Title)continue;
        if(index>=8 || c.id!=(index<7 ? order[index] : 0))
            throw std::runtime_error("Card order does not match billing");
        auto file=prints/(number(c.at+(edit[i+1].at-c.at)/2)+".png");
        Image src(file);
        if(src.width!=w || src.height!=h)throw std::runtime_error(file.string());
        for(int y=0;y<h/2;y++)for(int x=0;x<w/2;x++)
            sheet.set(x+(index%2)*w/2,y+(index/2)*h/2,src.sample(2*x+.5f,2*y+.5f));
        ++index;
    }
    if(index!=8)throw std::runtime_error("Expected seven introductions and one end title");
    sheet.save(work/"Throughborn-Cards.png");
}
} // namespace seven

int main(int argc,char **argv)try{
    using namespace seven;
    string job=argc>1?argv[1]:"print";
    if(job=="gallery"){gallery();return 0;}
    if(job!="print" && job!="cards" && job!="proof")return 2;
    prepare(job=="cards");
    if(job=="cards")return 0;
    // Permit reprinting by frame number without touching other reels.
    vector<int> frames;
    if(argc>2) {
        for(int j=2;j<argc;j++) {
            int f=std::stoi(argv[j]);
            if(f<0 || f>=720)throw std::runtime_error("Frame out of range");
            frames.push_back(f);
        }
    } else for(int f=0;f<720;f++){
        int n=cut(f),age=f-edit[n].at;
        if(job=="print" || age==0 || age==4 || f+1==edit[n+1].at)frames.push_back(f);
    }
    std::exception_ptr error=nullptr;
    std::mutex m;
    std::atomic<size_t> n{0};
    auto run=[&](){
        try {
            for(;;){
                size_t i=n++;
                if(i>=frames.size())break;
                finish(frames[i]);
                if(i%40==0)std::cout<<"Proofed "<<frames[i]<<std::endl;
            }
        }catch(...){std::lock_guard<std::mutex> guard(m);error=std::current_exception();n=frames.size();}
    };
    std::thread threads[5];
    for(auto &t:threads)t=std::thread(run);
    for(auto &t:threads)t.join();
    if(error)std::rethrow_exception(error);
    if(argc==2 && job=="print")gallery();
    std::cout<<"Wrote "<<frames.size()<<" frames to "<<prints<<std::endl;
    return 0;
}catch(const std::exception &ex){
    std::cerr<<ex.what()<<"\n";return 1;
}
