// Dead Current / Dead air. Keep one full-size frame in flight, stream BGRA to the encoder.
#include "ink.hpp"

namespace reel {
const fs::path work="build/dead-air";
const string link="orderandchaos-mkii.github.io/dead-current/play/";
struct Frame {
    string roll,lens;
    int tick,i,count;
    float phase() const{return i/float(count-1);}
};
struct Assets {
    Fonts fonts;
    vector<Frame> cuts;
    vector<array<float,40>> volume;
    Surface mara=png("art/headshots/mara.png"),tape=png("art/ink-items/salvage.png");
    bool draft;
    Assets(bool draft,bool portrait,bool spot,bool cover):draft(draft){
        ifstream file(work/"edit.txt");
        Frame e;
        while(file>>e.roll>>e.lens>>e.tick>>e.i>>e.count)cuts.push_back(e);
        check(cuts.size()==1380,"Run edit.py");
        if(cover)return;
        ifstream meter(work/(portrait?"portrait-meter.txt":spot?"spot-meter.txt":"film-meter.txt"));
        size_t count=portrait?450:spot?900:cuts.size();
        for(size_t i=0;i<count;i++){
            array<float,40> v{};
            for(float &s:v)meter>>s;
            volume.push_back(v);
        }
        check(bool(meter),"Run sound.py");
    }
    Surface source(const Frame &e,bool tall=false)const{
        const fs::path dir=work/(tall?"tall-rush":"rush")/e.roll;
        string ext=e.lens=="parts"?".png":".jpg";
        auto read=[&](const fs::path &file){return ext==".png"?png(file.string()):jpeg(file);};
        ostringstream name;
        name<<e.lens<<"-"<<setfill('0')<<setw(4)<<e.tick<<ext;
        if(fs::exists(dir/name.str())){
            auto s=read(dir/name.str());
            check(width(s)==(tall?1080:1920)&&height(s)==(tall?1920:1080),"Wrong resolution "+name.str());
            return s;
        }
        check(draft,"Missing "+e.roll+"/"+name.str());
        int best=10000;
        fs::path found;
        for(auto &b:fs::directory_iterator(work/(tall?"tall-scout":"scout")/e.roll)){
            string file=b.path().filename().string();
            if(file.find(e.lens+"-")!=0||b.path().extension()!=ext)continue;
            int d=abs(stoi(file.substr(e.lens.size()+1,4))-e.tick);
            if(d<best){best=d;found=b.path();}
        }
        return read(found);
    }
};

void timing(const Surface &s,const Frame &e){
    // Place the exposed shadows of each district above the delivery black level.
    // Preserve the inventory, watch and native UI colours.
    if(e.lens=="kit"||e.lens=="parts")return;
    struct Grade {double power,contrast,saturation,warmth;};
    Grade g{.951,1.087,1.055,.1};
    if(e.roll=="bell"||e.roll=="moth")g={.735,1.065,1.024,.05};
    if(e.roll=="lumen"||e.roll=="breaker")g={.809,1.074,1.032,.32};
    if(e.lens=="bore"||e.roll=="moth")g={.692,1.075,1.027,.18};
    if(e.roll=="desk"||e.roll=="phone")g={.902,1.129,1.07,.2};
    if(e.roll=="job")g={.929,1.08,1.033,.15};
    if(e.roll=="pier")g={.985,1.09,1.01,.1};
    if(e.roll=="kiln"||e.roll=="hart"||e.roll=="choir")g={.99,1.069,1.002,.22};
    if(e.lens=="clock"||e.lens=="hud")g.contrast-=.043;
    int table[256];
    for(int i=0;i<256;i++){
        double v=pow(i/255.,g.power)*255;
        table[i]=lround((v-78.)*g.contrast+78.);
    }
    auto p=bytes(s);
    int sat=lround((g.saturation-1)*256),tone=lround(9*g.warmth);
    for(int i=width(s)*height(s);i>0;--i,p+=4){
        int r=table[p[2]],a=table[p[1]],b=table[p[0]],y=(54*r+184*a+18*b+128)>>8;
        p[2]=clamp(r+(((r-y)*sat+128)>>8)+tone,4,254);
        p[1]=clamp(a+(((a-y)*sat+128)>>8),4,254);
        p[0]=clamp(b+(((b-y)*sat+128)>>8)+1-tone,9,254);
    }
    cairo_surface_mark_dirty(s.get());
}

struct Screen: Ink {
    Assets &a;
    int n;
    Frame e;
    float t;
    int spot=-1;
    explicit Screen(Assets &a,int n,int w,bool portrait=false):
        Ink(a.fonts,w,portrait?w*16/9:w*9/16,portrait?1080:1920),a(a),n(n),e(a.cuts.at(n)),t(e.phase()){}
    void base(const Surface &s,float z=1,float x=960,float y=540){
        image(s,960-x*z,540-y*z,1920*z);
    }
    void shadeEdges(float intensity=.32f,float x=960,float y=520){
        shade(cairo_pattern_create_radial(x,y,140,x,y,1160),
            {{0,ink,0},{.52f,ink,.145f*intensity},{1,ink,intensity}});
    }
    void signal(int sample,float x,float y,float span,float h,int colour,int bars=72){
        // A short scrolling strip of the instrumental mix.
        int end=sample*40;
        for(int i=0;i<bars;i++){
            int at=end+i-bars/2;float r=0;
            if(at>=0&&at<int(a.volume.size())*40)r=a.volume[at/40][at%40];
            float z=(2+h*sat(r*2.88f))*min(1.f,.16f+.044f*min(i,bars-i));
            rect(x+i*span/bars,y-z,span/bars*.6f,2*z,colour,.89f);
        }
    }
    void slash(float n,float dx,int colour){
        if(n<=0||n>=1)return;
        float x=-730+n*3310;
        poly({{x+286,0},{x+dx+286,0},{x+dx,1080},{x,1080}},colour);
    }
    void tear(float strength){
        if(strength<=.01f)return;
        // A few displaced scan strips at a cut. Never displace an entire flash frame.
        int w=width(frame),h=height(frame);
        auto data=bytes(frame);
        for(int j=0;j<14;j++){
            int y=int(rand01(n*99+j)*h),rows=int((.0015f+rand01(n+332*j)*.016f)*h);
            int d=round((rand01(j*549+n)-.5f)*w*.098f*strength);
            if(d==0)continue;
            for(int k=y;k<min(y+rows,h);++k){
                auto row=data+4*k*w;
                memmove(row+4*max(0,d),row-4*min(0,d),4*(w-abs(d)));
            }
        }
        cairo_surface_mark_dirty(frame.get());
    }
    void phone();
    void briefing(const Surface &s);
    void contract(const Surface &s);
    void bench(const Surface &s);
    void deadline();
    void loot(const Surface &s);
    void end(const Surface &s);
    void cover();
    void portrait(int f);
    void print(){
        paint(ink);
        if(e.roll=="black")return;
        auto plate=a.source(e);timing(plate,e);
        if(e.roll=="front")briefing(plate);
        else if(e.lens=="face")contract(plate);
        else if(e.lens=="kit")loot(plate);
        else if(e.lens=="parts")bench(plate);
        else if(e.roll=="pier")end(plate);
        else{
            bool hud=e.lens=="hud"||e.lens=="clock";
            if(e.lens=="leap")base(plate,1.07f+.08f*t,902,550);
            else if(e.lens=="G")base(plate,1.02f+.105f*t);
            else if(e.roll=="moth")base(plate,1.08f,915,518);
            else base(plate);
            shadeEdges(hud?.09f:.31f);
            if(n<75)phone();
            if(e.roll=="crane")deadline();
            if(n>=1215&&n<1221){
                glow(960,540,1560,0x3be6fb,.57f*t);
                paint(0x66ffee,.22f*t*t);
                paint(ink,smooth(n,1217,1221));
            }
        }
        if(n>=147&&n<=153){
            slash((n-147)/6.f,214,ink);
            slash((n-147.7f)/6.f,40,pink);
            slash((n-147.82f)/6.f,5,paper);
        }
        if(n==1||n==34||n==125||n==126||n==149||n==150||n==269||n==1056||n==1220||n==1230||n==1232)
            tear(n==149||n==1230?.94f:.47f);
        if(spot>892)paint(ink,smooth(spot,892,899));
        if(n>=1368)paint(0x03040a,smooth(n,1368,1378));
        check(cairo_status(c)==CAIRO_STATUS_SUCCESS,cairo_status_to_string(cairo_status(c)));
    }
};

#include "cards.inc"
#include "portrait.inc"

void run(int argc,char **argv){
    bool draft=false,cover=false,portrait=false,spot=false;
    int w=1920;
    fs::path dir;
    vector<int> pick;
    for(int i=1;i<argc;++i){
        string arg=argv[i];
        if(arg=="--draft")draft=true;
        else if(arg=="--cover")cover=true;
        else if(arg=="--portrait"){portrait=true;w=1080;}
        else if(arg=="--spot")spot=true;
        else if(arg=="--width"&&i+1<argc)w=stoi(argv[++i]);
        else if(arg=="--stills"&&i+1<argc)dir=argv[++i];
        else pick.push_back(stoi(arg));
    }
    check(w>0&&w%(portrait?9:16)==0&&!(spot&&(portrait||cover)),"Invalid output format");
    Assets assets(draft,portrait,spot,cover);
    vector<int> shortCut;
    if(portrait||spot){
        ifstream edl(work/(portrait?"portrait-edit.txt":"spot-edit.txt"));
        int f;
        while(edl>>f)shortCut.push_back(f);
        check(shortCut.size()==(portrait?450:900),"Invalid short edit");
    }
    int count=shortCut.empty()?assets.cuts.size():shortCut.size();
    if(!dir.empty()){
        fs::create_directories(dir);
        check(cover||!pick.empty(),"Specify still frame numbers");
    }
    if(cover)pick={0};
    if(pick.empty())for(int n=0;n<count;n++)pick.push_back(n);
    for(int n:pick){
        Screen shot(assets,shortCut.empty()?n:shortCut.at(n),w,portrait);
        if(spot)shot.spot=n;
        if(cover)shot.cover();
        else if(portrait)shot.portrait(n);
        else shot.print();
        if(!dir.empty()){
            ostringstream file;
            if(cover)file<<(portrait?"Dead-Current-Promo-Vertical":"Dead-Current-Promo");
            else file<<setw(4)<<setfill('0')<<n;
            still(shot.frame,dir/(file.str()+".jpg"));
        }else{
            auto size=4*width(shot.frame)*height(shot.frame);
            check(fwrite(bytes(shot.frame),1,size,stdout)==size_t(size),"Encoder closed");
            if(n%150==0)cerr<<"Printed "<<n<<"/"<<count<<endl;
        }
    }
}
} // namespace reel
int main(int argc,char **argv){
    try {reel::run(argc,argv);}
    catch(const std::exception &e){std::cerr<<"Print failed: "<<e.what()<<std::endl;return 1;}
}
