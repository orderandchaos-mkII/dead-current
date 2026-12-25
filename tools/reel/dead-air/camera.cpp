// Dead Current. In-engine unit for the general trailer.
// A scratch Game per setup, no saved profile or window. Timings are host ticks.
#include "benchmark.hpp"
#include "stills.hpp"
#include "weather-fixture.hpp"
#include "return-fixture.hpp"
#include "../live-fire/action.hpp"
#include "../seven/portraits.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <jpeglib.h>

extern "C" {
void *eglGetProcAddress(const char *);
int eglInitialize(void *, int *, int *);
int eglChooseConfig(void *, const int *, void **, int, int *);
void *eglCreateContext(void *, void *, void *, const int *);
void *eglCreatePbufferSurface(void *, void *, const int *);
int eglMakeCurrent(void *, void *, void *, void *);
}

namespace dc::promo {
namespace fs=std::filesystem;
using livefire::bearing;
using livefire::ease;
void check(bool ok,const string &msg){if(!ok)throw std::runtime_error(msg);}
void display(int w,int h){
    auto get=reinterpret_cast<void *(*)(int,void *,const int *)>(eglGetProcAddress("eglGetPlatformDisplayEXT"));
    check(get,"No ANGLE");
    int platform[]={0x3203,0x3450,0x3209,0x3487,0x3038};
    void *d=get(0x3202,nullptr,platform),*cfg=nullptr;
    check(eglInitialize(d,nullptr,nullptr),"No EGL display");
    int n=0,config[]={0x3033,1,0x3040,64,0x3025,24,0x3024,8,0x3023,8,0x3022,8,0x3021,8,0x3038};
    check(eglChooseConfig(d,config,&cfg,1,&n)&&n,"No EGL config");
    int size[]={0x3057,w,0x3056,h,0x3038},api[]={0x3098,3,0x3038};
    auto surface=eglCreatePbufferSurface(d,cfg,size),ctx=eglCreateContext(d,cfg,nullptr,api);
    check(eglMakeCurrent(d,surface,surface,ctx),"Cannot start the offscreen camera");
    std::cout<<glGetString(GL_RENDERER)<<std::endl;
}
void jpeg(Sheet &img,const string &path){
    check(fs::space(fs::path(path).parent_path()).available>550ull*1024*1024,
          "Low space, stopped before "+path+" (can resume)");
    jpeg_compress_struct c{};
    jpeg_error_mgr err;
    c.err=jpeg_std_error(&err);
    jpeg_create_compress(&c);
    auto file=std::fopen((path+".part").c_str(),"wb");
    check(file,"Cannot open "+path);
    jpeg_stdio_dest(&c,file);
    c.image_width=img.w;c.image_height=img.h;c.input_components=4;c.in_color_space=JCS_EXT_RGBA;
    jpeg_set_defaults(&c);
    c.comp_info[0].v_samp_factor=1; // 4:2:2, full vertical resolution
    jpeg_set_quality(&c,92,true);
    jpeg_start_compress(&c,true);
    while(c.next_scanline<c.image_height){
        JSAMPROW row=img.pixels.data()+4*img.w*(img.h-1-c.next_scanline);
        jpeg_write_scanlines(&c,&row,1);
    }
    jpeg_finish_compress(&c);jpeg_destroy_compress(&c);
    check(!std::fclose(file),"Write failed");
    fs::rename(path+".part",path);
}
struct Roll {
    App &app;
    Game &g;
    Renderer &r;
    Actor &a;
    Player &p;
    Input &in;
    View &v;
    int w,h,step;
    string root,scene;
    Sheet plate;
    std::unique_ptr<Mixer> mix;
    std::ofstream tape,log;
    struct Exposure {string lens;int first,stop,stride;};
    vector<Exposure> shots;
    Roll(App &app,int w,int h,int step,string dir,string scene):app(app),g(app.game),r(app.scene),
        a(g.a[0]),p(g.p[0]),in(g.input[0]),v(app.v),w(w),h(h),step(step),root(dir),scene(scene),plate(w,h){
        fs::create_directories(root+scene);
        tape.exceptions(std::ios::failbit|std::ios::badbit);
        tape.open(root+scene+"/audio.f32",std::ios::binary);
        log.open(root+scene+"/events.txt");
        app.ui.w=1280;app.alive=true;app.page=Raid;app.inv={};app.message=0;
        v={};v.menu=false;v.quality=View::Ultra;
        r.fxRound=-1;
        std::cout<<"Rolling "<<scene<<std::endl;
    }
    string file(const string &lens,int n)const {
        std::ostringstream out;
        out<<root<<scene<<"/"<<lens<<"-"<<std::setw(4)<<std::setfill('0')<<n
           <<(lens=="parts"?".png":".jpg");
        return out.str();
    }
    bool wanted(const string &lens,int n)const{
        for(auto &e:shots)if(lens==e.lens&&n>=e.first&&n<e.stop&&(n-e.first)%e.stride==0){
            if(step==0)return false;
            if(step>1&&(n-e.first)%(step*e.stride)&&n+e.stride<e.stop)continue;
            return !fs::exists(file(lens,n));
        }
        return false;
    }
    void print(const string &lens,int n,View cam,int eye=0,bool ui=false) {
        if(!wanted(lens,n))return;
        r.render(g,eye,cam,w,h);
        if(ui&&w>h)app.draw();
        plate.take(0,0,w,h);
        jpeg(plate,file(lens,n));
        if(n%30==0)std::cout<<scene<<" / "<<lens<<" "<<n<<std::endl;
    }
    void exterior(const string &lens,int n,Vec from,float level,Vec to,float aim,float zoom,float off=0){
        if(!wanted(lens,n))return;
        auto &eye=g.a[1];auto save=eye;
        eye={};eye.pos=from;eye.jump=level-1.62f+elevation(to,g.bits)-elevation(from,g.bits);
        View cam;cam.menu=false;cam.quality=View::Ultra;cam.cleanPlate=true;
        cam.time=g.time*tick;cam.ads=1;cam.zoom=zoom;
        cam.yaw=eye.yaw=bearing(from,to)-std::atan(off*w/(1.47f*zoom*h));
        cam.pitch=eye.pitch=std::atan2(elevation(to,g.bits)+aim-eye.eye(g.bits),dist(from,to));
        print(lens,n,cam,1);eye=save;
    }
    void record(int n){
        auto &m=*mix;
        m.ambience(a,p,g.time,0,g.bits,g.switchboard,&g);
        for(const auto &e:g.events){
            if(dialogue::valid(e))continue;
            m.sound(e,a,0,g.bits,g.time);
            log<<n<<" sound "<<int(e.kind)<<" from "<<int(e.who)<<" hit "<<int(e.hit)<<'\n';
        }
        m.impactsFor(g,a,0);
        float x[1600];m.mix(x,800);tape.write(reinterpret_cast<const char*>(x),sizeof x);
    }
    void stage(int district=2,bool night=false,int start=1102){
        check(g.selectDistrict(district)&&g.command(0,Command::dress(1,wear::Outfit::issue(1)))&&
              g.command(0,{Action::Accept,0,0}),"Could not book Dead air");
        auto &gun=g.user[0].gear.arms[Sling];
        gun={Lumen,deviceReel::direction(Lumen).parts};gun.charge=gun.capacity();
        g.user[0].gear.active=Sling;
        check(g.command(0,{Action::Deploy}),"Rejected kit");
        for(int i=clients;i<actors;i++){g.a[i]={};g.bots[i]={};}
        g.switchboard={};g.invocation={};g.haunt={};g.bolts={};g.encounter={};g.beacons={};g.choir={};g.pursuit={};
        g.nextRival=g.relief.musterAt=g.relief.waveAt=g.relief.checkAt=g.relief.horrorAt=limit;
        g.events.clear();g.effects.clear();g.time=start;g.night=night;
        g.appearance(0);v.time=g.time*tick;
        weatherTest::opening(g.bits,storm::Sky::Clear);
    }
    void move(int n) {
        v.yaw=in.yaw;v.pitch=in.pitch;
        g.step();
        v.time=g.time*tick;v.gait.update(a,p,in,v.yaw,tick,g.held(0));
        v.ads+=(in.ads-v.ads)*(1.f-std::exp(-tick*19.f));
        r.updateEffects(g,tick,0);
        record(n);
        g.effects.clear();g.events.clear();
    }
    void location(){
        stage(scene=="pier"?1:scene=="crane"?0:2);
        auto &map=trial::layout(g.bits.district);
        const bool phone=scene=="phone";
        auto tel=map.phones[0];
        a.pos=phone?tel.pos+tel.facing*1.8f:scene=="desk"?Vec{16.99f,-38.42f}:
            scene=="pier"?Vec{65,45}:scene=="crane"?Vec{-102.94f,170.76f}:Vec{32,-36};
        a.hp=0;
        if(phone)weatherTest::opening(g.bits,storm::Sky::Rubine);
        for(int n=0;n<360;++n){
            ++g.time;v.time=g.time*tick;
            r.updateEffects(g,tick,0);
            record(n);
            const float t=n/180.f;
            if(phone){
                Vec base=tel.pos+tel.facing*(2.05f-1.42f*ease(n,-25,119));
                Vec side{tel.facing.z,-tel.facing.x};
                exterior("line",n,base+side*(.58f-.95f*ease(n,-35,122)),1.21f+.62f*t,tel.pos+tel.facing*.09f,1.49f+.015f*t,1.31f+.21f*t);
            }else if(scene=="desk"){
                Vec focus{13.54f,-35.95f};
                exterior("tape",n,{16.92f-1.96f*t,-38.29f+2.18f*t},1.46f+.38f*t,focus,1.48f+.22f*t,1.26f+.35f*t);
                exterior("reel",n,{9.36f+3.47f*t,-33.93f-2.2f*t},1.04f+.66f*t,{13.06f,-36.01f},1.58f+.13f*t,1.18f+.85f*t);
            }else if(scene=="front"){
                exterior("street",n,{34.25f-2.87f*t,-32.4f-4.03f*t},.34f+1.38f*t,{26,-36},2.53f-.44f*t,1.28f-.08f*t);
                exterior("air",n,{39-6.9f*t,-49+11*t},11.f-8.88f*t,{25,-36},2.35f,1.18f+.14f*t);
            }else if(scene=="pier"){
                float u=n/360.f;
                Vec cam={65.2f+1.4f*u,46.2f-3.45f*u};
                Vec aim=cam+front(.612f+.041f*u)*21.f;
                float ground=elevation(a.pos,g.bits)-elevation(aim,g.bits);
                exterior("sun",n,cam,ground+1.28f+1.79f*u,aim,ground+6.12f+2.47f*u,1.09f+.17f*u);
                aim=cam+front(.356f+.009f*u)*21.f;
                ground=elevation(a.pos,g.bits)-elevation(aim,g.bits);
                exterior("eclipse",n,cam,ground+2.28f+1.79f*u,aim,ground+3.49f+1.91f*u,1.06f+.22f*u);
            }else if(scene=="crane"){
                exterior("yard",n,{-104.f+6.9f*t,171.08f-2.14f*t},.38f+1.92f*t,{-90,164},5.33f-1.42f*t,1.12f+.14f*t);
            }
        }
    }
    void action();
    void encounter();
    void job();
    void run();
    void strike();
    void bench();
    void play();
};
#include "../first-light/strike.inc"
#include "scenes.inc"
void shoot(int argc,char **argv){
    check(argc>=6,"camera ASSETS/ WORK/ WIDTH PREVIEW-STEP PLAN [ROLL ...]");
    const string format=argv[3];
    const bool portrait=format.back()=='p';
    const int w=std::stoi(format),h=portrait?w*16/9:w*9/16,step=std::stoi(argv[4]);
    const string base=argv[2],path=base+(portrait?"tall-":"")+(step==1?"rush/":step==0?"test/":"scout/");
    check(w>=288&&w<=1920&&h<=1920&&w%(portrait?9:16)==0&&step>=0,"Invalid camera size or step");
    std::ifstream list(base+argv[5]);
    check(bool(list),"No shot list");
    vector<string> names;vector<std::pair<string,Roll::Exposure>> plan;
    string name;Roll::Exposure e;
    while(list>>name>>e.lens>>e.first>>e.stop>>e.stride){
        if(argc>6&&std::find(argv+6,argv+argc,name)==argv+argc)continue;
        if(std::find(names.begin(),names.end(),name)==names.end())names.push_back(name);
        check(e.first>=0&&e.stop>e.first&&e.stride>0,"Invalid exposure "+name);
        plan.emplace_back(name,e);
    }
    check(!names.empty(),"No matching rolls");
    display(w,h);
    auto app=std::make_unique<App>(1986,argv[1]);
    app->scene.init(argv[1]);app->ui.init(argv[1]);
    fs::create_directories(path);
    auto sample=[&](string name,auto &a){
        std::ofstream f(path+name+".f32",std::ios::binary);
        f.write(reinterpret_cast<const char*>(a.data()),a.size()*sizeof(float));
        check(f&&a.size(),"Bad sample "+name);
    };
    auto &mx=app->audio.mixer;
    sample("ring",mx.phoneRing);sample("up",mx.receiverClicks[0]);sample("down",mx.receiverClicks[1]);
    sample("jump",mx.bank[int(Sound::PortalJump)]);
    sample("clink",mx.bank[int(Sound::Clink)]);
    for(auto &s:names){
        app->game=Game(1986);
        // Do not carry reverb, previous loops or acoustic tails between sets.
        Roll unit(*app,w,h,step,path,s);
        unit.mix=std::make_unique<Mixer>(argv[1],false);
        for(auto &a:plan)if(s==a.first)unit.shots.push_back(a.second);
        unit.play();
    }
}
} // namespace dc::promo
int main(int argc,char **argv){
    try {dc::promo::shoot(argc,argv);}
    catch(const std::exception &e){std::cerr<<"Dead air: "<<e.what()<<std::endl;return 1;}
    return 0;
}
