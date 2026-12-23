// Finish the actual game exposures. The creature and its ink pass were
// drawn through the same lens. No cutout is translated between frames.
#include "cut.hpp"
#include "image.hpp"
#include "display.hpp"
#include <atomic>
#include <cairo-ft.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <memory>
#include <mutex>
#include <thread>

namespace warnings {
using namespace seven;
const fs::path base="captures/local/throughborn";
constexpr int black=0x0c091d, white=0xfff5e1, cyan=0x4bffec, red=0xff265f;
constexpr float pi=3.14159265f;
inline float ramp(float x,float a,float b){return ease((x-a)/(b-a));}
inline float pop(float t){float u=1-sat(t);return 1-u*u*u*u;}
inline float ripple(float x){float d=x-std::round(x);return d*d;}
float dots(float x,float y,float pitch,float radius){
    return sat((radius*radius-ripple((.866f*x-.5f*y)/pitch)-ripple((.5f*x+.866f*y)/pitch))*pitch+.5f);
}
struct Mono {
    struct Data {
        FT_Library lib{};
        FT_Face face{};
        ~Data(){if(face)FT_Done_Face(face);if(lib)FT_Done_FreeType(lib);}
    };
    cairo_font_face_t *font;
    Mono(){
        static cairo_user_data_key_t key;
        auto data=std::make_unique<Data>();
        if(FT_Init_FreeType(&data->lib) || FT_New_Face(data->lib,"assets/fonts/OverpassMono-Bold.ttf",0,&data->face))
            throw std::runtime_error("Cannot load Overpass Mono");
        font=cairo_ft_font_face_create_for_ft_face(data->face,FT_LOAD_NO_HINTING|FT_LOAD_NO_BITMAP);
        if(cairo_font_face_status(font) || cairo_font_face_set_user_data(font,&key,data.get(),[](void *p){delete static_cast<Data*>(p);})){
            cairo_font_face_destroy(font);throw std::runtime_error("Cannot attach type");
        }
        data.release();
    }
    ~Mono(){cairo_font_face_destroy(font);}
};
struct Ink {
    int w,h;
    cairo_surface_t *s;
    cairo_t *p;
    Ink(int w,int h):w(w),h(h){
        s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,w,h);
        p=cairo_create(s);
        cairo_set_line_join(p,CAIRO_LINE_JOIN_ROUND);
        cairo_set_fill_rule(p,CAIRO_FILL_RULE_EVEN_ODD);
    }
    ~Ink(){cairo_destroy(p);cairo_surface_destroy(s);}
    void color(int c,float alpha=1){
        auto v=rgb(c);cairo_set_source_rgba(p,v.r/255,v.g/255,v.b/255,alpha);
    }
    void fill(int c,float alpha=1){
        color(c,alpha);cairo_fill(p);
    }
    void mark(float x,float y,float size,int c){
        cairo_save(p);cairo_translate(p,x,y);cairo_scale(p,size/56,size/56);
        outline(p,"M0 49L13 7L24 3L17 27L25 27L33 3L43 3L36 24L43 24L48 7L56 5L43 47L31 53L37 33L30 33L24 53L13 53L20 35L13 35L9 48Z");
        fill(c);cairo_restore(p);
    }
    void label(const string &text,float x,float y,float size,int c,float track=0){
        thread_local Mono type;
        cairo_set_font_face(p,type.font);
        cairo_set_font_size(p,size);
        color(c);
        for(char ch:text){
            char glyph[]{ch,0};
            cairo_move_to(p,x,y+size*.36f);
            cairo_show_text(p,glyph);
            x+=size*.6f+track;
        }
    }
    void bar(float x,float y,float width,float height,int c){
        float a=height*.18f;
        cairo_move_to(p,x+a,y);cairo_rel_line_to(p,width,0);
        cairo_rel_line_to(p,-a,height);cairo_rel_line_to(p,-width,0);
        cairo_close_path(p);fill(c);
    }
    void lean(float x,float y,float angle,float skew=-.13f){
        cairo_save(p);cairo_translate(p,x,y);cairo_rotate(p,angle);
        cairo_matrix_t m{1,0,skew,1,0,0};
        cairo_transform(p,&m);
    }
    // A tight keyline and two misregistered inks, all in canvas pixels.
    void headline(const char *line,float x,float y,float width,float height,int c,int under,bool brush=false){
        auto trace=[&](float dx,float dy) {
            if(brush)sign(p,line,x+dx,y+dy,width,height);
            else word(p,line,x+dx,y+dy,width,height,5.1);
        };
        float q=clamp(height*.047f,3.f,12.f);
        trace(-q,1.46f*q);
        color(black);cairo_set_line_width(p,2.55f*q);cairo_stroke_preserve(p);fill(under);
        trace(0,0);
        color(black);cairo_set_line_width(p,.67f*q);cairo_stroke_preserve(p);fill(c);
    }
    void warning(const char *line,float x,float y,float width,float height,int c){
        bar(x+3,y+6,width,height,black);
        bar(x,y,width,height,c);
        word(p,line,x+width*.5f+height*.09f,y+height*.5f,width-height*.82f,height*.51f,9.4);
        fill(black);
    }
    void apply(Image &im) {
        if(cairo_status(p))throw std::runtime_error(cairo_status_to_string(cairo_status(p)));
        cairo_surface_flush(s);
        const auto *a=cairo_image_surface_get_data(s);
        int stride=cairo_image_surface_get_stride(s);
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            auto pix=reinterpret_cast<const uint32_t*>(a+stride*y)[x];
            if(!pix)continue;
            RGB color=rgb(pix&0xffffff);
            float alpha=(pix>>24)/255.f;
            // Keep texture locked to the plate to survive mobile compression.
            float wear=tooth(x,y)*8-grain(x/2+1841*(y/2))*3;
            if(grain(x+1009*(y/3))>.994f)wear-=79;
            im.set(x,y,color+mono(wear*alpha)+im.pixel(x,y)*(1-alpha));
        }
    }
};

RGB develop(RGB a,float gain) {
    const float l=a.value();
    return (a*1.19f-mono(l*.11f)+RGB{-4,-5,-5})*gain;
}
void portrait(Image &im,const Image &mask,const Chapter &c,int age,int count,bool tutorial) {
    int w=im.width,h=im.height;
    if(mask.width!=w || mask.height!=h)throw std::runtime_error("Silhouette size mismatch");
    bool tall=w<h;
    int id=c.who.id,accent=c.who.pigment;
    RGB ink=rgb(accent),paper=rgb(white),shadow=rgb(black);
    float t=age/float(count-1),snap=pop((age+1)/7.f);
    float r=(tall?555.f:429.f)*(1+.06f*t-.23f*(1-snap));
    float cx=tall?540:w*.69f,cy=tall?664:h*.48f;
    // A screen-printed eclipse. The dark limb passes behind the moving
    // subject. The scene stays visible in the shadow ink.
    for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
        float dx=x-cx,dy=y-cy;
        float d=std::sqrt(dx*dx+dy*dy);
        float cut=tall?ramp(y,822,1470):ramp(x+y*.17f,1168,740);
        float l=im.pixel(x,y).value(),a=sat(l/161);
        RGB v=shadow+ink*(.038f+a*a*.41f)+mono(a*8);
        float sun=sat((r-d)*.68f);
        float edge=d-r;
        if(edge<92) {
            float shade=sat(.4f+.5f*dy/r);
            float dot=dots(x,y,12.8f,.095f+.34f*shade+.08f*a);
            RGB day=ink*(1-shade*.33f-dot*.29f)+paper*(.19f*(1-shade));
            v=mix(v,day,sun);
            if(edge>1)v=mix(v,ink,.77f*sat(2.1f-std::abs(edge-12.f)));
            if(edge>17){
                float pulse=ripple(std::atan2(dy,dx)*23/pi+t*.71f);
                if(pulse<.087f)v=mix(v,ink,.53f*sat(1.83f-std::abs(edge-29.f)));
            }
        }
        float echo=mask.alpha(x+18,y-14);
        if(echo)v=mix(v,shadow,.92f);
        if(mask.alpha(x-6,y+5))v=mix(v,paper,.93f);
        if(mask.alpha(x+8,y-5))v=mix(v,shadow,.99f);
        if(mask.alpha(x,y)){
            auto f=develop(im.pixel(x,y),1.17f);
            float rim=sat(1.05f-l*.009f);
            v=f+ink*(rim*.057f)+mono(5.f);
            if(!mask.alpha(x+2,y) || !mask.alpha(x,y+2))v=mix(v,ink,.48f);
            v=mix(v,shadow,cut*(tall?.87f:.74f));
        }else{
            v=mix(v,shadow,cut*.84f);
            if(d>r) v=v+ink*(.14f*dots(x,y,14,.34f*a+.029f)*(1-cut*.58f));
        }
        im.set(x,y,v+mono(tooth(x,y)*7.1f));
    }
    Ink art(w,h);
    int total=count==36?4:7;
    float tagX=tall?78:109,tagY=tall?119:95;
    art.bar(tagX-21,tagY-14,tutorial?473:493,78,black);
    art.mark(tagX,tagY-1,54,accent);
    art.label(tutorial?"SURVIVAL GUIDE":"THROUGHBORN",tagX+76,tagY+24,32,white,2.45f);
    if(!tutorial){
        art.label("0"+std::to_string(c.index)+"/0"+std::to_string(total),tagX+345,tagY+24,32,accent,1.45f);
    }
    float cxType=tall?511:498,cyType=tall?1241:550;
    float slide=1-pop((age+1)/8.f);
    art.lean(cxType+slide*117-16*t,cyType-41*slide,-.061f);
    const char *top=tutorial?"LOSE":c.who.top;
    const char *bottom=tutorial?"THE MOTH":c.who.bottom;
    float upperWidth=tutorial?496:(id==1 || id==7 || id==9?353:id==5?794:599);
    float width=id==3?594:id==1 || id==7 || tutorial?823:id==9?750:709;
    float low=id==3?194:tall?226:221;
    if(id==3) {
        art.headline("LOST",-59,-242,466,125,accent,black,true);
        art.headline("PROPERTY",0,-97,790,141,white,0x973746);
    }else{
        art.headline(top,0,-135,upperWidth,id==5 && !tutorial?122:155,accent,black,true);
    }
    art.headline(bottom,-slide*151,low*.5f-(id==3?6:45),width,low,white,accent);
    cairo_restore(art.p);
    if(!tutorial) {
        float len=id==5?779:id==2?486:id==9 || id==7?551:620;
        float show=pop((age-1)/6.f);
        if(show>0) {
            art.lean(cxType-4,(tall?1518:831)+(id==3?18:0)+56*(1-show),-.047f,0);
            cairo_scale(art.p,1,show);
            art.warning(c.who.warning,-len*.5f,-42,len,84,accent);
            cairo_restore(art.p);
        }
    }
    art.apply(im);
}

void action(Image &im) {
    int w=im.width,h=im.height;
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        float dx=(x+.5f)/w-.5f,dy=(y+.5f)/h-.47f;
        im.set(x,y,develop(im.pixel(x,y),1.053f-.405f*(dx*dx+dy*dy))+RGB{2,1,5});
    }
}
void opener(Image &im,int f,int duration) {
    int w=im.width,h=im.height;
    bool tall=w<h;
    action(im);
    for(int y=int(h*.43f);y<h;++y){
        float a=ramp(y,.43f*h,h);
        for(int x=0;x<w;x++)im.set(x,y,mix(im.pixel(x,y),rgb(black),.88f*a));
    }
    Ink art(w,h);
    float push=1-pop((f+1)/6.f),u=f/float(duration);
    art.lean(w*.5f,h*(tall?.710f:.80f)+31*push,-.055f-.023f*u);
    float size=(tall?897:1522)*(1-.16f*push+.072f*u);
    art.headline("THE",-size*.34f,tall?-128:-130,tall?191:213,83,red,black,true);
    art.headline("THROUGHBORN",0,0,size,tall?142:176,white,red);
    cairo_restore(art.p);
    art.apply(im);
}
void tip(Image &im,int n) {
    action(im);
    int start=n<36?0:n<99?36:n<186?99:186;
    const char *phrase=n<36?"IT SEES YOU":n<99?"SPRINT UNDER THE NEXT STREETLIGHT":
                        n<186?"IT BREAKS OFF FOR FIVE SECONDS":"GET OUT OF SIGHT";
    float width=n<36?468:n<99?1268:n<186?1194:686;
    Ink art(im.width,im.height);
    // Mark the exact bulb as the host changes target. This motion follows
    // the second camera's pan in escape.inc, only in the tutorial.
    if(n>=56 && n<87){
        float dt=n-60;
        float pulse=ramp(n,56,61)*ramp(n,87,74);
        float burst=pop((n-56)/18.f);
        float sx=1560-14.85f*dt+.078f*dt*dt,sy=266+1.19f*dt-.007f*dt*dt;
        for(int i=-2;i<=1;i++){
            cairo_save(art.p);cairo_translate(art.p,sx,sy);
            cairo_rotate(art.p,.79f*i-.19f);
            float reach=58+burst*23;
            cairo_move_to(art.p,0,-reach);
            cairo_line_to(art.p,-12,-reach-54*pulse);
            cairo_line_to(art.p,9,-reach-68*pulse);
            cairo_close_path(art.p);
            art.color(black,pulse);cairo_set_line_width(art.p,8);cairo_stroke_preserve(art.p);
            art.fill(cyan,pulse);
            cairo_restore(art.p);
        }
    }
    float u=pop((n-start+1)/5.f);
    float x=im.width*.5f;
    art.lean(x,921+(1-u)*58,-.018f,0);
    art.warning(phrase,-width*.5f,-53,width,106,n<36?red:cyan);
    cairo_restore(art.p);
    art.apply(im);
}

fs::path source(const string &roll,int id,int n,bool matte=false) {
    return base/roll/(std::to_string(id)+"-"+std::to_string(n+100)+(matte?"-matte":"")+".png");
}
// Seven separate exposures on the end spread. Keep their faces above
// the title in both orientations. A short vertical cut uses two rows.
struct Spread {
    std::once_flag once;
    std::vector<Image> plates;
    void load(){
        for(const auto &s:cast) {
            Image plate(source("wide",s.id,24)),mask(source("wide",s.id,24,true));
            RGB ink=rgb(s.pigment);
            for(int y=0;y<plate.height;y++)for(int x=0;x<plate.width;x++) {
                RGB color=plate.pixel(x,y);
                if(mask.alpha(x,y))color=develop(color,1.32f)+ink*.047f;
                else if(mask.alpha(x-6,y-6))color=rgb(black);
                else {
                    float dot=dots(x,y,13,.38f);
                    color=ink*(.86f-.29f*dot+.28f*sat(color.value()*.007f));
                }
                plate.set(x,y,color);
            }
            plates.push_back(std::move(plate));
        }
    }
    Image title(bool tall,int f,int length){
        std::call_once(once,[this]{load();});
        Image page;
        if(tall)std::swap(page.width,page.height);
        int w=page.width,h=page.height;
        float u=f/float(length-1);
        constexpr float face[][3]={{.613f,.392f,.86f},{.594f,.393f,.99f},{.616f,.437f,.97f},
            {.704f,.503f,.95f},{.758f,.396f,.94f},{.626f,.289f,1.13f},{.68f,.290f,1.08f}};
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            float level=y+.056f*(x-w/2);
            bool low=tall && level>496;
            float target=tall?(low?745:248):321;
            float pitch=w/(tall?(low?3.f:4.f):7.f);
            float strip=(x+.132f*(y-target))/pitch;
            int band=clamp(int(std::floor(strip)),0,tall?(low?2:3):6);
            int i=band+(low?4:0);
            float dx=x-(band+.5f)*pitch;
            float enter=1-pop((f+1-i*.58f)/8.f);
            float zoom=face[i][2]*(tall?1.14f:1.f)*(.95f+u*.062f);
            float sx=face[i][0]*1920+dx/zoom;
            float sy=face[i][1]*1080+(y-target+(i%2?1:-1)*enter*133)/zoom;
            float fade=ramp(level,tall?855:422,tall?1212:819);
            RGB v=rgb(black);
            if(fade<1 && (band==0 || (strip-band)*pitch>7) && (!tall || std::abs(level-496)>5)) {
                RGB source=sy<0?rgb(cast[i].pigment)*(.86f-.29f*dots(sx,sy,13,.38f)):
                    plates[i].sample(sx,sy);
                v=mix(source,v,fade);
            }
            page.set(x,y,v+mono(tooth(x,y)*6.2f));
        }
        Ink art(w,h);
        float popIn=1-pop((f+1)/8.f);
        art.lean(w*.5f+9,tall?1232:706,-.052f);
        cairo_scale(art.p,1+.085f*popIn+.022f*u,1+.085f*popIn+.022f*u);
        if(tall) {
            art.headline("DEAD",-33,-161,702,266,white,red);
            art.headline("CURRENT",8,117,882,229,white,red);
            art.warning("PLAY THE DEMO",-294,317,588,93,cyan);
        }else{
            art.headline("DEAD CURRENT",0,0,1539,213,white,red);
            art.warning("PLAY THE DEMO",-286,193,572,87,cyan);
        }
        cairo_restore(art.p);
        art.apply(page);
        return page;
    }
};

#include "cast-print.inc"
struct Edit {
    string name,roll;
    Cut cut;
    bool tall,tutorial;
    Spread spread;
    CastFilm castFilm;
    fs::path prints;
    Edit(string s):name(s),roll(s=="tall" || s=="vertical"?"tall":"wide"),
        cut(s=="vertical" || s=="short"),tall(roll=="tall"),tutorial(s=="escape"),
        prints(base/"prints"/name) {
        if(s!="tall" && s!="wide" && s!="square" && !tutorial && !cut.shortFilm)throw std::runtime_error("Unknown cut "+s);
        fs::create_directories(prints);
    }
    int length()const{return name=="square"?600:tutorial?360:cut.frames;}
    Image frame(int f) {
        if(f<0 || f>=length())throw std::runtime_error("Frame outside edit");
        if(name=="square")return castFilm.frame(f);
        int title=tutorial?312:cut.title;
        if(f>=title)return spread.title(tall,f-title,length()-title);
        if(tutorial) {
            if(f<48){
                Image im(source("wide",5,f));
                portrait(im,Image(source("wide",5,f,true)),{cast[5],1,0,48,0,0},f,48,true);
                return im;
            }
            Image im(base/"escape"/("run-"+std::to_string(160+f-48)+".png"));
            tip(im,f-48);
            return im;
        }
        if(f<cut.intro) {
            const int order[]={2,7,9};
            Image im(source(roll,order[f/12],48+f%12));
            opener(im,f,cut.intro);
            return im;
        }
        for(auto &c:cut.chapters)if(f<c.end) {
            Image im(source(roll,c.who.id,c.roll(f)));
            if(f<c.action)portrait(im,Image(source(roll,c.who.id,c.roll(f),true)),c,f-c.start,c.action-c.start,false);
            else action(im);
            return im;
        }
        throw std::runtime_error("Missing cut");
    }
    void write(const vector<int> &jobs){
        std::atomic<size_t> next{0};
        std::atomic<bool> stop{false};
        std::exception_ptr failure;
        std::mutex lock;
        auto worker=[&]{
            try{
                while(!stop) {
                    size_t n=next++;
                    if(n>=jobs.size())return;
                    int f=jobs[n];
                    Image im=frame(f);
                    if(im.width!=(tall || name=="square"?1080:1920) || im.height!=(tall?1920:1080))
                        throw std::runtime_error("Invalid resolution");
                    im.save(prints/(number(f)+".png"));
                    if(n%60==0)std::cout<<name<<" frame "<<number(f)<<std::endl;
                }
            }catch(...){
                std::lock_guard<std::mutex> guard(lock);
                stop=true;failure=std::current_exception();
            }
        };
        std::thread a(worker),b(worker),c(worker);
        worker();a.join();b.join();c.join();
        if(failure)std::rethrow_exception(failure);
    }
};
} // namespace warnings

int main(int argc,char **argv)try{
    using namespace warnings;
    fs::create_directories(base);
    if(argc==2 && string(argv[1])=="cues"){
        for(bool shortFilm:{false,true}){
            std::ofstream out(base/(shortFilm?"short.cues":"long.cues"));
            out.exceptions(std::ios::failbit|std::ios::badbit);
            Cut(shortFilm).cues(out);
        }
        std::ofstream out(base/"square.cues");
        out.exceptions(std::ios::failbit|std::ios::badbit);
        for(auto shot:lineup)out<<shot.slot<<' '<<shot.name<<'\n';
        return 0;
    }
    if(argc<2)throw std::runtime_error("print [cues | wide | vertical | escape | square | short | tall] [frame ...]");
    Edit edit(argv[1]);
    vector<int> sequence;
    for(int i=2;i<argc;i++)sequence.push_back(std::stoi(argv[i]));
    if(sequence.empty())for(int f=0;f<edit.length();++f)sequence.push_back(f);
    edit.write(sequence);
    return 0;
}catch(const std::exception &e){
    std::cerr<<e.what()<<'\n';return 1;
}
