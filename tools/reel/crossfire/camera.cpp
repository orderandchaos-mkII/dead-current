// Offline negative for Crossfire. No player profile, network or save path.
// 60 Hz simulation, 30 Hz camera, 48 kHz stereo. The preview cadence only
// changes readback, never the simulation, effects update or sound timing.
#include "benchmark.hpp"
#include "stills.hpp"
#include "impacts_audio.hpp"
#include "device-reel.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <functional>
#include <sstream>
namespace dc::film {
namespace fs=std::filesystem;
inline float ramp(float n,float l=0,float h=1){return clamp((n-l)/(h-l),0.f,1.f);}
inline float ease(float n,float l=0,float h=1){float f=ramp(n,l,h);return f*f*(3.f-2.f*f);}
inline Vec spot(float e,float s){return {s-275,500-e};}
inline float az(Vec a,Vec b){return std::atan2(b.x-a.x,a.z-b.z);}
inline std::string xy(Vec a) {
    std::ostringstream s;s<<std::fixed<<std::setprecision(2)<<500-a.z<<","<<275+a.x;return s.str();
}
void chart(Game &g, const string &where,int area) {
    if(!g.selectDistrict(area)||!g.command(0,{Action::Deploy}))throw std::runtime_error("District unavailable");
    for(int j=0;j<actors;j++) if(g.a[j].hp>0)std::cout<<j<<" "<<int(g.a[j].faction)<<" "<<xy(g.a[j].pos)
        <<" look "<<int(g.a[j].look)<<" weapon "<<int(g.bots[j].issued.frame)<<'\n';
    int n=0;
    for(auto &e:world(g.bits).exits)std::cout<<"exit "<<n++<<" "<<xy(e)<<" "<<e.name<<'\n';
    std::ofstream out(where+"/survey"+std::to_string(area)+".pgm",std::ios::binary);
    out<<"P5\n3040 1672\n255\n";
    for(int y=0;y<1672;y++)for(int x=0;x<3040;x++){
        Vec q=spot(120+x*.25f,66+y*.25f);
        out.put(char(blocked(q,g.bits,.31f)?32:blocked(q,g.bits,.86f)?98:shelterRoom(q,g.bits)>=0?148:226));
    }
}
// Isolated effects used as accents on top of the spatial mix.
void samples(const string &root,const string &dir){
    Mixer mx(root);
    auto save=[&](const string &name,const vector<float> &a){
        std::ofstream file(dir+"/"+name+".f32",std::ios::binary);
        file.write(reinterpret_cast<const char*>(a.data()),a.size()*sizeof(float));
        if(a.empty()||!file)throw std::runtime_error("Empty cue "+name);
    };
    for(int i=0;i<int(Call::Count);i++)save("ox-"+std::to_string(i),visitorClip(Visitor::Kiln,Call(i)));
    for(int i=0;i<int(impacts::Kind::Count);i++)save("hit-"+std::to_string(i),impacts::clip(impacts::Kind(i),247));
    save("cloth",mx.coatDrop);
    save("line",mx.receiverClicks[0]);
    save("end",mx.receiverClicks[1]);
}
// The five sockets from the filmed workbench build, carried through
// the last reload insert and the Ice Docks firefight.
constexpr Kit::Sockets featured{Prism,None,None,Cascade,Laser,None,Rake,None,None,SpineMag};
struct Roll {
    App &app;
    string dir;
    int w,h,step;
    Sheet plate;
    std::ofstream audio,log;
    int start=0,end=9999;
    bool halfSpeed=false;
    float last[2]{};
    const Sheet *match=nullptr;
    float reveal=1;
    Roll(App &a,string p,int width,int stride) : app(a),dir(p+"/"),w(width),h(width*9/16),step(stride),
      plate(w,h),audio(dir+"raid.f32",std::ios::binary),log(dir+"events.tsv") {
        if(!audio || !log)throw std::runtime_error("No take directory");
        app.page=Raid;app.alive=true;app.ui.w=1280;
        app.v.menu=false;app.v.quality=4;
    }
    bool take(int i)const{return step>0 && i>=start && i<end && i%step==0;}
    void grab(int i,Game &g,View &v,int id=0,bool hud=false) {
        if(!take(i))return;
        app.scene.render(g,id,v,w,h);
        if(hud)app.draw();
        plate.take(0,0,w,h);
        if(match){
            // A narrow travelling matte moves across the shoulder, between
            // aligned first- and third-person renders of this very tick.
            for(int x=0;x<w;x++){
                float t=ease(1.42f*reveal+x/float(w)-1,0,.42f);
                for(int y=0;y<h;y++)for(int channel=0;channel<3;channel++){
                    int k=(y*w+x)*4+channel;
                    plate.pixels[k]=uint8_t(plate.pixels[k]*t+match->pixels[k]*(1-t)+.5f);
                }
            }
        }
        // Hardware pointers never enter the GL framebuffer. Reproduce the
        // recorded pointer with a small high-contrast arrow in UI units.
        if(hud && app.page==Pack) {
            const float unit=float(w)/app.ui.w;
            for(int y=0;y<30*unit;y++)for(int x=0;x<22*unit;x++){
                auto inside=[](float a,float b){
                    return (a>=0 && a<=.89f*b && b<=16+.07f*a && a<16.2f) ||
                           (b>11 && b<24 && a>.42f*b-.72f && a<.42f*b+3.15f) ||
                           (a>=0 && a<=6 && b>14 && b<=21-a);
                };
                const float a=x/unit-2,b=y/unit-2;
                bool ink=inside(a,b);
                if(!ink && !inside(a-1.3f,b) && !inside(a+1.3f,b) &&
                   !inside(a,b-1.3f) && !inside(a,b+1.3f))continue;
                int sx=int(app.mx*unit)+x-2*unit,sy=h-1-int(app.my*unit)-y+2*unit;
                if(sx<0 || sx>=w || sy<0 || sy>=h)continue;
                auto pixel=&plate.pixels[(sy*w+sx)*4];
                pixel[0]=ink?(app.inv.dragging?89:255):4;
                pixel[1]=ink?255:11;
                pixel[2]=ink?(app.inv.dragging?215:255):18;
            }
        }
        std::ostringstream name;
        name<<dir<<std::setfill('0')<<std::setw(4)<<i;
        png_image img{};
        img.version=PNG_IMAGE_VERSION;img.width=w;img.height=h;img.format=PNG_FORMAT_RGBA;
        img.flags=PNG_IMAGE_FLAG_FAST;
        if(!png_image_write_to_file(&img,(name.str()+".png").c_str(),0,plate.pixels.data(),-4*w,nullptr))
            throw std::runtime_error(img.message);
        if(i%12==0)std::cout<<name.str()<<std::endl;
    }
    void sound(Game &g,View &v,int at){
        auto &mx=app.audio.mixer;
        auto ear=g.a[0];ear.yaw=v.yaw;
        mx.ambience(ear,g.p[0],g.time,0,g.bits,g.switchboard);
        for(auto &e:g.events){
            if(dialogue::valid(e))continue;
            log<<at<<'\t'<<int(e.kind)<<'\t'<<int(e.who)<<'\t'<<xy(e.pos)<<'\t'<<int(e.hit)<<'\n';
            if(e.who==0 && e.kind==Sound::Pulse){v.flare=1;if(e.hit)v.hit=.16f;}
            if(e.who==0 && e.kind==Sound::Contact && e.hit)v.hit=.12f;
            mx.sound(e,ear,0,g.bits,g.time);
        }
        mx.impactsFor(g,ear,0);
        float samples[1600]={};
        mx.mix(samples,800);
        if(halfSpeed){
            // One native physics tick per picture on overcranked shots.
            // Varispeed the stereo game recording with the same ratio.
            float slow[3200];
            for(int j=0;j<800;j++)for(int c=0;c<2;c++){
                float x=samples[2*j+c];
                slow[4*j+c]=(last[c]+x)*.5f;
                slow[4*j+c+2]=last[c]=x;
            }
            audio.write(reinterpret_cast<char*>(slow),sizeof(slow));
        }else audio.write(reinterpret_cast<char*>(samples),sizeof(samples));
        app.scene.updateEffects(g,tick,0);
        g.events.clear();g.effects.clear();
    }
    void handling(Item item){
        auto fit=deviceReel::direction(item).parts;
        if(item==Shrike)fit=featured;
        else if(fit[4]==Laser)fit[4]=None;
        deviceReel::play(item,[&](Game &g,View &v,int at){
            v.quality=4;
            sound(g,v,at);
            if(at%2==0)grab(at/2,g,v);
        },deviceReel::Handling,&fit);
    }
};
#include "scenes.hpp"
}
int main(int argc,char **argv){
    using namespace dc;
    using namespace dc::film;
    try {
        if(argc<6)throw std::runtime_error("crossfire ASSETS OUTPUT SHOT WIDTH STEP [FRAMES [FIRST UNTIL]]");
        const string root=argv[2],name=argv[3];
        int w=std::stoi(argv[4]),stride=std::stoi(argv[5]);
        if(w<320 || w%16 || stride<0)throw std::runtime_error("Invalid size or cadence");
        const auto dest=root+"/"+name;
        fs::create_directories(dest);
        if(name=="samples"){samples(argv[1],dest);return 0;}
        if(name=="chart"){
            for(int i=0;i<2;i++)chart(*std::make_unique<Game>(1986),dest,i);
            return 0;
        }
        SDL_Window *window=nullptr;
        SDL_GLContext context=nullptr;
        if(stride){
            if(!SDL_Init(SDL_INIT_VIDEO))throw std::runtime_error(SDL_GetError());
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
            SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
            SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
#ifdef __APPLE__
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,4);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
            window=SDL_CreateWindow("Dead Current // Crossfire",w,w*9/16,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
            if(!window || !(context=SDL_GL_CreateContext(window)))throw std::runtime_error(SDL_GetError());
            std::cout<<glGetString(GL_RENDERER)<<std::endl;
        }
        {
            auto app=std::make_unique<App>(1986,argv[1]);
            if(stride){app->scene.init(argv[1]);app->ui.init(argv[1]);}
            Roll film(*app,dest,w,stride);
            if(argc>8){film.start=std::stoi(argv[7]);film.end=std::stoi(argv[8]);}
            run(film,name,argc>6?std::stoi(argv[6]):0);
        }
        if(window){SDL_GL_DestroyContext(context);SDL_DestroyWindow(window);SDL_Quit();}
        return 0;
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 2;}
}
