// Moving screen prints for the alternate edit. The full-colour lead-in,
// inked name and exit all sample successive frames of the same performance.
#include "poster.hpp"
#include "cover_timing.hpp"
#include <atomic>
#include <thread>
#include <mutex>
#include <memory>

namespace motion {
using namespace seven;
fs::path portraits="captures/local/throughborn/cameras/portrait";
fs::path inkExposure;
struct Framing { float x,y,scale,drift; };
Framing frame(int k){
    switch(k){
        case 2:return {1088,422,1.48f,.38f};
        case 1:return {862,476,1.87f,-.71f};
        case 3:return {949,516,1.43f,-.68f};
        case 4:return {970,524,1.66f,.64f};
        case 5:return {953,483,1.028f,-.26f};
        case 7:return {1009,383,1.36f,.84f};
        case 9:return {961,443,.90f,-.53f};
        default:throw std::runtime_error("Unknown title");
    }
}
float ramp(float u,float a,float b){return ease((u-a)/(b-a));}
float sq(float a){return a*a;}

// Separate the signature colour on each moving mesh. A luminance key
// alone would light every bone and buckle like an eye.
RGB separate(const Bill& d,RGB dye,RGB spot,RGB c,float dot,float grain){
    const float l=c.value();
    float value=l,glint=0;
    switch(d.id){
    case 3:
        value=12+.46f*l+.83f*std::max(0.f,l-124);
        glint=ramp(c.g-std::max(c.r,1.17f*c.b),16,59);break;
    case 2:
        value=.79f*l+3;
        glint=ramp(c.b-c.r,36,93)*ramp(c.g,110,161);
        spot={167,255,249};break;
    case 1:
        value=l*1.17f;
        glint=ramp(c.b-c.g,39,98)*ramp(c.b,180,239);break;
    case 4:
        value=1.58f*l-13;
        glint=ramp(c.g-.83f*c.r,43,100);break;
    case 7:
        value=1.66f*l+7;
        glint=ramp(c.r-c.g,59,131)*ramp(c.b,70,114);break;
    case 5:
        value=1.10f*l;
        glint=ramp(c.r-1.55f*c.g,19,95);break;
    case 9:
        glint=ramp(c.g-c.r,28,131)*ramp(c.b,100,204);break;
    }
    const float density=value+(dot-.5f)*26+grain*8;
    const RGB mid=mix(dye,RGB{101,52,239},.2f);
    RGB paint=mix(night,mid,.82f*ramp(density,d.shadow,d.mid));
    paint=mix(paint,paper,.99f*ramp(density,d.mid,d.high));
    return mix(paint,spot,glint);
}
struct Banner {
    vector<Lettering> rows;
    explicit Banner(int k){
        const auto d=design(k);
        // A single low line leaves the red shutters on all four wings
        // visible as they open. Each word still has its own entrance.
        auto bill=credit(k);
        if(k==5)bill.lines={{"TRANSFORMER",-346,156,946,156,12,1},
                            {"MOTH",528,156,609,201,10,0}};
        for(const auto &line:bill.lines)
            rows.emplace_back(Credit{k,{line}},d.letterX,d.letterY,d.angle);
    }
};

// The silhouette is a second draw of the actual mesh through the same lens.
// No title covers a gameplay impact. The colours separate at the print edge.
Image expose(int k,int f,const Banner &type) {
    const auto d=design(k);
    const auto a=frame(k);
    const string name=std::to_string(k)+"-"+std::to_string(f+100);
    Image plate(portraits/(name+".png")),mask(portraits/(name+"-matte.png")),out;
    // Only the printed halftone uses the brighter exposure. Both takes
    // share the same lens, tick and animation. A torch on its own clips
    // the Bell's face and leaves the outer feathers of the Moth black.
    std::unique_ptr<Image> daylight;
    if(!inkExposure.empty() && f>=6 && f<=46)
        daylight=std::make_unique<Image>(inkExposure/(name+".png"));
    const Image &separation=daylight?*daylight:plate;
    const float ratioInk=separation.width/float(plate.width);
    RGB dye=rgb(d.colour),spot=rgb(d.spot);
    const bool wings=k==5;
    const float side=(d.x<900?-1.f:1.f);
    if(plate.width!=mask.width || plate.height!=mask.height || plate.width*9!=plate.height*16)
        throw std::runtime_error("Camera and matte do not match for "+name);
    const float ratio=plate.width/float(w);
    // Move the subject to its side of the bill without reflecting it.
    // Match the live picture on the way in and accelerate out of the ink.
    const float time=f/47.f,t=(f-covers::hero)/47.f;
    const float settle=ramp(f,5,18),whip=ramp(f,38,48),pose=settle*(1-whip);
    const float cx=960+(d.x-960)*pose+a.drift*t*126;
    const float cy=540+(d.y-540-(wings?38:0))*pose-t*46;
    const float sx=960+(a.x-960)*pose,sy=540+(a.y-540)*pose;
    const float scale=a.scale*pose*(1+.069f*t)+1.20f*(1-settle)+1.69f*whip;
    const float twist=.042f*a.drift*t+whip*.034f;
    const float highlight=1-ramp(std::abs(f-13.f),0,6);
    const float radius=310+(wings?319:196)*settle+47*time;
    const float lift=.06f*std::sin(3.1415926f*time);
    for (int y=0;y<h;y++){
        const float slip=highlight*(noise(.14f*f,float(y/12)*.72f)-.5f)*18;
        for(int x=0;x<w;x++){
            float dx=x-cx,dy=y-cy;
            float u=(sx+(dx+twist*dy+slip)/scale)*ratio,v=(sy+(dy-twist*dx)/scale)*ratio;
            const RGB live=plate.sample(u,v);
            float flaw=tooth(x,y), grain=speckle(x+k*153,y);
            float edge=side*dx+dy*.33f;
            float ink=ramp(f+edge*.0032f+grain*1.14f,8,14)*(1-ramp(f+edge*.0016f,41,47));
            float l=live.value(),paperDot=screen(x,y);
            RGB colour=live*1.126f-mono(l*.077f)+RGB{-4,-4,0};
            if(ink>0){
                float r=std::sqrt(dx*dx+dy*dy);
                float disc=sat((radius-r)*.62f);
                float line=sat(3.8f-std::abs(r-radius-13.f));
                float shade=.21f+.73f*ease((dy+464.f)/958.f);
                float stripe=sat(float((y+f/3)%37)-20*shade);
                // Let the location continue behind the type even when
                // there is no room left on the source side of the matte.
                RGB city=plate.sample((960+(x-960)*.59f)*ratio,(540+(y-540)*.67f)*ratio);
                float show=sat((city.value()-48)*.003f);
                RGB baseColour=night+dye*(.036f+show*.43f+(wings?.11f:.47f)*ease(.49f+edge/970.f));
                RGB sun=mix(dye,RGB{154,31,222},shade*.66f);
                RGB stock=mix(baseColour,sun,disc*(.54f+.419f*stripe));
                RGB rim=k==1 || k==2 || wings?RGB{255,23,120}:RGB{37,254,198};
                stock=stock+rim*(line*.62f+.11f*std::exp(-.02f*std::abs(r-radius)));
                RGB key=daylight?separation.sample(u*ratioInk,v*ratioInk):live;
                RGB paint=separate(d,dye,spot,key,paperDot,flaw);
                float px=ratio/scale;
                stock=mix(stock,RGB{255,16,98},.87f*mask.alpha(int(u+side*px*(24+29*highlight)),int(v+6*px)));
                stock=mix(stock,night,.89f*mask.alpha(int(u-side*17*px),int(v-9*px)));
                stock=mix(stock,RGB{44,255,221},.94f*mask.alpha(int(u-side*8*px),int(v-4*px)));
                stock=mix(stock,paint,mask.sample(u,v).r/255.f);
                colour=mix(colour,stock+mono((grain-.5f)*21+flaw*9),ink);
            }
            // Each line moves as a whole, including the slant and keylines.
            for(size_t i=0;i<type.rows.size();i++){
                const float row=i/float(type.rows.size()-1);
                float inc=ramp(f-row*2,9,15),leave=ramp(f-row*1.52f,39,44);
                if(inc<=0 || leave>=1)continue;
                const float tx=(1-inc)*(.57f*w+(1-row)*111)+leave*950;
                const float magnify=.953f+.072f*time+.116f*(1-inc)+.34f*leave;
                float lx=d.letterX+(x-d.letterX+side*tx+slip+side*(time-.5f)*49)/magnify;
                float ly=d.letterY+(y-d.letterY-.074f*side*tx+14*(time-.5f))/magnify;
                if(lx>-11 && lx<w+11 && ly>-18 && ly<h+18)
                    colour=nameplate(type.rows[i],int(lx+.5f),int(ly+.5f),colour,grain,k);
            }
            float vignette=.104f*sq((x-960)*.001f)+.079f*sq((y-540)*.0018f);
            out.set(x,y,colour*(1-vignette+lift*ink)+mono(4*flaw));
        }
    }
    return out;
}
// The camera cranes above Meridian under the eclipse. Keep the skyline
// moving even after the original Channel Seven lettering comes to rest.
Image endTitle(int f,int id) {
    const Image city(portraits/("8-"+std::to_string(1000+f)+".png"));
    const float ratio=city.width/float(w);
    static const film::Type mark;
    static const Lettering sub(0),cta(Credit{0,{{"PLAY THE DEMO",0,222,693,49,37,2}}},960,540,0);
    static const Lettering nightRun(Credit{0,{{"BLACKOUT",0,222,633,59,42,2}}},960,540,0);
    const auto &line=id==6?nightRun:id==8?cta:sub;
    const float u=f/79.f,open=1-ramp(f,0,9),hit=1-ramp(f,0,5);
    const float size=.986f+.047f*u+.168f*open;
    const float settle=1-ramp(f,3,13);
    const float pull=.952f+.029f*u-.111f*open;
    Image out;
    for(int y=0;y<h;y++){
        const float shift=hit*(noise(float(y/13),f*.832f)-.51f)*94;
        for(int x=0;x<w;x++){
            float dx=x-960.f,dy=y-555.f;
            float flaw=tooth(x+f*4663,y+17),grain=speckle(x,y);
            RGB src=city.sample((dx*pull+960)*ratio,(dy*pull+549)*ratio);
            RGB skyline{(src.r-32)*1.16f,(src.g-30)*1.05f,(src.b-18)*1.35f};
            if(id==6)skyline=RGB{.55f*skyline.r,.78f*skyline.g,.84f*skyline.b};
            float density=1-ramp(y,242,633);
            RGB col=mix(night,RGB{23,13,52},sat(1-sq(dx*.00091f)-sq(dy*.0016f)));
            col=col+skyline*((.19f+.79f*density)*(1-.37f*sq(dx*.001f)));
            int xx=std::round(960+(dx+shift)/size),yy=std::round(624+dy/size);
            col=mix(col,{251,12,79},mark(xx-8-int(55*hit),yy-12));
            col=mix(col,{30,242,210},mark(xx+8+int(36*hit),yy+3));
            col=mix(col,night,mark(xx-2,yy-5));
            RGB paper=mix({255,253,241},{255,210,234},ramp(y,418,701));
            float wear=1-.57f*ease((.119f-noise(x*.18f,y*.134f)-.13f*flaw-.76f*(grain-.5f))*5);
            col=mix(col,paper+mono(22*(grain-.5f)+9*flaw),mark(xx,yy)*wear);
            RGB letter=nameplate(line,x,y-int(54*settle),col,grain,0);
            out.set(x,y,mix(col,letter,1-settle)+mono(9*(grain-.5f)+flaw*4));
        }
    }
    return out;
}
} // namespace motion

int main(int argc,char **argv) try {
    using namespace motion;
    if(argc<3)throw std::runtime_error("Usage: motion-titles directory rolls [keys|full] [portraits] [ink-exposure]");
    fs::path output=argv[1];
    if(argc>4)portraits=argv[4];
    if(argc>5)inkExposure=argv[5];
    fs::create_directories(output);
    const bool proof=argc>3 && string(argv[3])=="keys";
    struct Exposure {int id,n;};
    vector<Exposure> queue;
    std::array<std::unique_ptr<Banner>,10> type;
    for(char k:string(argv[2])){
        if(k<'0'||k>'9')throw std::runtime_error("Expected a numeric roll");
        int id=k-'0';
        bool end=id==0 || id==8 || id==6;
        if(!end){
            frame(id);
            type[id]=std::make_unique<Banner>(id);
        }
        for(int f=0;f<(end?80:covers::frames);++f){
            if(!proof || (end?(f==0 || f==24 || f==48 || f==79):covers::proof(f)))
                queue.push_back({id,f});
        }
    }
    std::atomic<unsigned> next{0};
    std::mutex gate;
    std::exception_ptr error;
    auto develop=[&]{
        try{
            for(unsigned i=next++;i<queue.size();i=next++){
                auto [id,n]=queue[i];
                Image im=type[id]?expose(id,n,*type[id]):endTitle(n,id);
                im.save(output/(std::to_string(id)+"-"+number(n)+".png"));
                if(n==47)std::cout<<"Title "<<id<<std::endl;
            }
        }catch(...){
            std::lock_guard<std::mutex> lock(gate);
            error=std::current_exception();
            next=queue.size();
        }
    };
    std::thread a(develop),b(develop),c(develop);
    develop();
    a.join();b.join();c.join();
    if(error)std::rethrow_exception(error);
    return 0;
}catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
