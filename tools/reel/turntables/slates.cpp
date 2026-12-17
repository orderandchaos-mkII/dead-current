// Title animation for the cast films. Reuse the two hand-cut alphabets
// and overprints from Channel Seven. All coordinates are in a 1080p gate.
#include "../seven/poster.hpp"
#include <array>
#include <random>

namespace cast {
using namespace seven;
constexpr int frames=180;
struct Edition {
    const char *hero,*edge;
    int ink,accent;
    float left,top,size;
    float tx,ty,rotation;
    Credit title;
};

// The cut edges follow the three original cover illustrations in art/headshots,
// normalised to a 500-unit square. The gaps in the handles and hose stay open.
const Edition issues[]={
    {"choir",
     "M0 464L29 415L27 390L63 344L93 328L103 313L112 311L123 297L110 283L116 270"
     "C72 257 97 199 87 235L89 281L83 286C69 276 22 241 38 200C75 124 121 184 94 226"
     "C96 244 102 265 154 251C109 238 141 207 117 191C99 187 73 133 97 111"
     "C139 69 194 145 158 164L153 211L146 169C132 192 129 226 180 235L218 242"
     "C218 219 141 212 185 161L192 151L182 122C100 53 220 24 221 98L229 126"
     "L221 166L214 166L196 158C153 192 231 219 249 234L247 178L238 156"
     "C153-35 412-57 296 182L290 247C333 221 280 211 336 153C302 130 344 59 382 71"
     "C442 88 365 143 358 179L348 179L344 155C307 209 376 203 313 256"
     "C411 223 367 218 381 189C333 143 465 91 441 166L397 219L396 198"
     "C388 213 409 235 362 249C428 235 417 222 434 210C480 186 494 252 423 271"
     "L404 294L418 253L371 266L391 284L402 313L366 335L399 375L414 403L465 479L473 500L0 500Z"
     "M313 248C359 206 318 206 329 187C315 206 341 220 313 248Z",
     0xff1651,0x43ffdb,-24,126,962,1400,536,-.069f,
     {1,{{"THE",-196,-182,336,137,13,1},{"HORRORS",0,62,840,251,7,0}}}},
    {"warden",
     "M0 303L33 292L55 292C-27 198 54 113 156 117L170 119C167 78 181 49 244 49"
     "C243 3 328 8 323 59C387 71 381 123 364 201L385 221L380 258L400 273L395 309"
     "C461 290 504 398 500 455L500 500L0 500Z"
     "M263 50L266 37L304 40L308 55Z"
     "M87 233L109 211L130 202L145 183L158 176C93 175 87 208 87 233Z",
     0x2867fa,0xff2a60,-30,66,1029,1327,548,-.064f,
     {1,{{"FLOOD",-115,-164,607,159,10,1},{"AUTHORITY",0,79,929,222,5,0}}}},
    {"lamplighter",
     "M0 490L27 455L39 429L88 392L44 365L96 333L137 318L123 276L117 306L108 259"
     "L74 295L89 246L55 276L75 211L60 210L52 186L83 142L110 117L133 71L190 24L226 14"
     "L291 19L328 42L369 102L379 171C389 141 433 155 432 190L440 213L467 259"
     "L469 306C517 358 484 410 501 455L500 500L0 500Z"
     "M391 185L393 170L418 178L415 195L410 206L392 201Z"
     "M468 343L454 414L468 423L480 379Z",
     0x0ce1bb,0xc9ff2b,910,38,1059,568,547,-.067f,
     {1,{{"THE",-210,-175,350,141,12,1},{"RAIDERS",0,80,835,266,8,0}}}}
};

struct Matte {
    vector<uint8_t> a=vector<uint8_t>(w*h);
    cairo_surface_t *surface;
    cairo_t *pen;
    Matte(){
        surface=cairo_image_surface_create_for_data(a.data(),CAIRO_FORMAT_A8,w,h,w);
        pen=cairo_create(surface);
        cairo_set_source_rgba(pen,1,1,1,1);
    }
    ~Matte(){cairo_destroy(pen);cairo_surface_destroy(surface);}
    void finish(){cairo_fill(pen);cairo_surface_flush(surface);}
    float operator()(int x,int y)const{return unsigned(x)<w&&unsigned(y)<h?a[y*w+x]/255.f:0;}
};

Image opening(const Edition &e){
    Image ink(fs::path("art/headshots")/(string(e.hero)+".png")),out;
    Matte edge;
    cairo_set_fill_rule(edge.pen,CAIRO_FILL_RULE_EVEN_ODD);
    cairo_translate(edge.pen,e.left,e.top);
    cairo_scale(edge.pen,e.size/500,e.size/500);
    outline(edge.pen,e.edge);
    edge.finish();
    RGB hot=rgb(e.ink),flash=rgb(e.accent);
    float hand=e.tx>960?1:-1;
    for(int y=0;y<h;y++) for(int x=0;x<w;x++){
        float u=(x-e.left)/e.size,v=(y-e.top)/e.size;
        float q=speckle(x,y),p=tooth(x,y),dots=screen(x,y);
        float r=std::hypot((u-.5f)*e.size,(v-.477f)*e.size);
        float light=ease(.64f+(e.tx-x)*hand*.00106f+(q-.41f)*.7f);
        RGB col=mix(night,hot,light*.62f+.16f*(q-.3f)+.025f);
        float band=sat(((y+6)%35)-14*sat((y-335)/490.f));
        float disc=sat((507-r)*.72f+p*2);
        RGB sun=mix(hot,{140,14,216},.75f*ease((y-340)/754.f));
        col=mix(col,sun,disc*(.44f+band*.48f));
        col=col+flash*(.61f*sat(2.6f-std::abs(r-519)*.85f)+.124f*std::exp(-std::abs(r-519)*.029f));
        // A second print lands just off register at the edges.
        col=mix(col,{255,13,86},.92f*edge(x-28*hand,y-2));
        col=mix(col,night,.94f*edge(x-14*hand,y+2));
        col=mix(col,{63,255,237},.97f*edge(x-5*hand,y+5));
        float alpha=edge(x,y);
        if(alpha>0) {
            RGB src=ink.sample(u*(ink.width-1),v*(ink.height-1));
            float l=src.value()+40*(dots-.5f)+p*12;
            RGB paint=mix(night,mix(hot,RGB{121,47,226},.22f),.77f*ease((l-24)/74));
            paint=mix(paint,paper,.98f*ease((l-103)/87));
            float lamp=e.ink==0x2867fa?src.r-src.g:src.g-src.r;
            paint=mix(paint,flash,ease((lamp-32)/65));
            col=mix(col,paint,alpha);
        }
        const float streak=(1-ease(std::abs(q-.399f)*115))*.06f;
        out.set(x,y,col+mono(p*9+18*(q-.52f)+dots*6+streak*44));
    }
    return out;
}

// Kestrel below the aerials. Paint distant and near buildings on separate
// exposures so the floodlight can come up through the fog.
Image closing(const Edition &e) {
    Image out;
    std::mt19937 rng(1986);
    const RGB fog=mix({255,68,174},rgb(e.ink),.48f);
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        const float q=speckle(x,y),p=tooth(x,y);
        const float r=std::hypot(1.23f*(x-950),y-478);
        const float sun=1-ease((r-397+q*12)*.7f);
        float flare=std::exp(-r*.0011f)*.8f+q*.17f;
        RGB sky=mix(night,mix({121,42,255},fog,sat(y/690.f)),flare);
        float cut=sat((y%37)-ease((y-165)/357.f)*18);
        sky=mix(sky,mix({253,30,110},{255,192,129},1-ease((y-44)/430.f)),sun*(.28f+cut*.67f));
        out.set(x,y,sky+mono(q*22-10+p*11));
    }
    for(int distance=3;distance>0;--distance){
        Matte skyline;
        auto *p=skyline.pen;
        auto box=[&](int x,int y,int width,int height){
            cairo_rectangle(p,x,y,width,height);
        };
        int scale=4-distance;
        for(int x=-68;x<w;){
            int y=465+scale*82-(rng()%279)-std::abs(x-940)*.19f;
            int extent=(19+rng()%49)*scale;
            box(x,y,extent,h);
            box(x+3,y-9,extent-17,12);
            if(rng()%5<4){
                box(x+11,y-27,11*scale,28);
                int n=41+rng()%129;
                box(x+14,y-n,2,n);
                if(n>117) {
                    box(x,y-n+11,31,2);
                    box(x,y-n+24,32,2);
                }
            }
            if(rng()%2)box(x+extent-9,y-43,7,45);
            x+=extent+6+rng()%43;
        }
        skyline.finish();
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            float a=skyline(x,y);
            if(!a)continue;
            RGB c=out.pixel(x,y);
            float q=noise(x*.008f,y*.029f);
            float halo=std::exp(-std::abs(y-497)*.0038f)*sat(1.13f-std::abs(x-941)*.00081f);
            RGB block=mix(night,mix({118,34,218},fog,.55f),halo*(.24f*distance+.21f*q));
            if((x%18)<5 && (y%23)<7 && grain(x/18+398*(y/23)+55*distance)>.916f)
                block=block+fog*.44f;
            out.set(x,y,mix(c,block+mono(7*tooth(x,y)),a*(1.02f-distance*.106f)));
        }
    }
    Matte wires;
    auto *p=wires.pen;
    for(float x:{130.f,1774.f}){
        int base=x>1000?201:99;
        cairo_rectangle(p,x,base,21,1080);
        for(int j=0;j<3;j++)cairo_rectangle(p,x-43,base+42+48*j,108,10);
        cairo_fill(p);
        float dir=x<960?1.f:-1.f;
        for(int j=0;j<(dir>0?5:3);j++){
            float y=base+46+(j%3)*48;
            cairo_move_to(p,x+(j%2?52:-35),y);
            cairo_rel_curve_to(p,dir*(240+12*j),83+3*j,dir*(565+9*j),183+18*j,dir*((dir>0?838:709)+15*j),-395-j*25);
            cairo_set_line_width(p,j<2?5:1.85);
            cairo_stroke(p);
        }
    }
    wires.finish();
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        RGB c=mix(out.pixel(x,y),night,.91f*wires(x,y));
        float fall=ease((y-320)/509.f);
        float halo=std::exp(-std::abs(y-533)*.004f)*sat(1.07f-std::abs(x-950)*.001f);
        out.set(x,y,mix(c,night,fall)+fog*(.21f*halo)+mono(5*tooth(x,y)));
    }
    return out;
}

struct Print {
    const Edition &e;
    bool end;
    Image background,ink;
    vector<float> alpha=vector<float>(w*h);
    Print(const Edition &issue,bool last):e(issue),end(last),background(end?closing(e):opening(e)){
        if(!end) {
            Lettering type(e.title,e.tx,e.ty,e.rotation);
            for(int y=170;y<h-133;y++)for(int x=0;x<w;x++) {
                float a=std::max({type(x-10,y-18,2),type(x,y,2),type(x-6,y-10,1),type(x+4,y+2,1)});
                if(a<=0)continue;
                alpha[y*w+x]=a;
                ink.set(x,y,nameplate(type,x,y,night,speckle(x,y),1));
            }
        } else {
            film::Type logo;
            for(int y=307;y<784;y++)for(int x=0;x<w;x++){
                int v=y+84;
                float a=logo(x,v),b=logo(x-10,v-12),c=logo(x+8,v+5),d=logo(x-3,v-5);
                alpha[y*w+x]=std::max({a,b,c,d});
                RGB col=mix(mix(mix(night,{255,15,91},b),{23,254,216},c),night,d);
                if(a>0) {
                    RGB enamel=mix({248,255,238},{255,195,224},ease((y-492)/206.f));
                    float p=tooth(x,y),q=speckle(x,y);
                    float mark=ease((.112f-noise(x*.18f,y*.148f)-.108f*p-.68f*(q-.49f))*5);
                    col=mix(col,enamel+mono(p*5+19*(q-.5f)),a*(1-.49f*mark));
                }
                ink.set(x,y,col);
            }
        }
    }
    void draw(Image &out,int frame)const{
        const float t=frame/float(frames-1);
        float impact=end?11:22;
        float jump=frame-impact;
        float burst=std::exp(-std::abs(jump)*.24f);
        float fade=(end?1:ease(frame/6.f))*(end?ease((179-frame)/28.f):1);
        float scale=end?1.052f-t*.033f:1.011f+t*.039f+.064f*(1-ease(frame/21.f));
        float gain=.976f+.094f*burst;
        float cx=end?960.f:e.left+.54f*e.size;
        float cy=end?493.f:450.f;
        float move=(1-ease((jump+7)/8.f))*226*(e.tx<960?-1:1);
        float appear=ease((jump+7)/6.5f);
        float printScale=1+burst*.025f;
        if(end)printScale+=.084f*(1-ease((jump+7)/7.f));
        float spot=end?960.f:e.tx;
        float shift=frame*6.7f;
        for(int y=0;y<h;y++){
            float error=(burst+.68f*(1-ease(frame/10.f)))*(grain(13*frame+y/7)-.5f);
            int slip=std::abs(error)>.32f?int(error*55):0;
            if((frame==95||frame==96) && y>247 && y<270)slip=frame==95?9:-4;
            const float row=(y-cy)/scale+cy;
            float line=y-shift,scan=std::exp(-line*line*.00035f);
            float level=gain+.065f*scan+(y%3==0?-.022f:.011f);
            int sy=int((y-540)/printScale+540.5f);
            for(int x=0;x<w;x++){
                int col=x+slip;
                RGB c=background.sample((col-cx)/scale+cx,row);
                int u=int((col-spot-move)/printScale+spot+.5f);
                if(!end && y>333 && y<776) {
                    const float stripe=sat((frame*15.f-x-39+y*.31f)*.012f);
                    if(frame<84)c=c*(.93f+stripe*.07f);
                }
                if(appear>0 && unsigned(u)<w && unsigned(sy)<h){
                    float a=alpha[u+sy*w];
                    if(a>0){
                        RGB typed=ink.pixel(u,sy);
                        float f=sat(1-std::abs((frame-impact-26)*38-(x-.47f*y))*.009f);
                        c=mix(c,typed+(paper-typed)*(.45f*f*f),a*appear);
                    }
                }
                // Fine rain crosses the rooftops in two depths, behind the title.
                if(end && (y<410 || y>667)) {
                    float sx=col+.28f*y;
                    int sy=y+frame*13;
                    int k=static_cast<int>(sx)/79+(sy/136)*517;
                    float u=sx-(static_cast<int>(sx)/79)*79-74*grain(k);
                    if(u>-1.4f && u<1.4f) {
                        float v=sy%136-grain(k+333)*87;
                        float wet=sat(1-std::abs(u))*sat(1-std::abs(v-18.f)/18.f);
                        float g=grain(k+1)*grain(k+1)*sat((std::abs(y-540)-130)/165.f);
                        c=c+RGB{47,57,86}*(g*wet);
                    }
                }
                float g=tooth(x+frame*1069,y);
                c=c*level+mono(5.2f*g+burst*18+scan*4);
                out.set(x,y,c*fade);
            }
        }
    }
};
} // namespace cast

int main(int argc,char **argv) try {
    using namespace cast;
    if(argc!=3 && argc!=4)throw std::runtime_error("Usage: slates 0|1|2 open|end [still.png]");
    int i=std::stoi(argv[1]);
    string part=argv[2];
    if(unsigned(i)>=std::size(issues) || (part!="open" && part!="end"))
        throw std::runtime_error("Unknown slate");
    Print poster(issues[i],part=="end");
    Image output;
    if(argc==4){poster.draw(output,108);output.save(argv[3]);return 0;}
    for(int f=0;f<frames;f++) {
        poster.draw(output,f);
        if(std::fwrite(output.data.data(),1,output.data.size(),stdout)!=output.data.size())return 1;
    }
    return 0;
} catch(const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
