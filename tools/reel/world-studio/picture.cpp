// The only source pixels are Studio's native viewport and the vector type.
// Run from the root, after capturing the two rolls described by track.py.
#include "../overdrive/ink.hpp"
#include <future>
using namespace od;

namespace {
const string work="build/world-studio-reel/";
constexpr int midnight=0x07101e, white=0xfff7e4, cyan=0x6df9e4, redline=0xff426e;
struct Frame {
    string shot,mode;
    int n=0,start=0,end=0,light=0,roof=0;
    int f() const { return n-start; }
    float u() const { return float(f())/(end-start-1); }
};
struct Film {
    string cut;
    bool tall;
    vector<Frame> edit;
    vector<string> qr;
    Film(string version):cut(version),tall(version=="tall"){
        if(cut!="wide"&&!tall)throw runtime_error("Unknown edit");
        ifstream rows(work+cut+".edit");
        Frame k;
        while(rows>>k.n>>k.shot>>k.start>>k.end>>k.mode>>k.light>>k.roof) {
            if(k.n!=int(edit.size()))throw runtime_error("Broken timecode");
            edit.push_back(k);
        }
        if(edit.empty())throw runtime_error("Missing track");
        ifstream src(work+"atlas.qr");
        string url,row;
        src>>url;
        while(src>>row)qr.push_back(row);
        if(qr.empty())throw runtime_error("Missing Field Atlas code");
        for(auto &s:qr)if(s.size()!=qr.size())throw runtime_error("Atlas code damaged");
    }
    unique_ptr<Canvas> draw(int n, bool artwork=false, bool transitions=true) const;
};
void rectangle(Canvas&c,float x,float y,float w,float h){
    cairo_rectangle(c.p,x,y,w,h);
}
void plane(Canvas&c,Canvas&src,float scale,float x,float y){
    c.push();c.tr(x,y);c.size(scale,scale);
    cairo_set_source_surface(c.p,src.s,0,0);
    auto pat=cairo_get_source(c.p);
    cairo_pattern_set_filter(pat,CAIRO_FILTER_BILINEAR);
    cairo_pattern_set_extend(pat,CAIRO_EXTEND_PAD);
    cairo_paint(c.p);
    c.pop();
}
// Neutral print contrast on the plan. Deliberately different curves for
// the three Studio lights and the high-altitude haze. No light is added.
float curve(int y,initializer_list<Pt> anchors){
    auto a=*anchors.begin();
    for(Pt b:anchors){
        if(y<=b.x)return a.x==b.x?b.y:lerp(a.y,b.y,(y-a.x)/(b.x-a.x));
        a=b;
    }
    return a.y;
}
struct Grade {
    struct Row { float r,g,b,chroma; };
    Row rows[256];
    Grade(int mode,float fog){
        for(int y=0;y<256;++y){
            float value=y, sat=1, r=0,g=0,b=0;
            switch(mode){
            case 2:
                value=curve(y,{{0,3},{40,10},{53,20},{67,41},{84,74},{116,132},{180,202},{255,252}});
                sat=.81f+.26f*smooth(42,94,y);
                r=-1;g=1.25;b=6*(1-smooth(58,176,y));break;
            case 1:
                value=curve(y,{{0,4},{57,10},{75,28},{92,60},{121,127},{165,183},{255,251}});
                sat=.91f+.15f*smooth(68,120,y);
                r=4;g=-1;b=4*(1-smooth(100,166,y));break;
            case 0:{
                auto day=curve(y,{{0,4},{50,22},{94,63},{138,122},{179,179},{214,218},{255,252}});
                auto sky=curve(y,{{0,4},{98,16},{130,43},{155,100},{185,173},{210,221},{255,251}});
                value=lerp(day,sky,fog);
                sat=1.09f+.30f*fog;
                r=1;g=1;b=lerp(9,-2,smooth(40,191,y));
                break;
            }
            default:
                value=curve(y,{{0,3},{20,16},{55,55},{120,133},{223,235},{255,255}});
                sat=1.035f;g=1.4f;b=3;
            }
            auto d=value-sat*y;
            rows[y]={d+r,d+g,d+b,sat};
        }
    }
    uint32_t apply(uint32_t rgba) const {
        int r=rgba&255,g=rgba>>8&255,b=rgba>>16&255;
        auto v=rows[(55*r+184*g+17*b)>>8];
        return 0xff000000u|rgb(v.chroma*r+v.r,v.chroma*g+v.g,v.chroma*b+v.b);
    }
};
void expose(Canvas&dst,const Frame&f,const string&cut) {
    string filename=work+cut+"/"+pad(f.n,4)+".rgba";
    bool tall=cut=="tall";
    ifstream tape(filename,ios::binary);
    if(!tape.read((char*)dst.pix.data(),dst.w*dst.h*4))throw runtime_error("Incomplete "+filename);
    Grade ui(-1,0),film(f.light,f.shot=="dive"?1-smooth(0,.54f,f.u()):0);
    bool full=f.mode=="world",split=f.mode=="split",tool=f.mode=="tool";
    const int x0=full?0:tall?285:split?936:337,x1=full?dst.w:tall?1400:1531;
    const int y0=full?0:tall?34:40,y1=full?dst.h:tall?1893:1049;
    for(int y=0;y<dst.h;++y){
        auto row=dst.pix.data()+dst.w*y;
        int a=dst.w,b=dst.w;
        if((full||split||tool)&&y>=y0&&y<y1){a=x0;b=x1;}
        for(int i=0;i<a;i++)row[i]=ui.apply(row[i]);
        for(int i=a;i<b;i++)row[i]=film.apply(row[i]);
        for(int i=b;i<dst.w;i++)row[i]=ui.apply(row[i]);
        if(f.shot=="check"&&f.f()>=2&&f.u()<.89f&&y>=107&&y<=485){
            // Local contrast on the editor's grey-on-grey report.
            for(int i=34;i<493;i++){
                auto v=row[i];
                float lift=1.62f*smooth(52,94,green(v))*(1-smooth(99,224,green(v)))+1.f;
                row[i]=0xff000000u|rgb(red(v)*lift,green(v)*lift,blue(v)*lift);
            }
        }
    }
    dst.dirty();
}
void vignette(Canvas&c,float amount) {
    c.push();c.size(c.w,c.h);
    auto g=cairo_pattern_create_radial(.5,.48,.17,.5,.48,.735);
    stop(g,0,midnight,0);stop(g,.46,midnight,amount*.19);stop(g,1,midnight,amount);
    cairo_set_source(c.p,g);cairo_paint(c.p);cairo_pattern_destroy(g);
    c.pop();
}
void plusMark(Canvas&c,float x,float y,float r,int col,float a=1.f){
    c.line(x-r,y,x+r,y,col,2,a);c.line(x,y-r,x,y+r,col,2,a);
}
void datum(Canvas&c,float x,float y,float w,float a){
    for(int j=0;j<=36;++j) {
        float pt=x+j*w/36.f;
        float size=j%9==0?17:j%3==0?10:5;
        c.line(pt,y,pt,y+size,cyan,1.5f,a*(j%9==0?1.f:.56f));
    }
    c.line(x,y,x+w,y,cyan,1.25,a);
    c.poly({{x,y-6},{x+16,y},{x,y+6}});c.fill(cyan,a);
    c.poly({{x+w,y-6},{x+w-16,y},{x+w,y+6}});c.fill(cyan,a);
}
void grid(Canvas&c,float left,float top,float w,float h,float alpha,float pitch=54){
    c.push();c.clip(left,top,w,h);
    for(int i=0;i<=w/pitch+1;i++)c.line(left+i*pitch,top,left+i*pitch,top+h,cyan,1,(i%5==0?alpha:alpha*.48f));
    for(int i=0;i<=h/pitch+1;i++)c.line(left,top+i*pitch,left+w,top+i*pitch,cyan,1,(i%5==0?alpha:alpha*.48f));
    c.pop();
}

// The name is cut from two plates. WORLD is the game's chrome headline.
// STUDIO starts in projection lines and is inked as the cursor sweeps by.
void title(Canvas&c,float x,float y,float width,float t) {
    c.push();c.tr(x,y);c.size(width/900.f,width/900.f);c.turn(-3.7f);
    const float come=1-fast(-2,10,t);
    c.tr(-40*come,0);
    c.push();c.shear(.19f);
    float draw=fast(-1,19,t);
    for(int j=-1;j<=1;j+=2){
        c.line(-472,96+j*76,475,96+j*76,cyan,1.4f,.59f);
        for(int i=-1;i<=1;i+=2)plusMark(c,i*439,96+j*76,12,cyan,.85);
        c.line(j*439,-163,j*439,201,cyan,1.1f,.52);
    }
    auto letters=[&](float dx,float dy){seven::word(c.p,"STUDIO",dx,96+dy,845,130,6);};
    for(int i=6;i>=0;i--){
        letters(-i*2.15f,i*2.1f);
        c.stroke(midnight,5,1,true);c.stroke(i>1?0x067f81:cyan,1.7f,.94);
    }
    letters(0,0);c.stroke(0xbffff1,3,1,true);c.fill(0x0a242f);
    c.push();letters(0,0);cairo_clip(c.p);
    grid(c,-433,26,884,151,.5,16);
    c.clip(-430,20,880*draw,161);
    for(int j=0;j<4;j++){
        rectangle(c,-440,28+33*j,880,31+j*.48f);
        c.gradient(0,28,0,164,{{0,0xdcfff0,1},{.38f,cyan,1},{1,0x31c2c0,1}});
    }
    c.pop();
    if(draw<1){
        float edge=-430+880*draw;
        c.line(edge,8,edge,186,white,4);
        c.disc(edge,20,6,white);
    }
    c.pop();
    chrome(c,"WORLD",4,-73,876,183,redline,cyan,smooth(7,36,t));
    float s=sinf(pi*sat((t-31)/13));
    if(s>0)shine(c,346,-151,62,cyan,s);
    c.pop();
}
void rightLabel(Canvas&c,float x,float y,string word,int col,float size=20){
    c.text(word,x,y,size,col,1,1.85);
}
void tag(Canvas&c,float x,float y,float w, string msg){
    c.sigil(x+21,y,42,redline);c.logo(x+194,y,260,white);
    c.line(x+349,y-15,x+349,y+15,cyan,2,.68);
    c.text(msg,x+375,y,19,cyan,0,1.94f,0,1,w-375);
}
void open(Canvas&c,const Frame&f,bool tall,bool artwork){
    float t=artwork?34.f:f.f();
    vignette(c,.48);
    rectangle(c,0,0,c.w,c.h);
    if(tall) {
        c.gradient(0,0,0,770,{{0,midnight,.92},{.52,midnight,.74},{1,midnight,0}});
        grid(c,53,132,974,454,.085);
        brand(c,310,220,440);
        title(c,541,459,812,t);
        datum(c,191,686,698,.78);
        c.text("CANAL DISTRICT",539,1444,46,white,.5,3.5,1);
        c.text("LEVEL EDITOR DEMO",537,1516,23,cyan,.5,3.5);
    } else {
        c.gradient(0,0,1390,0,{{0,midnight,.88},{.52,midnight,.63},{1,midnight,0}});
        grid(c,54,157,930,732,.086);
        tag(c,125,260,789,"LEVEL EDITOR DEMO");
        title(c,562,522,848,t);
        datum(c,119,765,811,.79);
        c.text("CANAL DISTRICT",122,836,27,white,0,3.5f);
        rightLabel(c,930,835,"240 m x 180 m",cyan,18);
    }
}

struct Chapter { int index; string line; int col; };
const map<string,Chapter> chapters={
    {"land",   {1,"SHAPE THE LAND",cyan}},
    {"water",  {2,"DRAW THE CANAL",0x6ed7ff}},
    {"main",   {3,"BRIDGE THE CANAL",0x6ed7ff}},
    {"roads",  {4,"CONNECT THE STREETS",0x6ed7ff}},
    {"curve",  {5,"BEND THE ROAD",cyan}},
    {"shops",  {6,"PAINT A HIGH STREET",gold}},
    {"houses", {7,"ADD TERRACED HOMES",0xff8d81}},
    {"yard",   {8,"ZONE A WORKSHOP",cyan}},
    {"ridge",  {9,"FILL THE RIDGE",0xff8d81}},
    {"section",{10,"LIFT THE ROOF",gold}},
    {"sign",   {11,"POSITION THE NEON",0xff6889}},
    {"check",  {12,"CHECK THE DISTRICT",cyan}},
};
void action(Canvas&c,const Frame&f,bool tall){
    const auto &z=chapters.at(f.shot);
    float t=f.f(),left=tall?73:82,y=tall?1476:956,
        in=fast(0,6,t),leave=smooth(f.end-4,f.end,f.n);
    if(f.shot=="check")leave=smooth(f.end-12,f.end-5,f.n);
    float a=sat((t+2)/4.f)*(1-leave);
    if(a<=0)return;
    float width=min(tall?802.f:682.f,z.line.size()*(tall?37.f:31.5f)+85);
    rectangle(c,0,c.h-(tall?600:266),c.w,tall?600:266);
    if(tall) c.gradient(0,1320,0,1884,{{0,midnight,0},{.35f,midnight,.76f*a},{.81f,midnight,.82f*a},{1,midnight,.89f*a}});
    else c.gradient(0,814,0,1080,{{0,midnight,0},{.45f,midnight,.48f*a},{1,midnight,.9f*a}});
    c.push();c.tr(left-58*(1-in),y+25*leave);
    c.shear(.147f);
    c.box(-9, -55, width+26,112,midnight,.82f*a);
    c.poly({{-9,-55},{72,-55},{72,57},{-9,57}});c.fill(z.col,a);
    c.text(pad(z.index-(tall&&z.index>9)), 32,0,37,midnight,.5f,1.3f,1,a);
    c.text(z.line,98,0,tall?59:49,white,0,1.1,1,a,width-99);
    c.line(-9,-55,-8+(width+24)*fast(0,10,t),-55,z.col,3,a);
    c.line(width+28,-55,width+28,57,z.col,4,.77f*a);
    c.line(width+39,-55,width+39,57,z.col,2,.54f*a);
    c.pop();
}
void lighting(Canvas&c,const Frame&f,bool tall){
    const string label=f.light==0?"DAY":f.light==1?"DUSK":"NIGHT";
    const int col=f.light==0?gold:f.light==1?0xff8296:cyan;
    float x=tall?181:183,y=tall?1456:914;
    float alpha=1-smooth(.88,1,f.u());
    c.push();c.tr(x,y);c.shear(.17);
    c.box(-104,-43,210,87,midnight,.87*alpha);
    c.text(label,0,0,43,white,.5,1.6,1,alpha);
    for(int i=0;i<3;i++)c.box(-104+72*i,44,66,5,col,(f.light==i?1:.29)*alpha);
    c.pop();
}
void code(Canvas&c,const vector<string>&qr,int x,int y,int k){
    int dim=k*(qr.size()+8);
    c.box(x,y,dim,dim,0xfffbec);
    for(int i=0;i<int(qr.size());i++)for(int j=0;j<int(qr.size());j++){
        if(qr[i][j]=='1')c.box(x+(j+4)*k,y+(i+4)*k,k,k,0x071322);
    }
}
void close(Canvas&c,const Frame&f,bool tall,const vector<string>&qr){
    int h=c.h,w=c.w;
    float t=f.f();
    vignette(c,.55);
    rectangle(c,0,0,w,h);
    if(tall){
        c.gradient(0,0,0,h,{{0,midnight,.89},{.37f,midnight,.48},{.63f,midnight,.70},{1,midnight,.88}});
        grid(c,50,99,977,1655,.073);
        brand(c,282,235,516);
        title(c,534,512,833,t+7);
        c.text("EXPLORE THE FIELD ATLAS",536,894,55,white,.5,1.6f,1,1,874);
        c.text("THE THREE RAID MAPS",537,979,23,cyan,.5,3.25);
        code(c,qr,373,1060,8);
        datum(c,199,1458,682,.8);
    }else{
        c.gradient(0,0,w,0,{{0,midnight,.95},{.46,midnight,.67},{.75,midnight,.48},{1,midnight,.4}});
        grid(c,74,102,1774,856,.068f);
        brand(c,253,277,544);
        title(c,552,563,866,t+7);
        datum(c,125,836,828,.8);
        int x=1440,y=425;
        c.box(x-330,159,660,742,midnight,.78);
        for(int j=-1;j<=1;j+=2)for(int i=-1;i<=1;i+=2)
            plusMark(c,x+j*330,530+371*i,15,cyan,.81);
        code(c,qr,x-205,y-205,10);
        c.text("EXPLORE THE FIELD ATLAS",x,729,48,white,.5,1.6f,1,1,586);
        c.text("THE THREE RAID MAPS",x,813,22,cyan,.5,3.2f);
    }
}

// Follow the editor without recapturing the operating system or its chrome.
void editor(Canvas&c,Canvas&src,const Frame&f,bool tall){
    bool check=f.shot=="check";
    if(tall){
        float scale=1.022f;
        plane(c,src,scale,540-847*scale,960-960*scale);
        rectangle(c,0,0,c.w,345);
        c.gradient(0,0,0,345,{{0,midnight,1},{.27f,midnight,.97},{1,midnight,0}});
        tag(c,76,185,781,"WORLD STUDIO");
        c.box(0,c.h-41,c.w,41,midnight);
    }else{
        float s=1.f,xx=960;
        if(f.shot=="curve"||f.mode=="split"){s=1.621f;xx=934;}
        if(check){
            s=lerp(1.f,1.60f,smooth(.88f,1,f.u()));
            xx=lerp(960,937,smooth(.88f,1,f.u()));
        }
        plane(c,src,s,960-xx*s,540-540*s);
        if(s<=1.06f)c.box(0,1048,1920,32,midnight,.99);
        if(check&&f.f()>2&&f.u()<.89){
            // Enlarge the actual Studio audit pane for two seconds.
            float a=fast(2,9,f.f())*(1-smooth(.74f,.89f,f.u()));
            float k=1.0f+.63f*a;
            float x=34, y=107;
            c.box(x-6,y-6,459*k+12,380*k+12,midnight,a);
            c.push();c.clip(x,y,459*k,380*k);
            plane(c,src,k,x-34*k,y-107*k);
            c.pop();
            rectangle(c,x,y,459*k,380*k);
            c.stroke(cyan,2,a);
        }
    }
    vignette(c,.28);
}
void rasterWipe(Canvas&c,float t,bool tall){
    float x=(c.w+510.f)*t-255;
    c.push();c.tr(x,c.h*.5f);c.shear(tall?.14f:.28f);
    c.box(-26,-c.h*.6f,17,c.h*1.2f,midnight,.62f);
    c.box(-6,-c.h*.6f,4,c.h*1.2f,cyan,.94);
    c.box(0,-c.h*.6f,12,c.h*1.2f,white,.86);
    c.box(14,-c.h*.6f,5,c.h*1.2f,redline,.92);
    c.pop();
}
unique_ptr<Canvas> Film::draw(int n,bool artwork,bool transitions)const {
    auto &f=edit.at(n);
    auto frame=make_unique<Canvas>(tall?1080:1920,tall?1920:1080);
    auto &c=*frame;
    Canvas src(tall?1728:1920,c.h);
    expose(src,f,cut);
    if(f.mode=="world"){
        plane(c,src,1,(c.w-src.w)*.5f,0);
        if(f.shot=="open")open(c,f,tall,artwork);
        else if(f.shot=="close")close(c,f,tall,qr);
        else{
            vignette(c,.35f);
            if(f.shot=="lights")lighting(c,f,tall);
        }
    }else editor(c,src,f,tall);
    if(chapters.count(f.shot))action(c,f,tall);
    if(!artwork && transitions) {
        int head=tall?45:n<800?60:900;
        if(n>=head-5&&n<head+6){
            const float t=(n-head+5)*.10f;
            const float x=(c.w+510)*t-255, d=.5f*c.h*(tall?.14f:.28f);
            auto other=draw(n<head?head:head-1,false,false);
            float edge=n<head?0:c.w;
            c.push();
            c.poly({{edge,0},{x+d,0},{x-d,float(c.h)},{edge,float(c.h)}});
            cairo_clip(c.p);
            plane(c,*other,1,0,0);
            c.pop();
            rasterWipe(c,t,tall);
        }
    }
    c.check();c.flush();
    return frame;
}
void stream(const Film&film) {
    const int jobs=5;
    array<future<unique_ptr<Canvas>>,jobs> queue;
    for(int n=0;n<int(film.edit.size())+jobs;n++){
        auto &dest=queue[n%jobs];
        if(n>=jobs){
            auto c=dest.get();
            if(fwrite(c->pix.data(),4,c->pix.size(),stdout)!=c->pix.size())throw runtime_error("Short write");
        }
        if(n<int(film.edit.size())){
            dest=async(launch::async,[&film,n](){return film.draw(n);});
        }
    }
    if(fflush(stdout))throw runtime_error("Pipe failed");
}
} // namespace

int main(int argc,char **argv)try{
    if(argc<3)throw runtime_error("wide|tall --pipe|--cover|frame [frame...]");
    Film film(argv[1]);
    string job=argv[2];
    if(job=="--pipe")stream(film);
    else if(job=="--cover")film.draw(film.tall?33:43,true)->save(work+film.cut+"-cover.png");
    else for(int i=2;i<argc;i++)film.draw(stoi(argv[i]))->save(work+film.cut+"-"+argv[i]+".png");
    return 0;
}catch(const exception&e){cerr<<e.what()<<"\n";return 1;}
