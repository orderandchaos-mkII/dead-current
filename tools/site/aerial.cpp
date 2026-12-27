// Full-resolution plan and aerial tiles for the Field Atlas.
#include "../districts/overhead.hpp"
#include <filesystem>
#include <webp/encode.h>
namespace fs=std::filesystem;
namespace {
vector<RGB> photo(W*H),plan(W*H);
float noise(unsigned x,unsigned y){
    unsigned n=0xe8723b17u*x^(y*0x1217cdadu);
    n=(n^(n>>15))*0x7feb352du;
    return (n>>8)/16777216.f;
}
Colour ink(int x,int y,const Pixel &p,const array<float,4> &m,float sun,float grain,float fine,float edge,float cavity){
    const float luminance=tone(p.c);
    Colour col;
    constexpr Colour outline{16,19,29};
    if(p.access!=Access::none){
        // Ink the real vents, parapets and clerestories. The three washes
        // communicate how much of each block can be entered.
        Colour paper=p.access==Access::interior?Colour{237,128,106}:
            p.access==Access::foyer?Colour{139,186,161}:Colour{189,170,149};
        col=paper*(.87f+.33f*min(.67f,luminance));
        if(luminance>.28f)col=mix(col,{249,223,173},min(.57f,luminance-.2f));
        if(p.m==1)col=mix(col,unpack(p.c)*1.72f,.62f);
    }else if(p.m==2){
        float slope=clamp((height(x-4,y-4)-height(x+4,y+4))*.13f,-.09f,.09f);
        float hill=clamp(p.h/12.f,0.f,1.f);
        col=mix({47,64,58},{93,107,79},hill+.09f)*(1+slope+fine*.078f);
        float contour=abs(p.h*.8f-round(p.h*.8f));
        if(p.h>.06f && contour<.048f)col=mix(col,{184,162,103},.29f*(1-contour/.048f));
        col=mix(col,{162,138,97},m[2]);
        col=mix(col,{120,116,111},m[3]);
        col=mix(col,{79,79,92},m[1]);
        float rim=max({m[1]*(1-m[1]),m[3]*(1-m[3]),m[2]*(1-m[2])*.7f});
        col=col*(1-.99f*rim);
    }else if(p.m==6){
        const bool rim=world[max(0,y-2)*W+x].m!=6 || world[min(H-1,y+2)*W+x].m!=6 ||
                       world[y*W+max(x-2,0)].m!=6 || world[y*W+min(W-1,x+2)].m!=6;
        col=rim?Colour{68,124,139}:Colour{13,45,65}*(.95f+.2f*noise(x/23,y/2));
    }else if(p.group==Family::crown || p.group==Family::verge || p.m==4){
        col=mix({23,47,42},{78,110,76},min(1.f,.085f+1.7f*luminance+fine*.1f));
    }else if(p.group==Family::fence || p.group==Family::boundary){
        col=mix({152,131,109},{235,204,154},luminance);
    }else if(p.group==Family::line){
        col={28,25,30};
    }else if(p.group==Family::road || p.group==Family::crossing){
        col=mix({84,80,85},{223,196,153},min(1.f,luminance*1.27f));
    }else{
        col=mix({88,80,76},{213,184,126},min(1.f,luminance*1.28f));
        col=mix(col,unpack(p.c)*1.63f,.44f);
        if(p.m==1)col=mix(col,unpack(p.c)*1.86f,.68f);
    }
    float dim=.62f+sun*.38f;
    col=col*(dim+grain*.067f);
    float line=0;
    for(auto [dx,dy]:array<pair<int,int>,4>{{{1,0},{0,1},{-1,0},{0,-1}}}){
        const Pixel &q=world[clamp(y+dy,0,H-1)*W+clamp(x+dx,0,W-1)];
        float contrast=abs(luminance-tone(q.c));
        if(p.access!=q.access)line=max(line,.98f);
        else if(p.access!=Access::none || p.group==Family::road)line=max(line,min(.79f,contrast*1.94f));
        if(p.group!=q.group && (q.group==Family::fence||p.group==Family::fence))line=max(line,.55f);
    }
    float relief=clamp(max(.92f*edge,.73f*cavity)-.024f,0.f,.92f);
    return mix(col,outline,max(line,relief));
}
void print(){
    // Sun from the upper left. Carry the horizon a row at a time. Two
    // adjacent traces give a small penumbra on a crane or a tree crown.
    vector<float> skyline(W+2,-100),prev=skyline;
    for(int y=0;y<H;y++){
        for(int x=0;x<W;x++){
            int pos=y*W+x;
            if(!inside[pos]){
                skyline[x+1]=-100;
                photo[pos]={11,20,26};
                plan[pos]=(x+y)%72<3 ? RGB{24,37,43}:RGB{14,25,31};
                continue;
            }
            const auto &p=world[pos];
            if(p.h<-30)throw runtime_error("Empty pixels");
            float shadow=max(prev[x]-1.39f/scale,prev[x+1]-1.85f/scale);
            skyline[x+1]=max(p.h,shadow);
            const float sun=1.f-.49f*clamp((shadow-p.h)*1.8f,0.f,1.f);
            const float grain=noise(x,y)-.5f,fine=noise(x/3,y/3)-.5f;
            Colour col=unpack(p.c);
            const auto m=pavement(x,y);
            float ao=.71f+.29f*m[0];
            if(p.m==2){
                const float slope=height(x-4,y-4)-height(x+4,y+4);
                float hill=clamp(p.h/11,0.f,1.f);
                col=mix({41,75,67},{118,136,86},hill*.8f+.13f);
                col=col*(1+slope*.137f+fine*.11f);
                col=mix(col,{161,133,96},m[2]);
                col=mix(col,{138,136,136},m[3]);
                col=mix(col,{74,77,90},m[1]);
            }else if(p.m==6){
                col=Colour{16,63,85}*(.92f+noise(x/11,y/2)*.22f);
            }else if(p.m==1){
                col=col*1.54f;
            }else if(p.m==4){
                col=mix(col,{43,92,61},.42f);
            }else{
                // Lift the shadow side of felt roofs without washing out
                // the bright ventilators and rails along the ridge.
                float roof=clamp(p.h*.232f,0.f,1.f);
                col=col*(.93f+.125f*roof)+Colour{31,32,35}*roof;
                ao=1;
            }
            float edge=0,cavity=0;
            for(int k:{-1,1}){
                edge=max({edge,p.h-height(x+k,y),p.h-height(x,y+k)});
                cavity+=max({0.f,height(x+k*3,y)-p.h,height(x,y+k*3)-p.h});
            }
            col=col*(p.m==1?1:ao*sun);
            col=col*(1.f-.38f*min(1.f,edge*1.26f))*(1.f-.19f*min(1.f,cavity));
            col=col+Colour{9,12,20}*(1.21f-sun*.7f+grain*.55f);
            photo[pos]=pack(col);
            plan[pos]=pack(ink(x,y,p,m,sun,grain,fine,edge,cavity));
        }
        swap(skyline,prev);
    }
}
void save(const vector<RGB> &plate,const fs::path &file,int x,int y,int step){
    const int w=W/4,h=H/4;
    vector<RGB> chips(w*h);
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        Colour sum{};
        for(int dy=0;dy<step;dy++)for(int dx=0;dx<step;dx++)
            sum=sum+unpack(plate[(y+j*step+dy)*W+x+i*step+dx]);
        chips[j*w+i]=pack(sum*(1.f/(step*step)));
    }
    Byte *buf=nullptr;
    size_t len=WebPEncodeRGB(reinterpret_cast<Byte*>(chips.data()),w,h,3*w,step==1?88:91,&buf);
    ofstream f(file,ios::binary);
    if(!len||!f.write(reinterpret_cast<char*>(buf),len))throw runtime_error("Plate export failed");
    WebPFree(buf);
}
}
int main(int argc,char **argv){
    if(argc!=4)return 1;
    fs::path dir=argv[2];
    fs::create_directories(dir);
    survey(argv[1],argv[3]);
    print();
    for(bool paper:{false,true}){
        const std::string name=std::string(argv[3])+(paper?"-plan":"-air");
        const auto &plate=paper?plan:photo;
        save(plate,dir/(name+".webp"),0,0,4);
        for(int i=0;i<4;i++)for(int j=0;j<4;j++)
            save(plate,dir/(name+"-"+std::to_string(i)+std::to_string(j)+".webp"),i*W/4,j*H/4,1);
    }
}
