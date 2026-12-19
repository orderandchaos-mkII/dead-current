#pragma once
#include "../seven/image.hpp"
#include "../seven/display.hpp"
#include <cairo-ft.h>
#include <fstream>
#include <sstream>
#include <memory>
#include <mutex>
#include <deque>
#include <future>
#include <cstring>
namespace crossfire {
using namespace seven;
const auto dir=library/"crossfire";
const auto rushes=dir/"negative";
struct Cut {
    int start,in,span=0;
    string name,kind;
};
vector<Cut> edit;
void read(){
    std::ifstream f("tools/reel/crossfire/cut.tsv");
    string line;
    while(std::getline(f,line)){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream s(line);Cut c{};
        if(!(s>>c.start>>c.name>>c.in>>c.kind))throw std::runtime_error("Bad edit "+line);
        if(!edit.empty())edit.back().span=c.start-edit.back().start;
        edit.push_back(c);
    }
    if(edit.empty()||edit.back().start!=2688)throw std::runtime_error("Incomplete edit");
}
const Cut& at(int i){
    for(auto &q:edit)if(i>=q.start && i<q.start+q.span)return q;
    throw std::runtime_error("Bad frame "+std::to_string(i));
}
inline float anim(float n,float a,float b){return ease((n-a)/(b-a));}
constexpr int carbon=0x09081a,night=0x12132d,milk=0xfff4d7,hot=0xff1e62,mint=0x73ffda,lime=0xd5ff38;
string logoPath(){
    std::ifstream f("docs/media/wordmark.svg");
    string xml{std::istreambuf_iterator<char>(f),{}};
    auto start=xml.find(" d=\"")+4;
    return xml.substr(start,xml.find('"',start)-start);
}
struct Canvas {
    vector<uint32_t> data;
    cairo_surface_t *sheet;
    cairo_t *p;
    Canvas():data(w*h){
        sheet=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(data.data()),CAIRO_FORMAT_ARGB32,w,h,4*w);
        p=cairo_create(sheet);
        cairo_set_fill_rule(p,CAIRO_FILL_RULE_EVEN_ODD);
        cairo_set_line_join(p,CAIRO_LINE_JOIN_ROUND);
    }
    ~Canvas(){cairo_destroy(p);cairo_surface_destroy(sheet);}
    void tint(int c,double alpha=1){
        cairo_set_source_rgba(p,(c>>16)/255.,((c>>8)&255)/255.,(c&255)/255.,alpha);
    }
    void box(double x,double y,double ww,double hh,int c,double a=1){
        tint(c,a);cairo_rectangle(p,x,y,ww,hh);cairo_fill(p);
    }
    void mark(double x,double y,double size,int c,double alpha=1){
        cairo_save(p);cairo_translate(p,x,y);cairo_scale(p,size/56,size/56);
        outline(p,"M0 49L13 7L24 3L17 27L25 27L33 3L43 3L36 24L43 24L48 7L56 5L43 47L31 53L37 33L30 33L24 53L13 53L20 35L13 35L9 48Z");
        tint(c,alpha);cairo_fill(p);cairo_restore(p);
    }
    void shape(const string &s,float x,float y,float width,float height,float tracking,float lean) {
        cairo_save(p);
        cairo_translate(p,x,y);
        cairo_matrix_t m;cairo_matrix_init(&m,1,0,-lean,1,0,0);cairo_transform(p,&m);
        if(s=="@"){
            static const auto path=logoPath();
            cairo_scale(p,width/887.,height/106.);
            cairo_translate(p,-443.5,-53);
            outline(p,path.c_str());
        } else word(p,s,0,0,width,height,tracking);
        cairo_restore(p);
    }
    void type(const string &s,float x,float y,float width,float height,int c,double alpha=1,float tracking=9,float lean=.12){
        shape(s,x,y,width,height,tracking,lean);
        tint(c,alpha);cairo_fill(p);
    }
    void headline(const string &s,float x,float y,float width,float height,int accent,int face=milk,float gap=7){
        const float shear=s=="@"?.043f:.145f;
        const float reach=std::max(2.f,height*.074f);
        for(int i=3;i>=0;--i){
            shape(s,x-i*reach*.48f,y+i*reach*.64f,width,height,gap,shear);
            tint(carbon);
            cairo_set_line_width(p,std::max(1.85f,height*.052f));
            cairo_stroke_preserve(p);cairo_fill(p);
        }
        shape(s,x-reach*.89f,y+reach*1.32f,width,height,gap,shear);
        tint(accent);cairo_fill(p);
        shape(s,x+reach*.35f,y-reach*.29f,width,height,gap,shear);
        tint(0x55efeb);cairo_fill(p);
        shape(s,x,y,width,height,gap,shear);
        tint(carbon);cairo_set_line_width(p,std::max(1.75f,height*.042f));cairo_stroke_preserve(p);
        auto brush=cairo_pattern_create_linear(0,y-height*.5,0,y+height*.51);
        auto stop=[&](double pct,int c){cairo_pattern_add_color_stop_rgb(brush,pct,(c>>16)/255.,((c>>8)&255)/255.,(c&255)/255.);};
        stop(0,0xffffff);stop(.41,face);stop(.585,0xf8f3e6);
        stop(.59,0xc4bfe0);stop(.65,0xeae7ff);stop(.94,face);stop(1,0xb7b8dd);
        cairo_set_source(p,brush);cairo_fill(p);cairo_pattern_destroy(brush);
    }
    void monoText(const string &s,float x,float y,float size,int c,float extra=0){
        // URL and small type use the same face shipped in the game.
        // Cairo caches the scaled font. Keep its FreeType face alive until
        // the last cached font is released, including at process shutdown.
        static std::mutex fontLock;
        std::lock_guard<std::mutex> guard(fontLock);
        struct Font {
            FT_Library ft=nullptr;
            FT_Face face=nullptr;
            ~Font(){if(face) FT_Done_Face(face); if(ft) FT_Done_FreeType(ft);}
        };
        static auto native=[]{
            static cairo_user_data_key_t key;
            auto font=std::make_unique<Font>();
            if(FT_Init_FreeType(&font->ft)||FT_New_Face(font->ft,"assets/fonts/OverpassMono-Bold.ttf",0,&font->face))
                throw std::runtime_error("Missing type");
            auto native=cairo_ft_font_face_create_for_ft_face(font->face,0);
            if(cairo_font_face_set_user_data(native,&key,font.get(),[](void *v){delete static_cast<Font*>(v);}))
                throw std::runtime_error("Cannot cache font");
            font.release();
            return std::shared_ptr<cairo_font_face_t>(native,cairo_font_face_destroy);
        }();
        cairo_save(p);
        cairo_set_font_face(p,native.get());cairo_set_font_size(p,size);tint(c);
        cairo_text_extents_t box{};
        cairo_text_extents(p,s.c_str(),&box);
        float left=x-(box.x_advance+extra*(s.size()-1))*.5f;
        for(char v:s){
            char letter[2]={v,0};
            cairo_move_to(p,left,y);cairo_show_text(p,letter);cairo_text_extents(p,letter,&box);
            left+=box.x_advance+extra;
        }
        cairo_restore(p);
    }
    void stripes(int x,int y,int length,int high,int c){
        cairo_save(p);
        cairo_matrix_t m;cairo_matrix_init(&m,1,0,-.31,1,x,y);cairo_transform(p,&m);
        for(int k=0;k<length;++k)box(k*high*.5,0,high*.28,high,c);
        cairo_restore(p);
    }
    void apply(Image &base) {
        cairo_surface_flush(sheet);
        for(int at=0;at<w*h;at++)if(uint32_t v=data[at]){
            auto *d=&base.data[at*3];
            const unsigned r=255-(v>>24);
            d[0]=((v>>16)&255)+d[0]*r/255;
            d[1]=((v>>8)&255)+d[1]*r/255;
            d[2]=(v&255)+d[2]*r/255;
        }
    }
};

inline void casts(Image &im,int i,const Cut &cut){
    static const Image lamp("art/headshots/lamplighter.png"),ox("art/headshots/kiln.png");
    bool human=cut.name=="lamp";
    auto &source=human?lamp:ox;
    const int colour=human?hot:0xff5122;
    const int foil=human?mint:lime;
    float t=i/float(cut.span-1),slip=1-anim(i,-1,6);
    // Two different diagonal crops make eye contact from opposite sides.
    float mag=(human?1.032f:1.068f)*(1-.043f*t),edge=human?890.f:911.f;
    for(int y=0;y<h;++y){
        float tear=(i==1 || i==6 || i==cut.span-2)?(grain((y/48)+53*i)-.5f)*71:0;
        for(int x=0;x<w;x++){
            int r=human?x:w-1-x;
            float p=tooth(x,y),dx=(r-480)*.001f,dy=(y-530)*.0012f;
            float field=std::max(0.f,1-dx*dx-dy*dy);
            float bar=r+(y-h*.5f)*.31f-edge+tear-430*slip+2.2f*p;
            RGB c;
            if(bar>0) {
                float a=(x-(human?1424.f:493.f))*mag+source.width*.5f;
                float b=(y-537.f)*mag+source.height*.47f;
                RGB art=source.sample(a,b);
                float l=art.value();
                RGB black=rgb(0x090714);
                c=art*1.14f+RGB{4,0,1};
                c=mix(black,c,sat((l-3)/68.f));
                float gleam=std::exp(-.5f*std::pow((r+.36f*y-820-1460*t)/100,2.f));
                c=c+rgb(human?hot:0xff792f)*(gleam*.17f*sat(l/57.f));
                if(bar<19)c=rgb(foil);
                if(bar>23 && bar<36)c=rgb(carbon);
                if(bar>40 && bar<49)c=rgb(colour);
            }else{
                float v=(1-std::min(1.f,std::abs(bar+45)/850.f))*.64f;
                float ray=grain((y+int(.00038f*(r-591)*(y-h*.5f)))/5);
                float dots=.5f+.5f*std::sin(.415f*(x+y))*std::sin(.415f*(x-y));
                c=mix(rgb(carbon),rgb(human?0x671b4f:0x843225),field*.35f+v*v*.32f);
                c=c+rgb(colour)*(v*v*(.4f*ray+.27f)+.14f*field*sat(4*(dots-.72f)));
                if(bar>-17)c=rgb(carbon);
                if(bar>-36 && bar<-21)c=rgb(colour);
            }
            im.set(x,y,c+mono(8*p));
        }
    }
    Canvas art;
    float centre=human?572:1341;
    float dir=human?1:-1;
    int left=human?116:1062;
    art.mark(centre-463,51,941,colour,.093);
    for(int j=0;j<26;j++){
        auto y=60+int(grain(j*43+11)*961);
        auto m=std::fmod(grain(j*911)*2000+t*1600,1530.f);
        art.box(human?m-410:w-m,y,220+grain(j*137+19)*366,1+(j%3),colour,.16+grain(j+19)*.37);
    }
    const float lock=anim(i,0,5);
    float carry=dir*(1-lock)*-669;
    const string label=human?"RAIDER":"THROUGHBORN";
    int len=human?185:357;
    art.mark(left+21+carry,325,56,colour);
    art.type(label,left+107+len*.5+carry,353,len,31,foil,1,22);
    art.box(left+124+len+carry,350,(human?785:580)-len,2,colour,.82);
    art.headline(human?"LAMPLIGHTER":"KILN OX",centre+carry,535,human?978:954,human?191:223,colour);
    art.stripes(left+carry+(human?0:55),709,6,31,foil);
    art.box(left+106+carry+(human?0:55),720,human?798:541,5,colour);
    art.apply(im);
}

// Leaders are keyed to the five sockets on the rotating Pages model.
// Each pin ends just off the moving part, keeping the silhouette legible.
inline void workbench(Image &im,int i) {
    if(i<7 || i>54)return;
    struct Joint {float x,y;};
    struct Keys {int index;Joint part[5];};
    static constexpr Keys keys[]={
        { 7,{{1168,242},{1202,436},{1233,834},{656,416},{740,709}}},
        {12,{{1146,244},{1197,404},{1206,825},{696,384},{757,717}}},
        {18,{{1095,254},{1195,369},{1158,822},{739,362},{754,731}}},
        {23,{{1076,257},{1193,363},{1146,827},{749,357},{744,735}}},
        {28,{{1065,257},{1198,362},{1129,824},{765,355},{741,737}}},
        {33,{{1068,254},{1208,368},{1110,825},{785,343},{738,734}}},
        {38,{{1077,254},{1216,371},{1098,829},{805,345},{742,729}}},
        {43,{{1098,247},{1224,384},{1093,845},{833,352},{744,719}}},
        {48,{{1116,238},{1239,406},{1126,839},{864,369},{735,716}}},
        {54,{{1167,236},{1245,438},{1158,831},{887,419},{722,689}}}
    };
    int z=0;while(keys[z+1].index<i)++z;
    auto &a=keys[z],&b=keys[z+1];
    float blend=float(i-a.index)/(b.index-a.index);
    Canvas art;
    auto label=[&](int part,int delay,const char *text,int x,int y,int width,int sign){
        float show=anim(i,6+delay,12+delay)*anim(i,54-delay,49-delay);
        if(show<=.005f)return;
        float tx=a.part[part].x+blend*(b.part[part].x-a.part[part].x);
        float ty=a.part[part].y+blend*(b.part[part].y-a.part[part].y);
        float into=x-sign*width*.5f;
        float elbow=tx+sign*std::max(48.f,std::abs(ty-y));
        cairo_move_to(art.p,tx,ty);
        cairo_line_to(art.p,elbow,y);
        cairo_line_to(art.p,into-25*sign,y);
        art.tint(mint,show*.93);
        cairo_set_line_width(art.p,3);cairo_stroke(art.p);
        art.box(tx-7,ty-7,14,14,hot,show);
        art.type(text,x+sign*62*(1-show),y,width,47,milk,show,13);
    };
    label(0,1,"PRISM",1506,244,237,1);
    label(1,5,"CASCADE",1551,467,323,1);
    label(2,0,"SPINE",1496,780,217,1);
    label(3,3,"LASER",431,294,230,-1);
    label(4,1,"RAKE",449,767,191,-1);
    art.apply(im);
}

// Punch into the live pixels, keeping every HUD value from the game.
inline void crop(Image &im,float zoom,float anchorX,float anchorY){
    float left=anchorX*(w-w/zoom),top=anchorY*(h-h/zoom);
    Image image;
    for(int y=0;y<h;++y){
        for(int x=0;x<w;++x){
            float sx=left+(x+.5f)/zoom-.5f,sy=top+(y+.5f)/zoom-.5f;
            image.set(x,y,im.sample(sx,sy));
        }
    }
    im=std::move(image);
}

// Match the orange Vesper across the actual Take command. A right-anchored
// push lands it at the same point as the left-anchored pull on the next beat.
inline void transfer(Image &im,int i){
    if(i>=24)crop(im,3.22f-1.86f*anim(i,21,49),0,.707f);
    else crop(im,1.006f+1.165f*anim(i,-1,21),1,0);
}

// A thin CRT bloom, one rolling catch of light and an edge of misregistration.
inline void burnish(Image &im,int frame,float strength=1){
    for(int y=0;y<h;y++){
        float offset=std::abs(y-int((frame*15)%1460)+175);
        float line=(y%3==0?-.044f:.01f)+.086f*sat(1-offset/135.f);
        int shift=int(grain(uint32_t(y)*100946+frame)*7648);
        for(int x=0;x<w;x++){
            RGB c=im.pixel(x,y);
            float dot=(tooth(x+shift,y)*8.5f+tooth(x,y)*7.5f)*strength;
            im.set(x,y,c*(1+strength*line)+mono(dot));
        }
    }
}

inline void land(Image &im,const Cut &cut,int i){
    bool gun=cut.kind=="load",factory=cut.name=="runline" || cut.name=="mill";
    int span=gun?cut.span:(factory?84:68);
    if(i>=span)return;
    float in=anim(i,-1,gun?3:10),out=anim(i,span-(gun?3:10),span-1);
    float x=120-470*(1-in+out);
    float y=gun?902:885;
    int id=(cut.start-576)/24;
    static const std::array<string,4> model={"BREAKER","VESPER","LUMEN","SHRIKE"};
    string line=gun ? model.at(id) : factory?"SPINDLE WORKS":"ICE DOCKS";
    float ww=gun?std::array<int,4>{386,327,306,344}[id]:factory?596:438;
    float hh=gun?79:70;
    Canvas art;
    auto grad=cairo_pattern_create_linear(0,0,810,0);
    cairo_pattern_add_color_stop_rgba(grad,0,.02,.014,.057,.55);
    cairo_pattern_add_color_stop_rgba(grad,1,.03,.02,.095,0);
    cairo_set_source(art.p,grad);
    double a=std::max(0.f,in-out);
    auto mask=cairo_pattern_create_linear(0,607,0,1050);
    cairo_pattern_add_color_stop_rgba(mask,0,1,1,1,0);
    cairo_pattern_add_color_stop_rgba(mask,1,1,1,1,a);
    cairo_mask(art.p,mask);cairo_pattern_destroy(mask);
    cairo_pattern_destroy(grad);
    if(gun){
        for(int k=0;k<4;k++){
            art.box(x+14+54*k,y-84,45,9,k==id?mint:0x1b172f);
            art.box(x+14+54*k,y-84,45,7,k==id?mint:hot);
        }
    }else{
        art.stripes(x+14,y-100,4,25,hot);
        art.type("KESTREL",x+182,y-88,190,24,mint,1,25);
    }
    art.headline(line,x+ww*.5f,y,ww,hh,hot);
    art.apply(im);
}

inline void cards(Image &im,int i,const Cut &cut){
    const bool first=cut.kind=="opener",last=cut.kind=="play";
    const float p=i/float(cut.span-1);
    const float close=anim(i,cut.span-6,cut.span-1);
    const float in=anim(i,-2,8);
    float forward=first?(1+.039f*p-.042f*close):(1+.039f*p+.18f*(1-in)-.042f*close);
    float main=first?794:last?543:499;
    const float slit=196+1533*anim(i,6,cut.span*.72f);
    for(int y=0;y<h;++y){
        const float scan=y+8;
        const float beam=std::exp(-std::abs(scan-main-11.f)/13.f)*.16f+
                         std::exp(-std::abs(scan-main-11.f)/131.f)*.13f;
        for(int x=0;x<w;++x){
            RGB c=im.pixel(x,y);
            float x1=(x-959)*.001f, y1=(y-520)*.00167f;
            float v=sat(.98f-.45f*x1*x1-.48f*y1*y1);
            float fog=last?.25f:first?.75f:.69f;
            if(first) fog+=.40f*std::exp(-(x1*x1+y1*y1)*11);
            float flash=std::exp(-std::abs(x-slit+.29f*(y-main))*.005f);
            c=mix(rgb(carbon),c,fog*v)+rgb(hot)*((.33f+flash)*beam);
            c=c+RGB{4,.4f,5};
            im.set(x,y,c);
        }
    }
    Canvas art;
    const float drop=first?0.f:(1-in)*-96;
    if(first){
        art.type("@",960,231+drop,606,73,milk,1,0,.04);
        art.headline("CROSSFIRE",960,main-drop,1358*forward,220*forward,hot,milk,8);
    }else if(!last){
        art.headline("@",960,main+drop,1486*forward,177*forward,hot);
        float len=746+75*p;
        float lower=708-drop;
        art.type("EXTRACTION HORROR",960,lower,len,42,mint,1,32);
        art.box(960-len*.5-176,lower,140,3,hot);
        art.box(960+len*.5+36,lower,140,3,hot);
    }else{
        art.type("@",960,282+drop,710,84,milk,1,0,.04);
        art.headline("PLAY THE DEMO",960,main-drop,1270*forward,141*forward,hot);
        art.monoText("orderandchaos-mkii.github.io/dead-current/",960,749,44,mint,1.5f);
        art.mark(929,877,62,hot);
    }
    art.apply(im);
    // Specular reflection moves through bright ink, leaving shadows alone.
    for(int y=int(main-182);y<int(main+182);++y){
        int mid=slit-.48f*(y-main);
        for(int x=std::max(0,mid-163);x<std::min(w,mid+164);++x){
            float q=(x-mid)/164.f;
            RGB c=im.pixel(x,y);
            float ink=(art.data[y*w+x]>>24)/255.f;
            im.set(x,y,c+RGB{31,76,78}*(sat(1-q*q)*sat((c.value()-36)*.013f)*ink));
        }
    }
    burnish(im,cut.start+i,last?.64f:.93f);
    if(last && i>=cut.span-12){
        float fade=anim(i,cut.span-1,cut.span-12);
        for(auto &d:im.data)d=byte(d*fade);
    }
}

inline void splice(Image &im,int frame,float amount){
    // Slice a handful of scan bands at a transition, leaving the action clear.
    const Image orig=im;
    for(int y=0;y<h;y++){
        float line=grain(45308u*(y/39)+frame*73u);
        if(line>.31f)continue;
        int jump=int((grain(1381u*(y/39)+frame*521u)-.5f)*147*amount);
        for(int x=0;x<w;++x){
            auto sample=[&](int n){return orig.pixel(clamp(x+jump+n,0,w-1),y);};
            RGB c=sample(0);c.r=sample(int(13*amount)).r;c.b=sample(-int(15*amount)).b;
            im.set(x,y,c+mono(33*amount*tooth(x+frame*3,y)));
        }
    }
}

// Signal lock-in from pure black through torn glitch bands to a clean card.
inline void glitchFromBlack(Image &im,int frame,int i){
    static constexpr float revealTab[7]={.38f,.64f,.84f,.96f,1.f,1.f,1.f};
    static constexpr float chaosTab[7]={1.f,.88f,.74f,.58f,.38f,.22f,.10f};
    if(i<0 || i>=7)return;
    const float reveal=revealTab[i],chaos=chaosTab[i];
    const Image orig=im;
    for(int y=0;y<h;y++){
        const uint32_t slabA=uint32_t(y/27),slabB=uint32_t(y/61);
        const float gate=grain(slabA*7193u+slabB*1531u+uint32_t(frame)*409u);
        const float tear=grain(slabA*2917u+uint32_t(frame)*997u);
        const float spark=grain(uint32_t(y/4)*1933u+uint32_t(frame)*613u);
        if(gate>reveal){
            // Unrevealed black dropout band with occasional faint CRT sync static.
            const bool glint=spark<.055f*chaos;
            const RGB tint=glint?(spark<.028f*chaos?rgb(hot):rgb(mint)):RGB{0,0,0};
            for(int x=0;x<w;++x){
                float n=tooth(x+frame*11,y);
                im.set(x,y,glint?tint*(.35f+.65f*n):mono(4.f*chaos*n));
            }
            continue;
        }
        const bool active=tear<(.16f+.68f*chaos);
        if(!active)continue;
        const int jump=int((grain(slabA*4999u+uint32_t(frame)*317u)-.5f)*260.f*chaos);
        const int split=std::max(2,int(24.f*chaos));
        const bool flash=spark<.045f*chaos;
        for(int x=0;x<w;++x){
            auto at=[&](int dx){return orig.pixel(clamp(x+jump+dx,0,w-1),y);};
            RGB c=at(0);
            c.r=at(split).r;
            c.b=at(-split).b;
            float grit=tooth(x+frame*7,y);
            if(flash)c=mix(c,spark<.022f*chaos?rgb(mint):rgb(hot),.42f*chaos);
            im.set(x,y,c+mono(44.f*chaos*grit));
        }
    }
}
// Cover for the trailer player. Both faces use the same original ink plates
// as the introductions, with the first title's eclipse between them.
inline Image cover(){
    const Image lamp("art/headshots/lamplighter.png"),ox("art/headshots/kiln.png");
    Image sky(rushes/"moon"/"0030.png"),im;
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        float dust=tooth(x,y);
        float position=x+.27f*(y-369)-960+1.7f*dust;
        float seam=std::abs(position)-121;
        bool right=position>0;
        RGB c;
        if(seam<0){
            c=sky.sample(1004+(x-960)*1.54f,535+(y-343)*1.54f);
            c=c*1.16f;
        }else{
            RGB ink=(right?lamp:ox).sample(627.f+(x-(right?1490:420))*1.035f,594.f+(y-361)*1.035f);
            c=mix(rgb(carbon),ink*1.095f,sat((ink.value()-6)*.017f));
            if(seam<7)c=rgb(right?mint:lime);
            else if(seam<22)c=rgb(carbon);
            else if(seam<34)c=rgb(hot);
        }
        float shadow=anim(y,527,948);
        c=mix(c,rgb(carbon),shadow*.96f);
        float streak=sat((y-568.f)/364.f)*sat(1.f-std::abs(y-818.f)/220.f);
        c=c+rgb(hot)*(.22f*streak*grain(int(y+.03f*x)/3));
        im.set(x,y,c+mono(dust*5.2f));
    }
    Canvas art;
    art.headline("@",960,747,1566,189,hot);
    art.type("CROSSFIRE",960,946,651,72,mint,1,23,.18);
    art.box(281,944,299,5,hot);art.box(1340,944,299,5,hot);
    art.stripes(187,926,4,40,hot);art.stripes(1661,926,4,40,hot);
    art.apply(im);burnish(im,73,.81f);
    return im;
}
} // namespace crossfire
