#pragma once
#include "image.hpp"
#include "display.hpp"
#include "../lettering.hpp"
#include <utility>

namespace seven {
constexpr int order[]{3,2,1,4,7,9,5};
struct Bill {
    int id, colour,spot;
    float sourceX,sourceY,x,y,mag,letterX,letterY,angle,shadow,mid,high;
};
inline Bill design(int k) {
    // Source and paper anchors in a 1920 x 1080 aperture.
    switch(k){
    case 3:return {3,0xfa1762,0xadff37, 949,516,477,588,1.43f,1381,556,-.061f,24,69,132};
    case 2:return {2,0x21ebbc,0x86fff8,1139,464,1407,505,1.71f,550,547,-.056f,22,70,134};
    case 1:return {1,0x3775ff,0xff4996,888,472,449,530,1.89f,1317,525,-.052f,39,100,195};
    case 4:return {4,0xf41590,0x22fff2,945,537,1420,561,1.51f,519,522,-.069f,24,86,158};
    case 7:return {7,0xb02bff,0x7cfff9,965,412,466,523,1.46f,1322,538,-.083f,43,133,210};
    case 9:return {9,0xff164e,0x35fff6,976,475,1359,510,.872f,478,557,-.071f,42,113,203};
    case 5:return {5,0x35cfdd,0xff1f57,940,503,955,477,1.25f,957,747,-.028f,20,51,87};
    default:throw std::runtime_error("No billing for this visitor");
    }
}

// Compose at the final resolution. Each line has its own local
// coordinates for the two-colour transfer and the bevel highlight.
struct Line { const char *text;float x,y,width,height,tracking;int face; };
struct Credit { int id; vector<Line> lines; };
inline Credit credit(int k){
    switch(k){
    case 3:return {3,{{"LOST",-124,-229,519,154,16,1},
                      {"PROPERTY",0,-13,862,183,7,0},
                      {"MAN",37,228,711,223,6,0}}};
    case 2:return {2,{{"RELAY",-51,-191,694,177,15,1},
                      {"HART",0,101,832,316,6,0}}};
    case 1:return {1,{{"THE",-245,-188,344,128,23,1},
                      {"LISTENER",0,50,949,256,7,0}}};
    case 4:return {4,{{"NIGHT",-54,-193,686,169,15,1},
                      {"BELL",4,104,806,320,7,0}}};
    case 7:return {7,{{"THE",-220,-176,331,123,23,1},
                      {"NEGATIVE",0,59,927,251,7,0}}};
    case 9:return {9,{{"THE",-138,-163,373,146,19,1},
                      {"CHOIR",0,92,695,286,7,0}}};
    case 5:return {5,{{"TRANSFORMER",0,-145,1035,112,15,1},
                      {"MOTH",0,66,868,204,6,0}}};
    case 0:return {0,{{"THE THROUGHBORN",0,223,827,47,38,2}}};
    default:throw std::runtime_error("Missing name");
    }
}
struct Lettering {
    vector<uint8_t> pixels=vector<uint8_t>(w*h*3);
    Credit bill;
    float cx=960,cy=540,sa=0,ca=1;
    float operator()(int x,int y,int plate=0)const {
        if(unsigned(x)>=w || unsigned(y)>=h)return 0;
        return pixels[x+y*w+w*h*plate]*(1.f/255);
    }
    const Line &line(float x,float y,float &u,float &v)const{
        u=ca*(x-cx)+sa*(y-cy);
        v=ca*(y-cy)-sa*(x-cx);
        auto selected=&bill.lines.front();
        for(auto &l:bill.lines)if(std::abs(l.y-v)-l.height*.5f<std::abs(selected->y-v)-selected->height*.5f)selected=&l;
        v=(v-selected->y)/selected->height+.5f;
        return *selected;
    }
    explicit Lettering(int k):Lettering(credit(k),k?design(k).letterX:960.f,
        k?design(k).letterY:540.f,k?design(k).angle:0.f) {}
    Lettering(Credit title,float x,float y,float a):bill(std::move(title)),cx(x),cy(y) {
        const int k=bill.id;
        ca=std::cos(a);sa=std::sin(a);
        for(int pass=0;pass<3;++pass) {
            auto *c=cairo_image_surface_create_for_data(pixels.data()+w*h*pass,CAIRO_FORMAT_A8,w,h,w);
            cairo_t *p=cairo_create(c);
            cairo_set_source_rgba(p,1,1,1,1);
            cairo_set_fill_rule(p,CAIRO_FILL_RULE_EVEN_ODD);
            cairo_translate(p,cx,cy);
            cairo_rotate(p,a);
            cairo_matrix_t slant{1,0,k?-.199:-.095,1,0,0};
            cairo_transform(p,&slant);
            for(auto line:bill.lines){
                if(line.face==1)sign(p,line.text,line.x,line.y,line.width,line.height);
                else word(p,line.text,line.x,line.y,line.width,line.height,line.tracking);
            }
            if(pass){
                cairo_set_line_join(p,CAIRO_LINE_JOIN_ROUND);
                cairo_set_line_width(p,k==0?3.:pass==1?4.:17.);
                cairo_stroke_preserve(p);
            }
            cairo_fill(p);
            cairo_destroy(p);
            cairo_surface_flush(c);
            cairo_surface_destroy(c);
        }
    }
};
constexpr RGB night{9,5,29}, paper{235,255,245};
inline float screen(float x,float y) {
    return (.5f+.25f*(std::cos(.762f*x-.466f*y)+std::cos(.466f*x+.762f*y)));
}
inline float speckle(int x,int y){
    return .46f*noise(x*.0034f,y*.0034f)+.23f*noise(x*.012f,y*.012f)
          +.17f*noise(x*.059f,y*.059f)+.14f*noise(x*.217f,y*.217f);
}
inline RGB nameplate(const Lettering &letters,int x,int y,RGB background,float speck,int k){
    float a=letters(x,y);
    float skew=k?1.f:0.f;
    RGB deep{7,4,24},pink{255,16,104},mint{21,249,215};
    auto c=mix(background,deep,letters(x-10,y-18,2)*skew*.96f);
    c=mix(c,deep,letters(x,y,2)*.99f);
    c=mix(c,pink,letters(x-6,y-10,1)*skew);
    c=mix(c,mint,letters(x+4,y+2,1)*skew);
    c=mix(c,deep,letters(x,y,1));
    if(!a)return c;
    float u,v;
    auto &l=letters.line(x,y,u,v);
    float t=sat(v);
    RGB type;
    if(l.face==2)type=rgb(0x70ffd6);
    else if(l.face)type=mix({255,108,185},{255,22,87},t*.86f+.14f);
    else if(t<.48f)type=mix({129,249,255},{255,255,253},t/.48f);
    else type=mix({115,165,238},{243,255,239},ease((t-.48f)/.52f));
    if(l.face!=2){
        float bevel=1.f-letters(x-2,y-3);
        type=mix(type,{255,255,250},bevel*.73f);
    }
    const float p=clamp(speck-.5f,-.5f,.5f);
    const float ink=tooth(x-6,y+31);
    float worn=ease((.096f-noise(x*.158f,y*.158f)-.09f*ink-.52f*p)*5);
    return mix(c,type+mono(17*p+ink*6),a*(1-(l.face==1?.87f:.37f)*worn));
}
inline Image poster(int k){
    auto d=design(k);
    const string stem=std::to_string(k)+(k==9?"-120":"-119");
    Image hero(raw/(stem+".png")),matte(raw/(stem+"-matte.png")),out;
    Lettering letters(k);
    auto dye=rgb(d.colour),second=rgb(d.spot);
    auto body=[&](float x,float y){return matte.sample((x-d.x)/d.mag+d.sourceX,(y-d.y)/d.mag+d.sourceY).r/255.f;};
    for(int y=0;y<h;y++)for(int x=0;x<w;x++) {
        float flaw=speckle(x+k*127,y-34*k);
        float fleck=tooth(x,y);
        float u=(x-d.x)/d.mag+d.sourceX,v=(y-d.y)/d.mag+d.sourceY;
        float a=body(x,y);
        float dx=x-d.x,dy=y-d.y;
        float radius=std::sqrt(dx*dx+dy*dy);
        float sc=screen(x,y);
        float offset=k==5?.15f:(d.letterX>960?-1.f:1.f);
        const auto hue=hero.sample(478+x*.41f,160+y*.64f);
        float z=k==5?1:(x-930+dy*.32f)*offset/920.f;
        // Flat black, a torn wedge of the location, and one big spot of ink.
        float stripe=k==5?.57f-.22f*y/h:ease(.58f+.94f*z+(flaw-.5f)*.35f);
        float ghost=sat(.04f+(hue.value()-44)*.004f);
        RGB bg=mix(night,dye,.022f+ghost*.56f+stripe*(.534f+.139f*sc));
        float disc=1-ease((radius-(k==5?624.f:522.f))*.45f+2*fleck);
        float rim=1-ease((std::abs(radius-535.f)-2.5f)*.31f);
        float step=(y+12)%38;
        float cut=sat((step-.44f*sat((y-356)/444.f)*38)*.92f);
        RGB hot=mix(dye,RGB{158,21,214},sat((y-245)/789.f)*.64f);
        bg=mix(bg,hot,disc*(.24f+.711f*cut));
        bg=bg+(k==1||k==2||k==5?RGB{255,23,120}:RGB{37,254,198})*(.12f*std::exp(-std::abs(radius-536)*.022f)+.58f*rim);
        float rays=.5f+.5f*std::sin(std::atan2(dy,dx)*29+flaw*.6f);
        bg=mix(bg,night,(1-disc)*rays*rays*rays*.16f);
        bg=mix(bg,RGB{255,14,86},.73f*body(x-33*offset,y+8));
        bg=mix(bg,night,.89f*body(x+17*offset,y-9));
        bg=mix(bg,RGB{35,255,224},.91f*body(x-8*offset,y+4));
        RGB c=bg;
        if(a>.0001f) {
            RGB original=hero.sample(u,v);
            float value=original.value()+(sc-.5f)*26+fleck*9;
            float lo=ease((value-d.shadow)/(d.mid-d.shadow));
            float hi=ease((value-d.mid)/(d.high-d.mid));
            RGB mid=mix(dye,RGB{101,52,239},.20f);
            RGB ink=mix(night,mid,lo*.819f);
            ink=mix(ink,paper,hi*.987f);
            float glint=0;
            if(k==3)glint=ease((original.g-1.17f*original.b-16)/43);
            if(k==2)glint=ease((original.b-original.r-36)/57)*ease((original.g-110)/51);
            if(k==1)glint=ease((original.b-original.g-39)/59)*ease((original.b-180)/75);
            if(k==7)glint=ease((original.r-original.g-59)/72.f)*ease((original.b-70)/44.f);
            if(k==4)glint=ease((original.g-original.r*.83f-43)/57.f);
            if(k==9)glint=ease((original.g-original.r-28)/103.f)*ease((original.b-100)/104.f);
            if(k==5)glint=ease((original.r-1.55f*original.g-19)/84.f);
            if(k==2 && glint>0)ink=mix(ink,{178,255,243},glint);
            else ink=mix(ink,second,glint);
            c=mix(c,ink,a);
        }
        c=c+mono((flaw-.5f)*28+fleck*10);
        c=nameplate(letters,x,y,c,flaw,k);
        float erosion=sat((flaw-.72f+.064f*fleck)*7);
        c=mix(c,paper,.31f*erosion);
        float r=(x-960.f)*(x-960.f)*.00000054f+(y-540.f)*(y-540.f)*.0000012f;
        out.set(x,y,c*(1-.122f*r*r));
    }
    return out;
}
inline Image logo() {
    Image out;
    Image city(raw/"0675.png");
    Lettering subtitle(0);
    film::Type logo;
    for(int y=0;y<h;y++)for(int x=0;x<w;x++) {
        float p=tooth(x,y),q=speckle(x,y);
        float r=(x-960.f)*(x-960.f)*.00000049f+(y-491.f)*(y-491.f)*.0000023f;
        RGB sky=city.sample((x-960.f)*.944f+1122,(y-540.f)*.944f+514.f);
        RGB c=mix(night,{23,13,55},sat(1.f-r));
        float density=ease((553-y)/253.f);
        RGB skyline{(sky.r-44)*1.8f,(sky.g-46)*1.21f,(sky.b-24)*1.35f};
        c=c+skyline*((.19f+.81f*density)*(1-.5f*sat(r)));
        int v=y+65;
        c=mix(c,{255,11,84},logo(x-8,v-11));
        c=mix(c,{26,255,197},logo(x+9,v+3));
        c=mix(c,night,logo(x-2,v-4));
        RGB fire=mix({255,253,238},{255,216,241},sat((y-445)/175.f));
        float print=1-.445f*ease((.121f-noise(x*.184f,y*.136f)-.12f*p-.74f*(q-.5f))*5);
        c=mix(c,fire+mono(21*(q-.5f)+11*p),logo(x,v)*print);
        c=nameplate(subtitle,x,y,c,q,0);
        out.set(x,y,c+mono(12*(q-.5f)+p*3));
    }
    return out;
}
} // namespace seven
