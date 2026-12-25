// Highcross municipal print room. Original signs, diagrams and material
// separations. The type comes from the two OFL fonts shipped with the game.
// All artwork is drawn in its intended physical aspect before mipmapping.
#include "../../src/highcross-prints.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_SYNTHESIS_H
#include <zlib.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace std;
using Ink=uint32_t;
constexpr Ink paper=0xEAE5CF, black=0x131D25, soot=0x29373E, steel=0x638083,
    orange=0xFA5124, red=0xE23220, ivory=0xFFFAE4, light=0xB7C8C4, blue=0x1F568D,
    mint=0x93F5CA, green=0x17655F, ochre=0xF0B443, grey=0x536168, cyan=0x5EE3E5;
constexpr int edge=dc::hcPrints::edge;
using Sheet=array<uint8_t,edge*edge*3>;
FT_Library library;
FT_Face text,mono;
uint32_t hashXY(int x,int y,int key=0){
    uint32_t u=unsigned(x)*0x9e3779b9u+unsigned(y)*0x85ebca6bu+unsigned(key)*0x165667b1u;
    u^=u>>16;u*=0x7feb352du;u^=u>>15;u*=0x846ca68bu;
    return u^(u>>16);
}
uint8_t byteOf(float a){return uint8_t(clamp(int(lroundf(a)),0,255));}
Ink mix(Ink a,Ink b,int f){
    Ink c=0;
    for(int k:{0,8,16})c|=((((a>>k)&255)*(255-f)+((b>>k)&255)*f+127)/255)<<k;
    return c;
}
struct Print {
    static constexpr int ss=2;
    int w,h;
    vector<Ink> pixels;
    Print(int width,int height,Ink stock) : w(width*ss),h(height*ss),pixels(w*h,stock){}
    void rect(float x,float y,float width,float height,Ink c){
        const int l=clamp(int(roundf(x*ss)),0,w),r=clamp(int(roundf((x+width)*ss)),0,w);
        if(l>=r)return;
        for(int j=max(0,int(roundf(y*ss)));j<min(h,int(roundf((y+height)*ss)));++j)
            fill(pixels.begin()+j*w+l,pixels.begin()+j*w+r,c);
    }
    void disc(float x,float y,float r,Ink c){
        for(int j=max(0,int((y-r)*ss));j<=min(h-1,int((y+r)*ss));++j){
            float d=(j+.5f)/ss-y;
            if(abs(d)>=r)continue;
            float a=sqrtf(r*r-d*d);
            rect(x-a,float(j)/ss,2*a,1.f/ss,c);
        }
    }
    void line(float x,float y,float x1,float y1,float d,Ink c){
        float len=hypotf(x1-x,y1-y);
        if(!len)return;
        if(x==x1){rect(x-d/2,min(y,y1),d,abs(y-y1),c);return;}
        if(y==y1){rect(min(x,x1),y-d/2,abs(x-x1),d,c);return;}
        for(int j=max(0,int((min(y,y1)-d)*ss));j<min(h,int((max(y,y1)+d)*ss)+1);++j)
            for(int i=max(0,int((min(x,x1)-d)*ss));i<min(w,int((max(x,x1)+d)*ss)+1);++i){
                float u=(i+.5f)/ss-x,v=(j+.5f)/ss-y;
                float along=(u*(x1-x)+v*(y1-y))/len;
                if(along>=0 && along<=len && abs(u*(y1-y)-v*(x1-x))<=.5f*d*len)
                    pixels[j*w+i]=c;
            }
    }
    // Top-aligned capitals. Measure once, shrink to the grid if needed.
    void type(float x,float y,float cap,const string &str,Ink c,float span=2000,bool machine=false,int heavy=0){
        auto face=machine?mono:text;
        float k=0;
        int size=max(3,int(cap*ss*1.36));
        for(int pass=0;pass<2;++pass){
            FT_Set_Pixel_Sizes(face,0,size);
            float cursor=0;
            for(unsigned char ch:str){
                if(FT_Load_Char(face,ch,FT_LOAD_NO_HINTING))throw runtime_error("Unreadable type");
                auto glyph=face->glyph;
                float spacing=glyph->advance.x/64.f;
                if(heavy)FT_GlyphSlot_Embolden(glyph);
                if(pass){
                    if(FT_Render_Glyph(glyph,FT_RENDER_MODE_NORMAL))throw runtime_error("Glyph raster");
                    auto &m=glyph->bitmap;
                    int a=int(roundf(x*ss+cursor))+glyph->bitmap_left;
                    int b=int(roundf(y*ss+size*.731f))-glyph->bitmap_top;
                    for(int j=0;j<int(m.rows);++j)for(int i=0;i<int(m.width);++i){
                        if(unsigned(a+i)>=unsigned(w) || unsigned(b+j)>=unsigned(h))continue;
                        auto &dst=pixels[(b+j)*w+a+i];
                        dst=mix(dst,c,m.buffer[j*m.pitch+i]);
                    }
                }
                cursor+=spacing+size*(machine?.012f:heavy?.008f:-.021f);
            }
            if(!pass){k=min(1.f,span*ss/max(cursor,1.f));size=max(3,int(size*k));}
        }
    }
    void arrow(float x,float y,float size,float angle,Ink c){
        float u=cosf(angle)*size,v=sinf(angle)*size,t=.128f*size;
        line(x-u*.45f,y-v*.45f,x+u*.41f,y+v*.41f,t,c);
        for(float f:{-1.f,1.f})
            line(x+.0f*u-.36f*v*f,y+.0f*v+.36f*u*f,x+.44f*u,y+.44f*v,t,c);
    }
    // Parallel way bars share the negative space of the H.
    void emblem(float x,float y,float r,Ink c){
        for(int i=0;i<2;++i)for(int j=0;j<2;++j)
            rect(x+r*(i*.64f+j*.196f),y,r*.148f,r,c);
        rect(x+r*.327f,y+r*.419f,r*.34f,r*.16f,c);
    }
    void serial(float x,float y,int id,Ink c){
        int n=0;
        for(int i=0;i<19;++i){int d=1+hashXY(i,0,id)%4;rect(x+n,y,d,11,c);n+=d+2;}
    }
    void rows(float x,float y,float width,int lines,Ink c,int id){
        for(int j=0;j<lines;j++){
            int a=0;while(a<width-8){
                int n=5+hashXY(j,a,id)%20;rect(x+a,y+j*5,min(float(n),width-a),1.7f,c);a+=n+3;
            }
        }
    }
    Sheet finish(int id){
        Sheet out;
        for(int y=0;y<edge;++y)for(int x=0;x<edge;++x){
            int sum[3]={},count=0;
            for(int j=y*h/edge;j<(y+1)*h/edge;++j)
                for(int i=x*w/edge;i<(x+1)*w/edge;++i){
                    const auto px=pixels[j*w+i];
                    sum[0]+=int(px>>16);sum[1]+=int((px>>8)&255);sum[2]+=int(px&255);++count;
                }
            auto grain=hashXY(x,y,id);
            float dirt=(grain%13==0?int((grain>>8)%9)-5:0);
            if((id<=15 || id>=24) && grain%113==1)dirt-=27;
            for(int k=0;k<3;k++)out[(y*edge+x)*3+k]=byteOf(float(sum[k])/count+dirt);
        }
        return out;
    }
};
const char *districts[]={"North Steps","Infirmary","Civic Offices","Station","Market","Heat Works"};
constexpr Ink colours[]={orange,green,blue,red,ochre,0xC13B24};
constexpr float right=0,left=3.141593f,up=-1.570796f,down=1.570796f;
Sheet precinct(int id){
    Print a(384,520,paper);
    a.rect(0,0,384,22,colours[id]);
    a.emblem(22,45,35,black);
    a.type(78,45,19,"Highcross",black,232,false,1);
    a.type(79,72,9,"METROPOLITAN DISTRICT",black,270,true);
    a.rect(21,107,342,5,black);
    a.type(11,146,208,"0"+to_string(id+1),id==3?red:black,362,false,1);
    a.rect(21,351,342,8,black);
    a.type(18,379,42,districts[id],black,348,false,1);
    a.type(21,473,12,"SECTOR  /  "+string(1,'A'+id)+"     83 - 91",black,228,true);
    a.serial(277,469,id,black);
    return a.finish(id);
}
Sheet direction(int id){
    const char *names[]={"Station","Market Hall","Outpatients","Ash yard","Service subway","Way out",
        "West tickets","Parcels","Central Line","South buses","Ambulance","North Steps","Tram depot"};
    const char *lower[]={"WEST ENTRANCE  /  D03","TRADERS  /  E01","RECEPTION  /  B01","ASH HOIST  /  F06",
        "LOWER LEVEL  /  RAMP","STREET LEVEL","TICKETS  /  01 - 04","COLLECTION  /  D01",
        "PLATFORMS  1 - 4","STANDS  04 - 05","INTAKE  /  B08","HOUSING  /  01","CONTROL  /  F10"};
    const float dir[]={up,up,right,left,down,up,left,left,up,up,up,up};
    constexpr int other[]={1,2,2,7,10,11,12};
    constexpr float turn[]={-.48f,up,-1.04f,-.68f,-.75f,-.75f,left};
    const int k=id>=121?other[id-121]:id-6;
    Print a(672,192,black);
    a.rect(0,0,171,192,(k==2 || k==5 || k==10)?green:k==8?blue:orange);
    a.arrow(86,95,134,id>=121?turn[id-121]:dir[k],ivory);
    a.type(193,37,61,names[k],ivory,450,false,1);
    a.type(197,134,18,lower[k],paper,444,true);
    return a.finish(id);
}

// The two flaps of each digit are separate. The painted dots read in
// blackout, even when a letter is on the turn and the next train is held.
Sheet departures(int id){
    bool bus=id==21;
    Print a(624,396,black);
    a.rect(0,0,624,63,paper);
    a.emblem(12,13,36,black);
    a.type(64,17,30,bus?"South buses":"Departures",black,340,false,1);
    a.type(482,20,24,"19  40",black,118,true,1);
    a.type(17,73,11,"DUE",light);a.type(139,73,11,"DESTINATION",light);
    a.type(393,73,11,"SERVICE",light);a.type(545,73,11,bus?"STAND":"TRACK",light);
    const char* train[]={"WAYFIELD","TOWER BANK","COUNTY RD","NORTH CUT","WEST PIER","WAYFIELD"};
    const char* places[]={"SOUTH END","NORTH STEPS","OUTPATIENTS","HEAT WORKS","SOUTH END","MARKET"};
    for(int row=0;row<6;row++){
        int y=93+row*49;
        string time=string(row<3?"19 ":"20 ")+array<string,6>{"42","47","56","04","17","41"}[row];
        string dest=bus?places[row]:train[row];
        string status=row==0?"HELD":row==2?"CLOSED":"------";
        string line=time+" "+dest+string(12-dest.size(),' ')+status+"  0"+to_string(bus?4+row%2:1+row%3);
        for(int i=0;i<int(line.size());i++){
            int x=12+i*21;
            a.rect(x,y,19,44,soot);
            a.rect(x,y+1,19,2,grey);
            Ink c=i<5 || i>23?paper:row==0 || row==2?ochre:ivory;
            a.type(x+2,y+11,21,string(1,line[i]),c,18,true,1);
            a.rect(x,y+20,19,2,black);
        }
    }
    return a.finish(id);
}
Sheet signal(int id){
    bool power=id==23;
    Print a(672,360,power?paper:0x132329);
    auto ink=power?black:light;
    a.type(19,19,26,power?"Feed and return":"Highcross  /  Control",ink,472,false,1);
    a.type(554,21,17,power?"P 02":"H 04",power?red:ochre,96,true);
    a.rect(21,63,630,2,ink);
    for(int i=0;i<14;i++)for(int j=0;j<5;j++)a.disc(26+i*47,87+j*45,1.4f,steel);
    for(int i=0;i<3;i++){
        int y=119+i*53,turn=135+i*52;
        Ink c=power?(i==0?red:green):(i==1?mint:paper);
        a.line(24,y,625,y,5,c);
        a.line(turn,y,turn+46,y-34,5,c);
        a.line(turn+46,y-34,422-i*29,y-34,5,c);
        a.line(422-i*29,y-34,462-i*29,y,5,c);
        for(int j=0;j<6;j++){
            int x=51+j*107;
            a.disc(x,y,8,black);a.disc(x,y,4.6f,i==1?orange:mint);
            a.type(x-16,y+14,9,to_string(11+j+i*10),ink,50,true);
        }
        a.rect(572,y-9,72,19,c);
        a.type(577,y-4,9,"0"+to_string(i+1),black,46,true);
    }
    a.line(32,274,642,274,2,ink);
    for(int j=0;j<6;j++){
        a.type(30+j*106,289,11,power?"VALVE":"ROUTE",ink,78,true);
        for(int i=0;i<4;i++)a.rect(31+j*106+i*20,310,16,22,i==j%4?orange:steel);
    }
    return a.finish(id);
}
Sheet machine(int id){
    Ink bg=id==20?0x082A28:0x12202D, fg=id==20?mint:id==22?cyan:ochre;
    Print a(480,344,bg);
    a.type(20,17,22,id==20?"06    FARE":id==22?"RX    01":"METER    83",fg,325,true);
    a.type(386,17,14,"14/12",fg,80,true);
    for(int x=23;x<463;x+=25)a.rect(x,65,1,175,soot);
    for(int y=65;y<240;y+=22)a.rect(23,y,440,1,soot);
    if(id==20) {
        a.type(51,91,46,"SINGLE",fg,330,true);
        a.type(51,163,21,"INSERT COINS",fg,396,true);
        for(int i=0;i<5;++i)a.disc(70+i*66,220,8,fg);
    } else {
        float y=151;
        for(int x=26;x<455;x++){
            float t=float((x+27)%99)/99.f;
            float v=151+11*sinf(x*.13f)+7*sinf(x*.075f);
            if(id==22)v-=60*expf(-powf((t-.3f)*21,2))+25*expf(-powf((t-.69f)*11,2));
            a.line(x-1,y,x,v,3,fg);y=v;
        }
    }
    a.rect(20,267,440,52,fg);
    a.type(33,282,19,id==20?"HC  /  WEST":id==22?"PULSE   72":"TEST   025",bg,399,true,1);
    for(int j=1;j<344;j+=3)a.rect(0,j,480,.7f,bg);
    return a.finish(id);
}
Sheet poster(int id){
    int k=id-24;
    const char *title[]={"Night line","Warm homes","Time to give","South shop","Record fair","Rent book",
        "End of shift","City plan"};
    const char *sub[]={"LAST SERVICE   23 48","WINTER TARIFF   1991","BLOOD UNIT   /   B01","TRADING   06 - 14",
        "SAT   16 NOV   /   E10","TENANTS   /   A01","ISOLATE BEFORE REPAIR","SURVEY OFFICE   /   C03"};
    Ink back[]={blue,orange,paper,ochre,black,paper,soot,green};
    Ink front[]={ivory,black,red,green,cyan,blue,ochre,ivory};
    Ink ground=back[k],pigment=front[k];
    Print a(384,536,ground);
    a.emblem(22,17,28,pigment);
    a.type(66,24,12,"HIGHCROSS   /   METROPOLITAN",pigment,302,true);
    a.rect(21,57,342,3,pigment);
    switch(k){
    case 0:
        a.disc(252,162,86,orange);
        for(int i=0;i<10;i++)a.line(0,203+17*i,392,96+8*i,8,pigment);
        a.rect(0,323,384,48,ground);
        break;
    case 1:
        for(int i=0;i<6;i++){
            a.line(33+i*58,353,33+i*58,213,22,black);
            a.line(33+i*58,215,70+i*58,170,22,black);
            a.line(70+i*58,175,70+i*58,89,22,ivory);
        }
        break;
    case 2:
        a.disc(193,223,133,red);a.rect(168,131,50,181,paper);a.rect(102,197,182,48,paper);
        break;
    case 3:
        for(int i=0;i<3;i++)for(int j=0;j<2;j++){
            int x=75+116*i,y=151+j*122;
            a.disc(x,y,53,(j+i)%2?red:pigment);
            a.line(x,y-36,x+20,y-66,16,black);
        }
        break;
    case 4:
        for(int i=0;i<12;i++)a.disc(158+i*11,222,142-11*i,i%2?ground:pigment);
        a.disc(289,221,26,red);
        break;
    case 5:
        for(int i=0;i<5;i++)for(int j=0;j<7;j++)
            a.rect(19+i*71,91+j*39,64,32,j==4 && i==1?orange:pigment);
        break;
    case 6:
        for(int i=0;i<3;i++)
            for(int j=0;j<4;j++)a.arrow(59+j*92,127+i*95,97,up+.79f,i==1?red:ochre);
        break;
    case 7:
        for(int i=0;i<9;i++){
            float x=23+39*i;
            a.rect(x,94,33,235-13*(i%3),pigment);
            a.line(x,329-13*(i%3),x+24,352-13*(i%3),5,orange);
        }
        break;
    }
    a.type(17,390,46,title[k],pigment,351,false,1);
    a.rect(20,467,344,3,pigment);
    a.type(20,485,15,sub[k],pigment,347,true);
    return a.finish(id);
}
Sheet service(int id){
    const char *names[]={"Telephone","Tickets","District heat","Fire main","Clinic","Staff only","Lift  02","Stores",
        "Caution","Inspection","Video","Laundry","Post","Signal","First aid","Stand  06"};
    const char *issue[]={"LOCAL  /  TRUNK","COINS  /  RETURN","FEED   85 C","KEEP CLEAR","BLOOD BANK","AUTHORISED PERSONNEL",
        "CAPACITY   8","DELIVERIES","415 V   50 HZ","14  NOV  91","HIRE  /  RETURN","COIN  /  WASH","LAST PICKUP  17 40",
        "CABINET  07","EMERGENCY","SOUTHBOUND"};
    int k=id-32;
    auto stock=(k==3 || k==14)?red:k==8?ochre:k==5?orange:k==0||k==4?green:paper;
    auto ink=stock==red||stock==green?ivory:black;
    Print a(480,233,stock);
    a.rect(18,17,442,4,ink);
    a.emblem(18,36,38,ink);
    a.type(75,47,13,"HC  /  SERVICES     1983   "+to_string(21+k),ink,390,true);
    a.type(13,99,53,names[k],ink,450,false,1);
    a.rect(18,172,442,4,ink);
    a.type(20,192,14,issue[k],ink,315,true);
    a.serial(366,193,k,ink);
    return a.finish(id);
}
// The finish sheets repeat at integer multiples of a structural bay.
// R holds albedo, G marks seams or oxidation and B is glaze reflectance.
float noise(int x,int y,int nx,int ny,int salt){
    float u=x*float(nx)/edge,v=y*float(ny)/edge;
    int i=int(u),j=int(v);u-=i;v-=j;
    u=u*u*(3-2*u);v=v*v*(3-2*v);
    auto sample=[&](int a,int b){return float(hashXY(a%nx,b%ny,salt)&255)/255.f;};
    float a=sample(i,j),b=sample(i,j+1);
    return a+(sample(i+1,j)-a)*u+v*(b-a+(sample(i+1,j+1)-b-sample(i+1,j)+a)*u);
}
Sheet finish(int id){
    Sheet a;
    for(int y=0;y<edge;y++)for(int x=0;x<edge;x++){
        auto n=hashXY(x,y,id);
        float grit=int((n>>5)%21)-10;
        float chalk=noise(x,y,8,8,id)-.5f;
        float drip=max(0.f,noise(x,y,64,4,id+4)-.57f);
        float v=179+grit+21*chalk,oxy=0,gloss=35;
        int u=x%96,t=y%96;
        switch(id){
        case 48: // Six-lift shuttered concrete, dark tie holes and seams.
            v+=26*(noise(x,y,32,6,1)-.5f)-143*drip;
            if(x%192<2||y%64<2)v-=81;
            if(x%192==3||y%64==4)v+=39;
            if(y%16==0)v-=11;
            if(hypotf(u-48.f,y%64-31.f)<3.7f)v-=102;
            if(hypotf(u-48.f,y%64-34.f)<2.3f)v+=55;
            if(n%9==1)v-=28;
            oxy=drip*96;break;
        case 49: // Cream glazed subway brick with a staggered stretcher bond.
            u=(x+24*((y/24)%2))%48;t=y%24;
            v+=23+int(hashXY((x+24*((y/24)%2))/48,y/24,id)%30)-15;
            gloss=183+60*chalk;
            if(u<2||t<2){v=88+grit;gloss=8;oxy=41;}
            if(u==3||t==3)v+=30;
            if(u==46||t==22)v-=29;
            if(n%976==9){v*=.43f;oxy=170;}
            break;
        case 50: // Aluminium cladding.
            v+=14+33*cosf(float(x%16)*.392699f)-75*drip;
            if(x%16<3)v-=67;
            if(t<3)v-=82;
            if(t==4)v+=36;
            if((t==8||t==9)&&x%32<3)v-=84;
            gloss=141-120*drip;oxy=114*drip;break;
        case 51: // Large split pavers with patched corners.
            v+=int(hashXY(x/96,y/96,id)%28)-16;
            if(u<2||t<2)v-=75;
            if(u==3||t==3)v+=31;
            if(n%7==0)v-=34;
            if((u+t<14)&&noise(x,y,34,34,id)>.49f){v-=55;oxy=66;}
            gloss=64+87*chalk;break;
        case 52: // Truncated domes, each throwing a two-tone crescent.
            u=x%24;t=y%24;
            if(hypotf(u-14,t-14)<8)v=76;
            if(hypotf(u-12,t-12)<8)v=213+grit;
            if(hypotf(u-10,t-10)<6)v=247;
            if(x%96<1||y%96<1)v=90;
            gloss=123;break;
        case 53: // Hospital terrazzo aggregate.
            v+=14;gloss=163;
            if(u==0||t==0)v=95;
            if(u==2||t==2)v=227;
            if(noise(x,y,136,136,id+4)>.71f)v-=64;
            if(noise(x,y,99,99,id+6)>.68f)v+=49;
            break;
        case 54: // Wired, smoked safety glass. Dot-matrix inner screen.
            v=128+noise(x,y,2,8,id)*63+grit-85*drip;
            if((x+y)%24<1||(x-y+384)%24<1)v*=.64f;
            if((x%6==0)&&(y%6==0))v*=.8f;
            gloss=221;break;
        case 83: { // Faded screen-printed paper, half-drop lozenge repeat.
            float x0=(u-48)*.020833f,y0=(t-48)*.020833f;
            float r=abs(x0)+abs(y0);
            r=min(r,2.f-r);
            v=182+24*chalk+grit*.69f;
            if(r<.17f)oxy=96;
            if(r>.28f&&r<.38f){v-=14;oxy=131;}
            if(r>.455f&&r<.49f){v-=32;oxy=187;}
            if(r>.84f)oxy=43;
            if(x%192<1)v-=11;
            v-=22*noise(x,y,11,18,34);
            gloss=7;
            break;
        }
        case 84: { // Timber strips and recessed shadow line.
            float stripe=(x%32)/32.f;
            v+=14*sinf(74*stripe+noise(x,y,34,3,52)*9);
            v+=int(hashXY(x/32,0,77)%36)-18;
            if(x%32<2)v-=88;
            if(x%32==2)v+=32;
            if(x%32==30)v-=24;
            gloss=99-52*drip;
            break;
        }
        case 85: // Painted plaster. No shutter marks or metal tie holes indoors.
            v=189+grit*.76f+chalk*33.f-31*drip+16*noise(x,y,84,84,id+2);
            if(n%243<2)v-=31;
            gloss=27;
            break;
        case 86: { // A woven cover in two weights of thread.
            int pick=(x+2*y)%8;
            bool course=y%6<3;
            v=179+grit*1.48f+21*chalk;
            v+=((pick<4)==course)?19:-24;
            v-=x%32==0?32:0;
            if(y%48<3)oxy=84;
            gloss=12;
            break;
        }
        case 55: // Acoustic baffles between the luminaire trays.
            v+=22;gloss=8;
            if(u<3||t<3)v=66;
            else if(u==4||t==4)v=233;
            else if(hypotf(u%8-4,t%8-4)<1.62f)v-=105;
            break;
        }
        int p=(y*edge+x)*3;
        a[p]=byteOf(v);a[p+1]=byteOf(oxy);a[p+2]=byteOf(gloss);
    }
    return a;
}
// The final sheet holds a single street plate. In its three unused strips
// print high-density detail for the filing carriages, household shelves
// and the postal rail cages. The mesh provides shelf depth and shadows.
void stockRoom(Print &a) {
    constexpr Ink cloth[]={0x784033,0xEBBD60,0xE0D799,0xAF4739,0x426A70,0x34506A,0xCF6E36,0xA4A68D};
    for(int k=0;k<2;k++){
        const int y=96+k*96;
        a.rect(0,y,384,96,black);
        for(int x=3,j=0;x<365;j++){
            const auto v=hashXY(x,j,1991+k);
            const float w=k?7+v%17:18+v%4;
            const int h=k?50+(v>>8)%36:79+(v>>7)%8;
            if(x+w>382)break;
            const int top=y+91-h;
            Ink fabric=k?cloth[(v>>6)%8]:mix(j<5?blue:j<11?grey:green,paper,(v>>9)%65);
            a.rect(x,top,w,h,fabric);
            a.rect(x,top,1,h,mix(fabric,ivory,94));
            a.rect(x+w-2,top,2,h,mix(fabric,black,111));
            a.rect(x+2,top+2,w-4,1,light);
            if(k){
                a.rect(x+2,top+7,w-4,1,ochre);
                a.rect(x+2,top+10,w-4,1,ochre);
                for(int i=0;i<3;i++)a.rect(x+w*.42f,top+16+i*5,2,4,ivory);
                if(j%4<2)a.rect(x+2,y+79,w-4,6,paper);
            }else{
                a.rect(x+2,top+7,w-4,41,paper);
                a.rect(x+2,top+7,w-4,6,j%6?ochre:red);
                a.type(x+4,top+17,8,to_string(j+1),black,w-7,true);
                for(int i=0;i<3;i++)a.rect(x+4,top+30+4*i,w-8,1,grey);
                a.disc(x+w*.5f,y+72,5,light);
                a.disc(x+w*.5f,y+72,3.8f,black);
            }
            x+=int(w)+1+(v%9==1?8:0);
        }
        a.rect(0,y+91,384,2,mix(black,steel,77));
    }
    a.rect(0,288,384,96,paper);
    a.rect(0,288,79,96,orange);
    a.emblem(13,304,49,black);
    a.type(93,299,38,"Internal post",black,274,false,1);
    a.rect(95,345,271,3,black);
    a.type(95,356,13,"H  /  PROPERTY OF THE DISTRICT",black,270,true);
}
// The plate is never lit from within. The address is legible even
// when the office is shut. White sector codes sit on a full bleed tab.
Sheet tenancies(int page,istream &directory) {
    Print a(384,384,black);
    for(int row=0;row<4;row++) {
        const int number=page*4+row;
        if(number>=105)break;
        string key,title,details;
        if(!getline(directory,key,'\t')||!getline(directory,title,'\t')||!getline(directory,details)
            ||key.size()!=3 || key[0]<'A'||key[0]>'F'||title.empty()||details.empty())
            throw runtime_error("Invalid Highcross directory entry "+to_string(number));
        int k=key[0]-'A',top=row*96;
        const auto base=k==2 || k==3 ? soot : paper;
        const auto type=base==soot ? ivory : black;
        const auto tab=k==0 || k==4 ? black : ivory;
        a.rect(0,top,384,96,base);
        a.rect(0,top,88,96,colours[k]);
        a.emblem(9,top+10,12,tab);
        a.type(28,top+13,7,"HIGHCROSS",tab,55,true);
        a.type(7,top+34,37,key,tab,74,false,1);
        a.rect(10,top+77,69,3,tab);
        a.type(99,top+16,31,title,type,276,false,1);
        a.rect(100,top+56,272,2,type);
        a.type(101,top+70,11,details,type,270,true);
    }
    if(page==26)stockRoom(a);
    return a.finish(56+page);
}

// Two-colour window vinyls. The public type grid stays fixed, the mark
// and the ink belong to the tenant. These panels use reflected light.
Sheet street(int id) {
    struct Plate { const char *title, *small; Ink stock,type,mark; };
    static constexpr Plate run[]={
        {"Fruit","E 01    /    STALLS   01-14",ochre,black,red},
        {"Fish","ICE    /    WHOLESALE",blue,ivory,cyan},
        {"Milk","DAIRY    /    FRESH DAILY",paper,blue,orange},
        {"Coffee","HOT FOOD    /    ALL DAY",0xA52D22,ivory,ochre},
        {"Video","VHS   /   BETA   /   HI-FI",0x322356,ivory,0xFF537B},
        {"Wash","SELF SERVICE    /    40 MIN",0x76D9D2,black,blue},
        {"Books","NEW   /   USED   /   REPAIRS",orange,black,ivory},
        {"Radio","SALES    /    SERVICE",0x243441,ivory,orange},
        {"Chemist","PRESCRIPTIONS",green,ivory,mint},
        {"Flowers","CUT    /    ARRANGEMENTS",0xF9B98C,black,red},
        {"Print","COPIES    /    PHOTO",ivory,black,0xE74731},
        {"Games","COIN    /    VIDEO",black,ivory,0xF5CC3D},
        {"Live steam","ISOLATE BEFORE WORK",ochre,black,red},
        {"Deliveries","KEEP ACCESS CLEAR",soot,ivory,ochre},
        {"Fire point","DO NOT OBSTRUCT",red,ivory,ivory},
        {"Post","LETTERS    /    PARCELS",0xB63528,ivory,ochre},
    };
    static_assert(sizeof(run)/sizeof(*run)==103-87);
    const int i=id-87;
    const auto &[title,small,bg,ink,accent]=run[i];
    Print a(480,432,bg);
    a.rect(26,24,428,4,ink);
    a.type(26,47,16,small,ink,394,true);
    a.rect(423,46,31,19,ink);
    a.type(18,309,70,title,ink,442,false,1);
    a.rect(26,403,428,4,ink);
    switch(i) {
        case 0:{
            for(int j=0;j<3;j++){
                const float x=136+j*104.f;
                a.disc(x,211,66,j==1?ivory:accent);
                a.line(x,148,x+18,101,10,ink);
                a.disc(x+28,124,24,ink);
                a.rect(x+18,124,36,24,bg);
                a.disc(x-23,183,9,bg);
            }break;
        }
        case 1: {
            for(int j=0;j<3;j++){
                Ink c=j==0?ink:accent;
                float y=125+57*j;
                float x=j==1?134:100;
                for(int n=-26;n<=26;n++){
                    float t=abs(n)/27.f, w=206*sqrtf(1-t*t);
                    a.rect(x+102-w*.5f,y+n,w,1,c);
                    a.rect(x+177+t*61,y+n,67-t*59,1,c);
                }
                a.disc(x+43,y-5,6,bg);
            }break;
        }
        case 2: {
            a.disc(264,183,91,accent);
            for(int y=194;y<280;y+=11)a.rect(161,y,212,5,bg);
            a.disc(170,177,50,ink);
            a.rect(120,177,100,96,ink);a.rect(142,99,56,83,ink);
            a.rect(138,86,64,12,ink);
            a.rect(120,190,100,52,bg);a.emblem(140,198,37,ink);
            break;
        }
        case 3:{
            a.disc(332,199,42,ink);a.disc(332,199,25,bg);
            a.rect(124,163,191,75,ink);
            a.rect(149,229,141,22,ink);a.rect(91,261,288,12,accent);
            for(int j=0;j<3;j++){
                float x=167+j*48;
                a.line(x,148,x+24,119,12,accent);
                a.line(x+23,125,x+16,87,12,accent);
            }break;
        }
        case 4:{
            for(int j=0;j<5;j++){
                float x=122+j*39;
                Ink c=j==4?cyan:j==3?ink:accent;
                a.line(x,93,x+91,181,23,c);a.line(x+91,166,x,261,23,c);
            }
            for(int j=199;j<268;j+=8)a.rect(89,j,311,3,bg);
            break;
        }
        case 5:{
            for(float x:{129.f,240.f,351.f}){
                a.rect(x-53,104,106,154,ink);a.rect(x-38,116,46,10,bg);
                a.disc(x+29,122,6,accent);
                a.disc(x,192,44,bg);a.disc(x,197,36,accent);
                a.line(x-35,185,x+35,211,8,bg);
            }
            break;
        }
        case 6: {
            for(int j=0;j<5;j++){
                float y=100+j*32;
                Ink c=j==4?ink:accent;
                a.line(79,y,241,y+45,22,c);
                a.line(236,y+45,398,y,22,c);
            }break;
        }
        case 7:{
            for(int j=0;j<23;j++){
                float t=sinf((j+1)*.348f),h=31+64*t*t;
                a.rect(81+j*13.8f,178-h,9,2*h,(j%5==0 || j==7)?ink:accent);
            }break;
        }
        case 8:{
            a.rect(137,149,206,68,accent);a.rect(206,82,68,202,accent);
            a.rect(154,163,172,39,bg);a.rect(221,97,38,171,bg);
            a.disc(240,182,23,ink);
            break;
        }
        case 9:{
            for(int j=0;j<8;j++){
                const float ang=j*.785398f;
                a.disc(240+65*cosf(ang),181+65*sinf(ang),35,j%2?accent:ink);
            }
            a.disc(240,181,44,bg);a.disc(240,181,32,ink);
            break;
        }
        case 10:{
            for(int j=0;j<6;j++) {
                const Ink plates[]={ochre,red,0xCC3073,blue,green,black};
                a.rect(94+j*49,104,46,133,plates[j]);a.disc(117+j*49,250,12,plates[j]);
            }break;
        }
        case 11:{
            const int mask[]={31,17,17,31,4,4,4,31};
            for(int j=0;j<8;j++)for(int col=0;col<5;col++)
                if(mask[j]&(16>>col))a.rect(184+col*23,89+j*23,20,20,j<4?accent:cyan);
            for(int j=0;j<3;j++)for(int side:{-1,1})a.rect(230+side*(97+j*24),152,18,18,ink);
            break;
        }
        case 12:{
            for(int j=0;j<3;j++){
                float x=137+j*86;
                a.line(x,234,x+39,169,28,ink);a.line(x+39,180,x,109,28,ink);
            }
            a.rect(78,251,307,19,ink);a.rect(260,251,125,19,accent);break;
        }
        case 13:{
            a.rect(89,101,184,111,ink);a.rect(283,132,63,81,accent);a.rect(308,171,61,42,accent);
            for(float x:{143.f,301.f}){a.disc(x,227,33,bg);a.disc(x,227,26,ink);a.disc(x,227,9,bg);}
            break;
        }
        case 14:{
            a.disc(240,185,88,ink);a.disc(240,185,68,bg);a.disc(240,185,34,ink);
            a.rect(230,175,20,20,bg);
            a.rect(318,175,65,20,ink);break;
        }
        default:{
            a.rect(106,102,267,158,ink);
            a.line(104,109,238,210,14,bg);a.line(241,210,378,109,14,bg);
            a.rect(109,247,261,8,accent);break;
        }
    }
    return a.finish(id);
}

// A plain enamel location marker. Only the live projector between the
// posts tells a runner whether this particular return is available.
Sheet wayOut(int id){
    constexpr const char *places[]={"Boiler Steps","Ambulance Ramp","South Turnstile","Ash Siding"};
    constexpr const char *uses[]={"WEST  /  DISTRICT STEAM","NORTH  /  TRANSFER BAY",
                                  "SOUTH  /  STAFF ACCESS","EAST  /  CINDER YARD"};
    const int p=(id-103)%4;
    Print a(768,192,paper);
    a.rect(0,0,182,192,green);
    a.arrow(91,96,132,id<107?left:right,ivory);
    a.type(209,28,66,places[p],black,534,false,1);
    a.rect(212,115,531,4,black);
    a.type(212,140,19,"EXIT 0"+to_string(1+p)+"   /   "+uses[p],black,469,true);
    a.emblem(715,138,23,green);
    return a.finish(id);
}

Sheet route(int id){
    constexpr const char *stop[]={"North Steps","Infirmary","Civic Offices","West buses","Station Avenue"};
    int pos=(id-111)%5;
    if(id<116){
        Print a(480,233,paper);
        a.rect(0,0,480,49,black);
        a.type(15,12,23,"NIGHT BUS  /  ROUTE 06",ivory,426,true,1);
        a.type(10,76,118,"0"+to_string(pos+1),black,168,false,1);
        a.rect(204,72,246,9,orange);
        a.type(202,106,36,stop[pos],black,253,false,1);
        a.type(204,176,18,"HIGHCROSS",black,238,true);
        return a.finish(id);
    }
    Print a(624,396,paper);
    a.rect(0,0,624,79,black);
    a.emblem(16,16,40,ivory);
    a.type(84,17,38,"Night line",ivory,331,false,1);
    a.type(512,17,44,"06",ochre,92,false,1);
    a.type(20,101,17,"ROUTE MAP     /     1991",black,323,true);
    a.type(424,101,17,"23 48   LAST",black,176,true);
    for(int i=0;i<5;i++){
        float x=65+123*i,y=204+(i>2?42:0);
        if(i<4)a.line(x,y,x+123,y+(i==2?42:0),13,black);
        a.disc(x,y,16,black);a.disc(x,y,9,i==pos?orange:paper);
        a.type(x-39,y+36,15,stop[i],black,98,false,1);
        a.type(x-10,y-52,18,"0"+to_string(1+i),black,40,true);
        if(i==pos){a.rect(x-28,y+63,56,6,orange);a.disc(x,y,10,orange);}
    }
    a.rect(20,329,583,4,black);
    a.disc(35,363,12,orange);
    a.type(61,352,18,"You are here    /    "+string(stop[pos]),black,518,false,1);
    return a.finish(id);
}

#include "highcross-posters.hpp"

Sheet draw(int i){
    if(i<6)return precinct(i);
    if(i<18)return direction(i);
    if(i==18||i==21)return departures(i);
    if(i==19||i==23)return signal(i);
    if(i<24)return machine(i);
    if(i<32)return poster(i);
    if(i<48)return service(i);
    return finish(i);
}
}
int main(int argc,char**argv){
    if(argc!=4)return 1;
    ifstream directory(argv[3]);
    if(!directory)throw runtime_error("Missing Highcross directory");
    auto dir=string(argv[1])+"/";
    if(FT_Init_FreeType(&library)||FT_New_Face(library,(dir+"Inter-SemiBold.ttf").c_str(),0,&text)
       ||FT_New_Face(library,(dir+"OverpassMono-Bold.ttf").c_str(),0,&mono))
        throw runtime_error("Cannot open district fonts");
    auto f=gzopen(argv[2],"wb6");
    if(!f)throw runtime_error("Cannot start print run");
    for(int id=0;id<dc::hcPrints::count;id++){
        static_assert(dc::hcPrints::count<=256-20,"The first 20 wall layers are shared");
        auto page=id<56?draw(id):id<83?tenancies(id-56,directory):id<87?finish(id):id<103?street(id):
                  id<111?wayOut(id):id<121?route(id):id<128?direction(id):localPress(id);
        if(gzwrite(f,page.data(),page.size())!=int(page.size()))throw runtime_error("Incomplete print");
    }
    if(directory.peek()!=EOF)throw runtime_error("Highcross directory exceeds print allocation");
    FT_Done_Face(text);FT_Done_Face(mono);FT_Done_FreeType(library);
    return gzclose(f)==Z_OK?0:1;
}
