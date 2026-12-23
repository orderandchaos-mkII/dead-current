// One composite per exposure. Output is BGRA for a single colour conversion.
#include "cards.hpp"
#include <future>
#include <deque>

namespace live {
void grade(Canvas &c,float gamma=.976f){
    const bool night=gamma<.93f;
    // Protect the white cores while lifting rain, ironwork and faces.
    uint8_t lut[3][256];
    for(int i=0;i<256;i++){
        float q=i/255.f;
        float y=std::pow(q,gamma);
        float contrast=(y-.5f)*(1-std::abs(y-.5f)*2)*(night?.048f:.095f);
        int out=channel((y+contrast)*250+2);
        lut[0][i]=channel(out+1.42f*(1-q));
        lut[1][i]=channel(out+1.16f);
        lut[2][i]=channel(out+3.46f*(1-q));
    }
    c.flush();
    for(auto &p:c.pix)p=0xff000000u|(lut[0][red(p)]<<16)|(lut[1][green(p)]<<8)|lut[2][blue(p)];
    c.dirty();
}
void action(Canvas &c,const Clip &cut,int n){
    const bool tall=c.w<c.h;
    string which=cut.name;
    int tick=cut.start+(n-cut.first)/cut.slow;
    Negative img(path(which,tick,tall));
    float offset=tall?180.f:0.f;
    float phase=float(n-cut.first)/float(cut.until-cut.first);
    float scale=1;
    bool fp=which.find("-pov")!=string::npos;
    if(tall&&fp){
        offset=which=="keel-pov"?180:280;
        if(which=="toll-pov"&&n>=1668)offset=260+65*std::sin(pi*phase);
        if(which=="lumen-pov"&&n>395)offset=207;
        if(which=="kiln-pov")offset=226;
    }
    if(tall&&which=="keel-ride")offset=180+142*std::sin(pi*phase);
    if(tall&&which=="lumen-left")offset=243;
    if(tall&&which=="breaker-orbit")offset=131;
    if(tall&&which=="morrow-orbit")offset=205;
    if(n<24)scale=1+.12f*(1-fast(0,24,n));
    if(n>=864&&n<960){
        scale=(tall?1.04f:1.21f)+phase*.12f;
        if(tall)offset=320;
    }
    if(n>=960&&n<1056)scale=1+.19f*smooth(991,1056,n);
    if(n>=1128&&n<1170)scale=1+.076f*phase;
    if(n>=1392&&n<1428)scale=1+.11f*(1-phase);
    if(n>=1464&&n<1512)scale=1+.043f*phase;
    if(n>=1512&&n<1584)scale=1+.072f*(1584-n)/72.f;
    if(n>=1824&&n<1872)scale=1+.117f*phase;
    if(n>=2064&&n<2112)scale=1+.105f*smooth(2064,2112,n);
    img.place(c,-offset*scale+(1-scale)*c.w*.5f,(1-scale)*c.h*.5f,scale);
    // Let the optic and face read above black, even on a small screen.
    grade(c,n>=960&&n<1056?.739f:n>=1056&&n<1200?.81f:
            n>=1392&&n<1584?.86f:n>=288&&n<480?.874f:
            n>=672&&n<888?.888f:.976f);
}
void composite(Canvas &c,const Timeline &list,int n){
    const Clip &cut=list.get(n);
    if(n>=2112)closing(c,n-2112);
    else if(n>=144&&n<288)strips(c,n);
    else action(c,cut,n);
    for(auto &s:list.names)if(n>=s.first&&n<s.until)title(c,s,n);
    // The performance is allowed to run clean between major movements.
    for(auto [at,col]:{std::pair{288,ice},{672,0xffbf4e},{864,redInk},
                      {1200,0xff885a},{1584,redInk},{2112,ice}})
        if(n>at-4&&n<at+5)slash(c,n,at,col);
    if(n>949&&n<967)c.box(0,0,c.w,c.h,ink,.79f*smooth(949,958,n)*(1-smooth(960,967,n)));
    if(n>2276)c.box(0,0,c.w,c.h,ink,smooth(2276,2303,n));
    c.check();c.flush();
}
void cover(Canvas &c){
    float w=c.w,h=c.h;
    bool tall=w<h;
    const float tilt=tall?.114f:.224f;
    const float left=tall?.50f:.347f,right=tall?.50f:.637f;
    for(int i=0;i<3;i++){
        if(tall&&i==1)continue;
        float a=i==0?-.32f:i==1?left:right,b=i==2?1.32f:i==1?right:left;
        const string rolls[]{"vesper-bore","kiln-low","lumen-left"};
        const int shots[]{23,188,33};
        Negative picture(path(rolls[i],shots[i],false));
        c.push();
        if(tall){
            c.poly({{0,h*a+w*tilt*.5f},{w,h*a-w*tilt*.5f},{w,h*b-w*tilt*.5f},{0,h*b+w*tilt*.5f}});
            cairo_clip(c.p);
            float z=.923f;
            picture.place(c,(w-picture.w*z)*(i==2?.682f:.531f),h*(.221f+.282f*i)-picture.h*z*.5f+(i==2?45:30),z);
        }else{
            c.poly({{w*a+h*tilt*.5f,0},{w*b+h*tilt*.5f,0},{w*b-h*tilt*.5f,h},{w*a-h*tilt*.5f,h}});
            cairo_clip(c.p);
            float scale=i==1?1.096f:1.07f;
            float focus=i==0?.518f:i==1?.51f:.56f;
            float x=w*(i==0?.19f:i==1?.521f:.845f);
            picture.place(c,x-picture.w*scale*focus,(h-picture.h*scale)*.50f-(i==1?119:73),scale);
        }
        c.pop();
    }
    grade(c);
    for(int i=0;i<2;i++){
        c.push();
        const float at=i?right:left;
        if(!tall){c.tr(w*at,h*.5f);c.shear(tilt);}
        else{c.tr(w*.5f,h*at);c.turn(90);c.shear(-tilt);}
        c.box(-14,-1800,30,3600,ink);c.box(-4,-1800,10,3600,i?redInk:ice);c.pop();
    }
    c.push();c.tr(w*.5f,h*(tall?.52f:.747f));c.turn(-3.1f);
    c.poly({{-1280,-109},{1284,-191},{1243,tall?261.f:482.f},{-1284,tall?281.f:477.f}});c.fill(ink,.83f);
    dots(c,-.39f*w,144,520,212,redInk,.65,12);
    dots(c,.43f*w,-16,437,191,ice,.49,12);
    c.line(-1270,-112,1296,-215,ice,6);
    logo(c,0,-69,tall?844:1178);
    block(c,"LIVE FIRE",0,96,tall?818:1019,tall?129:136,ice,redInk,.092f);
    c.pop();c.check();c.flush();
}
} // namespace live
int main(int argc,char **argv){
    using namespace live;
    try{
        if(argc<3)throw runtime_error("film wide|portrait first [end [workers]] or film wide|portrait cover");
        const bool tall=string(argv[1])=="portrait";
        const int w=tall?1080:1920,h=tall?1920:1080;
        Timeline list(tall);
        const string stem=tall?"portrait":"wide";
        if(string(argv[2])=="cover"){
            Canvas c(w,h);cover(c);c.save(workdir+stem+"-cover.png");return 0;
        }
        int first=stoi(argv[2]),end=argc>=4?stoi(argv[3]):first+1;
        if(first<0||end>2304||first>=end)throw runtime_error("Bad edit range");
        if(end>2112)catalogue();
        samples=2;
        auto render=[&](int i){
            auto frame=make_unique<Canvas>(w,h);
            composite(*frame,list,i);
            return frame;
        };
        if(argc==3){
            render(first)->save(workdir+stem+"-"+to_string(first)+".png");return 0;
        }
        const int workers=argc>4?clamp(stoi(argv[4]),1,8):3;
        deque<future<unique_ptr<Canvas>>> work;
        for(int i=first;i<end+workers-1;i++){
            if(i<end)work.push_back(async(launch::async,render,i));
            if(i<first+workers-1)continue;
            auto frame=work.front().get();work.pop_front();
            if(fwrite(frame->pix.data(),4,w*h,stdout)!=size_t(w*h))throw runtime_error("Encoder stopped");
        }
    }catch(const exception &e){cerr<<e.what()<<'\n';return 2;}
}
