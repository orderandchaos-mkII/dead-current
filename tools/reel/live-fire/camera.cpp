// Live Fire. Local off-screen capture, 60 Hz game and 48 kHz stereo.
#include "benchmark.hpp"
#include "stills.hpp"
#include "action.hpp"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <jpeglib.h>

namespace dc::livefire {
namespace fs=std::filesystem;
constexpr int observer=clients-1;
// Only the local film unit has the actual inventory, including rail choice.
// Reports and reloads replace the cue, so reapply the known mount each tick.
void identify(Renderer &r,const Unit &u) {
    auto &cue=r.handling[0];
    if(cue.frame==None)cue={u.s.gun};
    cue.railTorch=u.p.torch && u.p.kit().has(Torch) && u.p.gear.helmetMod!=Torch;
}
struct Angle {
    string lens;
    int start,end,by;
    bool has(int n)const{return n>=start && n<end && (n-start)%by==0;}
};
// Move the observer in scene space. Focal length and blocking change for
// portrait film, without displacing either the actor or the hit volumes.
View witness(Unit &u,const string &lens,int n,bool tall) {
    auto &g=u.g;
    auto &eye=g.a[observer];
    eye={};
    auto view=[&](Vec from,float level,Vec focus,float high,float zoom) {
        eye.pos=from;eye.jump=level-1.62f;
        View v;v.menu=false;v.quality=View::Ultra;v.cleanPlate=true;
        v.time=u.v.time;v.yaw=eye.yaw=bearing(from,focus);
        v.pitch=eye.pitch=std::atan2(elevation(focus,g.bits)+high-eye.eye(g.bits),dist(from,focus));
        v.ads=1;v.optic=true;v.zoom=zoom;
        return v;
    };
    const auto &s=u.s;
    const Vec a=u.a.pos,f=front(u.in.yaw),x=right(u.in.yaw);
    const auto &actor=g.a[(s.gun==Vesper&&!u.finale&&n>=72)||(s.gun==Lumen&&n>=93)||
        (s.gun==Shrike&&n>=80)||(s.gun==Breaker&&n>=78)?u.other:u.lead];
    const Vec b=actor.pos;
    const float time=n/60.f;
    const float t=ease(n,8,140);
    const float h=actor.faction==2?(u.finale?1.38f:1.08f):1.31f;
    const float player=1.41f;
    if(lens=="lamp"){
        // Slide past the lit side of the handguard, letting the beam clear
        // the lens just before the trigger breaks. Stay out of the bore.
        const float p=ease(n,-7,75),theta=.26f+1.21f*p;
        const bool compact=isSidearm(s.gun);
        const float r=(compact?.86f:1.12f)+.37f*p;
        const Vec pivot=a+f*((compact?.505f:.624f)-.11f*p)+x*.154f;
        const Vec cam=pivot+f*(r*std::cos(theta))-x*r*std::sin(theta);
        return view(cam,1.30f+.32f*p,pivot,1.443f,compact?1.62f:1.83f);
    }
    if(lens=="wash"){
        const float p=ease(n,0,140);
        const Vec cam=a-f*(1.09f+.87f*p)-x*(.74f+.32f*p);
        return view(cam,1.84f+.67f*p,a+f*(2.24f+.28f*p),1.33f,1.56f);
    }
    if(lens=="chamber"){
        const float p=ease(n,s.gun==Toll?104:144,s.gun==Toll?188:257);
        const Vec cam=a+f*(.35f+.78f*p)-x*(1.11f-.16f*p);
        return view(cam,1.51f-.43f*p,a+f*.525f+x*.14f,1.306f,1.76f);
    }
    if(lens=="bore" || lens=="left") {
        float d=lens=="left"?-1:1;
        float pull=ease(n,6,79),r=1.38f+.38f*pull;
        float arc=.247f+1.59f*pull;
        Vec cam=a+f*(.32f+r*std::cos(arc))+x*(.17f+d*r*std::sin(arc));
        Vec mark=a+f*(.55f-.18f*pull)+x*.188f;
        return view(cam,1.175f+.175f*pull,mark,player+.025f, tall?.81f:1.68f);
    }
    if(lens=="orbit") {
        const float q=ease(n,22,142);
        float yaw=u.in.yaw-2.69f+q*2.19f;
        Vec from=a+front(yaw)*(2.69f-.42f*q);
        return view(from,.69f+.46f*q,a+f*(.52f-.19f*q),1.14f+.21f*q,tall?.89f:1.51f);
    }
    if(lens=="back"||lens=="follow") {
        float d=lens=="back"?1:-1;
        Vec from=a+x*(d*(1.08f-.36f*t))-f*(1.72f-.54f*t);
        Vec focus=a+f*(1.78f+.63f*t)+x*(tall?0.f:d*.19f);
        return view(from,1.02f+.94f*t,focus,1.32f+.026f*t,tall?.86f:1.32f);
    }
    if(s.gun==Shrike) {
        // North Ice has only a narrow aisle between the spools and cabinets.
        const float q=ease(n,73,113);
        if(lens=="rail"){
            Vec cam=u.spot(6.45f+1.18f*q,-1.81f);
            if(tall)cam=u.spot(.53f+q,-1.48f);
            return view(cam,tall?2.32f+q*.54f:3.39f-.65f*q,
                u.spot(tall?5.18f:7.07f,.5f),1.14f,tall?.75f:.62f);
        }
        if(lens=="low"){
            float travel=ease(n,106,153);
            auto cam=b-u.along*(2.88f-.81f*travel)-u.across*(1.71f-.48f*travel);
            float focus=1.23f+.22f*ease(n,110,134)-.15f*ease(n,144,158);
            return view(cam,.64f+.76f*travel,b,focus,(tall?.74f:1.44f)*(1-.19f*travel));
        }
    }
    if(u.finale && lens=="opposite"){
        // Keep the whole charge between the edges of the dockside frame.
        // In portrait look down the lane, stacking the two subjects in depth.
        const Vec mid=(a+b)*.5f,dir=front(bearing(a,b)),side=right(bearing(a,b));
        const float radius=dist(a,b),p=ease(n,82,131);
        if(tall){
            Vec cam=a-dir*(2.55f+.65f*p)-side*(1.05f+.14f*p);
            return view(cam,2.93f+2.53f*p,a+dir*(radius*.38f),1.16f,1.13f);
        }
        Vec cam=mid-side*(radius*.58f+2.65f)+dir*(.38f-.65f*p);
        return view(cam,1.25f+1.35f*p,mid,1.26f,1.02f);
    }
    if(lens=="rail"||lens=="opposite"){
        float d=lens=="rail"?1:-1;
        float radius=dist(a,b);
        float zoom=tall?.52f:1.24f;
        Vec mid=a*.5f+b*.5f;
        Vec cam=mid+x*(d*(radius*.55f+1.83f))+f*(.25f*radius*std::sin(time*1.55f));
        return view(cam,.58f+1.1f*t,mid,1.13f,zoom);
    }
    if(lens=="near"||lens=="low"||lens=="over"){
        float d=lens=="near"?1:-1;
        const float pull=ease(n,25,155);
        Vec cam=b+x*(d*(1.74f+.81f*pull))-f*(2.53f+.78f*pull);
        if(lens=="over")cam=b-x*1.41f+f*2.09f;
        return view(cam,.52f+.64f*pull,b-f*.21f,h*.88f,(tall?.85f:1.68f)*(u.finale?.75f:1.f));
    }
    if(lens=="track"){
        float p=ease(n,0,161);
        Vec cam=b-x*(1.12f+1.45f*p)-f*2.81f;
        return view(cam,1.76f-1.14f*p,b-f*.24f,h*.91f,(tall?.84f:1.63f)*(u.finale?.81f:1.f));
    }
    if(lens=="under"){
        return view(a+x*(1.26f-.58f*t)+f*(2.2f+1.92f*t),.24f,a+f*.26f,1.18f,tall?.93f:1.68f);
    }
    if(s.gun==Kite) {
        // Keep the pistol and the Halo on the same firing line through
        // the strafe. The narrow frame stacks them along a diagonal.
        const float yaw=bearing(a,b);
        const Vec aim=front(yaw),side=right(yaw);
        if(lens=="sightline"){
            const float p=ease(n,-11,64);
            Vec cam=a+side*(tall?.428f-.077f*p:.725f-.188f*p)-aim*(.063f+.174f*p);
            Vec focus=a+aim*(1.12f+.046f*p)+side*(tall?.123f:.127f);
            return view(cam,tall?1.592f+.19f*p:1.323f+.134f*p,focus,
                        tall?1.564f+.067f*p:1.458f,tall?.943f:1.75f);
        }
        if(lens=="sidearm"){
            float p=ease(n,83,133);
            float arc=.47f+1.08f*p,d=.81f+.07f*p;
            Vec cam=a+side*(.16f+d*std::sin(arc))+aim*(.53f+d*std::cos(arc));
            return view(cam,1.31f+.20f*p,a+aim*(.54f-.124f*p)+side*.175f,
                        1.447f,tall?.825f:1.81f);
        }
        if(lens=="iris"){
            float p=ease(n,105,159);
            Vec cam=b-aim*(4.13f-.85f*p)+side*(2.24f-1.17f*p);
            return view(cam,1.14f+.66f*p,b,1.46f,tall?.868f:1.43f);
        }
    }
    if(lens=="street"){
        const float q=ease(n,-12,167);
        Vec cam=u.spot(-2.95f+4.85f*q,1.91f-3.3f*q);
        return view(cam,.56f+1.8f*q,u.spot(22),6.73f-2.6f*q,tall?.84f:1.19f);
    }
    throw std::runtime_error("Unknown shot "+lens);
}
struct Camera {
    string assets,root;
    int width,height;
    Renderer &r;
    Sheet negative;
    Camera(string dir,string out,int w,int h,Renderer &renderer):assets(dir),root(out+"/"),width(w),height(h),
      r(renderer),negative(w,h){fs::create_directories(out);}
    void print(const string &roll,int n,Game &g,int viewer,View v){
        r.render(g,viewer,v,width,height);
        negative.take(0,0,width,height);
        std::ostringstream path;
        path<<root<<roll<<"/"<<std::setfill('0')<<std::setw(3)<<n<<".jpg";
        // 4:4:4 intermediates keep the thin cyan, violet and red traces
        // intact until the delivery encoder converts the cut to 4:2:0.
        jpeg_compress_struct c{};
        jpeg_error_mgr errors;
        c.err=jpeg_std_error(&errors);
        jpeg_create_compress(&c);
        auto file=std::fopen(path.str().c_str(),"wb");
        if(!file)throw std::runtime_error("Cannot open "+path.str());
        jpeg_stdio_dest(&c,file);
        c.image_width=width;c.image_height=height;
        c.input_components=4;c.in_color_space=JCS_EXT_RGBA;
        jpeg_set_defaults(&c);
        for(int i=0;i<c.num_components;i++)c.comp_info[i].h_samp_factor=c.comp_info[i].v_samp_factor=1;
        jpeg_set_quality(&c,95,true);
        c.optimize_coding=TRUE;
        jpeg_start_compress(&c,true);
        while(c.next_scanline<c.image_height) {
            JSAMPROW row=negative.pixels.data()+4*width*(height-1-c.next_scanline);
            jpeg_write_scanlines(&c,&row,1);
        }
        jpeg_finish_compress(&c);
        jpeg_destroy_compress(&c);
        if(std::fclose(file))throw std::runtime_error("Cannot write "+path.str());
    }
    // The single Keel hit photographed at 24 exposures per physics tick.
    // Run the presentation clock at 1/1440 s and consume each host event
    // once. The world-space filament comes from the original impact.
    void ride(const Scene &s,const Angle &part) {
        if(s.gun!=Keel || part.end>72)throw std::runtime_error("Bad tracking shot");
        auto game=std::make_unique<Game>(1986+frameIndex(s.gun));
        auto &g=*game;
        Unit u(s,g);
        fs::create_directories(root+"keel-ride");
        r.fxRound=-1;
        for(int i=0;i<105;i++){
            u.advance(i);
            witness(u,"back",i,height>width);
            r.updateEffects(g,tick,observer);
            identify(r,u);
        }
        Strike path{};
        for(int i=0;i<72;++i) {
            if(i%24==0)u.advance(105+i/24);
            else {g.effects.clear();g.events.clear();}
            if(!i){
                for(auto &fx:g.effects)if(fx.kind==Fx::Contact && fx.owner==0)path=fx;
                if(path.owner<0)throw std::runtime_error("The Keel missed");
            }
            const float t=i/71.f;
            const auto &from=path.from;
            const Vec axis=path.to-from,lateral=right(bearing(from,path.to));
            const float run=.044f+.844f*(.22f*t+.78f*ease(t,.04f,.99f));
            const float toe=.018f+.128f*ease(t,-.06f,.49f)-.043f*ease(t,.59f,.96f);
            const float lift=.36f*std::sin(1.43f*pi*t)-.16f;
            float arc=.94f-.47f*std::sin(pi*t)+.29f*ease(t,.58f,1);
            if(height>width)arc*=.71f;
            auto &cam=g.a[observer];
            cam={};cam.pos=from+axis*run+lateral*arc;
            cam.jump=path.height(run)+lift-1.62f-elevation(cam.pos,g.bits);
            const float focus=std::min(1.f,run+toe);
            Vec b=from+axis*focus;
            View v;v.menu=false;v.cleanPlate=true;v.quality=View::Ultra;
            v.time=u.v.time+tick*(i%24)/24.f;
            v.yaw=cam.yaw=bearing(cam.pos,b);
            v.pitch=cam.pitch=std::atan2(path.height(focus)-cam.eye(g.bits),dist(cam.pos,b));
            v.ads=1;v.zoom=(height>width?.85f:1.21f)+.29f*ease(t,0,.23f)-.16f*ease(t,.77f,1);
            r.updateEffects(g,i==0?tick:tick/24,observer);
            identify(r,u);
            if(part.has(i))print("keel-ride",i,g,observer,v);
        }
    }
    // The slow track crosses from the shooter to the target. Record the
    // same host tick separately at both ends, before any return fire.
    void keelAudio(const Game &g, int target) {
        for(bool impact:{false,true}){
            auto layer=std::make_unique<Mixer>(assets,false);
            int listener=impact?target:0;
            const auto &ear=g.a[listener];
            for(const auto &e:g.events){
                if(impact && (e.kind==Sound::Hurt || e.kind==Sound::PlateHit ||
                              e.kind==Sound::PlateBreak) && e.who==target)
                    layer->sound(e,ear,target,g.bits,g.time);
                if(!impact && e.kind==Sound::Pulse && e.who==0)
                    layer->sound(e,ear,0,g.bits,g.time);
            }
            if(impact)layer->impactsFor(g,ear,target);
            std::ofstream track;
            track.exceptions(std::ios::badbit|std::ios::failbit);
            track.open(root+(impact?"keel-hit.pcm":"keel-shot.pcm"),std::ios::binary);
            float samples[1600];
            for(int n=0;n<60;++n){
                layer->mix(samples,800);
                track.write(reinterpret_cast<const char *>(samples),sizeof(samples));
            }
        }
    }
    void take(const Scene &s,const vector<Angle> &parts,bool pov) {
        int count=0;
        const string name=s.name;
        for(auto &part:parts)if((part.lens=="pov")==pov) {
            fs::create_directories(root+name+"-"+part.lens);
            count+=1+(part.end-part.start-1)/part.by;
        }
        if(!count)return;
        std::cout<<name<<(pov?" POV ":" tracking ")<<count<<" frames"<<std::endl;
        auto game=std::make_unique<Game>(1986+frameIndex(s.gun));
        auto &g=*game;
        Unit u(s,g);
        r.fxRound=-1;
        std::ofstream sound,log;
        std::unique_ptr<Mixer> mixer;
        if(pov){
            sound.exceptions(std::ios::badbit|std::ios::failbit);
            sound.open(root+name+".f32",std::ios::binary);
            log.exceptions(std::ios::badbit|std::ios::failbit);
            log.open(root+name+".tsv");
            mixer=std::make_unique<Mixer>(assets,false);
        }
        const int viewer=pov?0:observer;
        string lens;
        for(auto &part:parts)if(part.lens!="pov"){lens=part.lens;break;}
        for(int i=0;i<length;++i){
            u.advance(i);
            if(!pov){
                for(auto &part:parts)if(part.lens!="pov"&&part.has(i)){lens=part.lens;break;}
                witness(u,lens,i,height>width);
            }
            r.updateEffects(g,tick,viewer);
            if(!pov)identify(r,u);
            if(pov) {
                if(s.night && (!g.night || !u.p.torch || u.p.vision || !u.p.kit().has(Torch)
                                || u.p.gear.helmetMod==Torch || g.outage(u.a.pos)))
                    throw std::runtime_error(name+" lost the weapon light");
                if(s.gun==Keel && i==105)keelAudio(g,u.lead);
                auto &mx=*mixer;
                mx.ambience(u.a,u.p,g.time,0,g.bits,g.switchboard,&g);
                for(auto e:g.events){
                    if(dialogue::valid(e))continue;
                    mx.sound(e,u.a,0,g.bits,g.time);
                    if(e.kind==Sound::Pulse||e.kind==Sound::Mag)
                        log<<i<<'\t'<<int(e.who)<<'\t'<<(e.kind==Sound::Pulse?"fire":"reload")<<'\t'
                           <<int(e.hit)<<'\t'<<g.a[u.lead].hp<<'\t'<<g.a[u.other].hp<<'\n';
                }
                mx.impactsFor(g,u.a,0);
                float samples[1600];
                mx.mix(samples,800);
                sound.write(reinterpret_cast<const char *>(samples),sizeof(samples));
            }
            for(auto &part:parts)if((part.lens=="pov")==pov && part.has(i)) {
                View v=pov?u.v:witness(u,part.lens,i,height>width);
                print(name+"-"+part.lens,i,g,viewer,v);
                if(!--count && !pov)return;
            }
        }
    }
};
void shoot(Renderer &r,int argc,char **argv,int width,int height,const string &dir){
    Camera camera(argv[1],dir,width,height,r);
    const string only=argc>6?argv[6]:"all";
    std::ifstream list(argv[5]);
    if(!list)throw std::runtime_error("No shot list");
    vector<std::pair<string,Angle>> shots;
    string line;
    while(std::getline(list,line)){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream fields(line);
        string name;Angle cue;
        if(!(fields>>name>>cue.lens>>cue.start>>cue.end>>cue.by)||cue.start<0||cue.end>length||
           cue.start>=cue.end||cue.by<=0)throw std::runtime_error("Check shot "+line);
        if(std::none_of(std::begin(scenes),std::end(scenes),[&](auto &s){return name==s.name;}))
            throw std::runtime_error("Unknown scene "+name);
        shots.push_back({name,cue});
    }
    for(auto s:scenes){
        if(only=="night" || only=="night-"+string(s.name))s.night=true;
        else if(only!="all"&&only!=s.name)continue;
        vector<Angle> parts;
        for(auto &pair:shots)if(pair.first==s.name){
            if(pair.second.lens=="ride")camera.ride(s,pair.second);
            else parts.push_back(pair.second);
        }
        for(bool pov:{true,false})camera.take(s,parts,pov);
    }
}
} // namespace dc::livefire
int main(int argc,char **argv) {
    using namespace dc;
    try{
        if(argc<6)throw std::runtime_error("shoot ASSETS/ OUTPUT WIDTH HEIGHT PLAN [SCENE [both]]");
        int w=std::stoi(argv[3]),h=std::stoi(argv[4]);
        const bool companion=argc==8&&string(argv[7])=="both";
        if(companion && (w!=1920||h!=1080))throw std::runtime_error("Paired capture needs full HD");
        if(w<216||h<216||w>3840||h>3840)throw std::runtime_error("Invalid resolution");
        if(!SDL_Init(SDL_INIT_VIDEO))throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
#ifdef __APPLE__
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,1);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS,SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#else
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
#endif
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
        auto wdw=SDL_CreateWindow("Live Fire",w,companion?w:h,SDL_WINDOW_OPENGL|SDL_WINDOW_HIDDEN);
        if(!wdw)throw std::runtime_error(SDL_GetError());
        auto ctx=SDL_GL_CreateContext(wdw);
        if(!ctx)throw std::runtime_error(SDL_GetError());
        {
            auto r=std::make_unique<Renderer>();
            r->init(argv[1]);
            livefire::shoot(*r,argc,argv,w,h,argv[2]);
            if(companion){
                std::cout<<"Portrait negative"<<std::endl;
                livefire::shoot(*r,argc,argv,1440,1920,string(argv[2])+"-vertical");
            }
        }
        SDL_GL_DestroyContext(ctx);SDL_DestroyWindow(wdw);SDL_Quit();
    }catch(const std::exception &e){std::cerr<<e.what()<<"\n";return 2;}
    return 0;
}
