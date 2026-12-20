// Orthographic plate from the game's packed 16-byte district stream.
// No camera frustum or fog cut. This is an offline render for the atlas.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <webp/encode.h>
#include <zlib.h>
namespace fs=std::filesystem;
namespace {
using namespace std;
using Byte=unsigned char;
constexpr int scale=12, W=288*scale,H=416*scale;
struct Colour {
    float r,g,b;
    Colour operator*(float v)const{return {r*v,g*v,b*v};}
    Colour operator+(Colour v)const{return {r+v.r,g+v.g,b+v.b};}
};
struct RGB {Byte r,g,b;};
Byte clip(float a){return Byte(clamp(a,0.f,255.f));}
RGB pack(Colour c){return {clip(c.r),clip(c.g),clip(c.b)};}
Colour unpack(RGB c){return {float(c.r),float(c.g),float(c.b)};}
Colour mix(Colour a,Colour b,float v){return a*(1-v)+b*v;}
struct Vertex {
    int16_t x,y,z;
    RGB colour;
    int8_t nx,ny,nz;
    Byte material,u,v,w;
};
static_assert(sizeof(Vertex)==16);
struct P {
    float x,y,h;
    P(Vertex a,float ox,float oz):x((144+ox+a.x/512.f)*scale),y((208+oz+a.z/512.f)*scale),h(a.y/512.f){}
};
// The Studio batcher spatially sorts the mesh. Recover roofs from the
// packed horizontal tar faces independently of the grouping and colours.
enum class Family : uint8_t { other, road, fence, crossing, crown, verge, poles, boundary, line, van, field };
enum class Access : uint8_t { none, interior, foyer, sealed };
struct Roof {
    string id;
    Access access;
    float x,z,w,d,c,s;
    int corners=0,group=0;
    float error=0;
    bool matches(float wx,float wz) const {
        const float dx=wx-x,dz=wz-z;
        return abs(c*dx+s*dz)<=w/2+.01f && abs(-s*dx+c*dz)<=d/2+.01f;
    }
    void vertex(float wx,float wz){
        const float dx=wx-x,dz=wz-z;
        const float u=c*dx+s*dz, v=-s*dx+c*dz;
        // Slabs overhang the outside grid by ten centimetres on each side.
        const float e=hypot(abs(u)-.1f-w/2,abs(v)-.1f-d/2);
        if(e<.012f){
            corners|=1<<((u>0?1:0)+(v>0?2:0));
            error=max(error,e);
        }
    }
};
vector<Roof> roofs;
void readIndex(){
    int plots;
    if(!(cin>>plots) || plots<=0 || plots>4096)throw runtime_error("Missing mesh index");
    for(int i=0;i<plots;i++){
        Roof r; string access; float theta;
        if(!(cin>>r.group>>r.id>>r.x>>r.z>>r.w>>r.d>>theta>>access) || r.w<2 || r.d<2)
            throw runtime_error("Invalid survey");
        r.c=cos(theta);r.s=sin(theta);
        r.access=access=="interior"?Access::interior:access=="foyer"?Access::foyer:Access::sealed;
        roofs.push_back(r);
    }
}
struct Pixel {float h=-100;RGB c{};Byte m=0;Family group{};Access access{};};
// Independently rasterise the roof faces into an ID buffer. A covered
// centre alone would not prove that the displayed footprint was right.
vector<uint16_t> roofPixels(W*H);
void audit(){
    int n=0,samples=0;
    float error=0;
    for(auto &r:roofs){
        n++;
        if(r.corners!=15)throw runtime_error("No continuous eaves at the declared corners of "+r.id);
        error=max(error,r.error);
        for(int i=-8;i<=8;i++)for(int j=-8;j<=8;j++){
            float u=r.w*i/16.f,v=r.d*j/16.f;
            int x=int((r.x+r.c*u-r.s*v+144)*scale),y=int((r.z+r.s*u+r.c*v+208)*scale);
            if(x<0 || x>=W || y<0 || y>=H || !roofPixels[y*W+x] || roofs[roofPixels[y*W+x]-1].group!=r.group)
                throw runtime_error("Missing roof surface inside "+r.id);
            samples++;
        }
    }
    cout<<"{\"roofs\":"<<n<<",\"samples\":"<<samples<<",\"cornerErrorMm\":"<<ceil(error*10000)/10<<"}\n";
}
vector<Pixel> world(W*H);
vector<RGB> photo(W*H),plan(W*H);
vector<array<Byte,4>> mask(2048*2048);
void triangle(Vertex v,Vertex b,Vertex c,float ox,float oz){
    P a(v,ox,oz),p(b,ox,oz),q(c,ox,oz);
    const float ux=p.x-a.x,uy=p.y-a.y,vx=q.x-a.x,vy=q.y-a.y,det=ux*vy-vx*uy;
    if(fabs(det)<.001f)return;
    const int l=max(0,int(floor(min({a.x,p.x,q.x})))),r=min(W-1,int(max({a.x,p.x,q.x})));
    const int t=max(0,int(floor(min({a.y,p.y,q.y})))),d=min(H-1,int(max({a.y,p.y,q.y})));
    const float light=clamp(.72f+(.34f*v.ny+.29f*v.nz-.23f*v.nx)/127,.52f,1.22f);
    RGB rgb=pack(unpack(v.colour)*light);
    uint16_t mark=0;
    if(v.material==13 && v.ny>125 && v.y==b.y && v.y==c.y) {
        const float midX=ox+(v.x+b.x+c.x)/1536.f, midZ=oz+(v.z+b.z+c.z)/1536.f;
        for(auto &roof:roofs)if(roof.matches(midX,midZ)){
            for(auto u:{v,b,c})roof.vertex(ox+u.x/512.f,oz+u.z/512.f);
            mark=uint16_t(&roof-roofs.data()+1);
            break;
        }
    }
    auto family=v.material==4?Family::crown:v.material==3?Family::road:Family::other;
    for(int y=t;y<=d;y++)for(int x=l;x<=r;x++){
        float dx=x+.5f-a.x,dy=y+.5f-a.y;
        float u=(dx*vy-dy*vx)/det,w=(ux*dy-uy*dx)/det;
        if(u<-.00001f||w<-.00001f||u+w>1.00001f)continue;
        auto &s=world[x+y*W];
        float z=a.h+u*(p.h-a.h)+w*(q.h-a.h);
        if(mark)roofPixels[x+y*W]=mark;
        if(z>=s.h)s={z,rgb,v.material,family,Access::none};
    }
}
void readMesh(const string &path){
    gzFile f=gzopen(path.c_str(),"rb");
    if(!f)throw runtime_error("Missing district mesh");
    auto load=[&](void *p,size_t size){if(gzread(f,p,unsigned(size))!=int(size))throw runtime_error("Short stream");};
    float header[2];load(header,sizeof header);
    if(!(header[0]>0&&header[0]<=4096&&header[1]>3&&header[1]<16777216))throw runtime_error("Invalid header");
    vector<float> batches(int(header[0])*6);
    load(batches.data(),batches.size()*4);
    size_t range=0;
    int head=3;
    for(size_t j=0;j<batches.size()/6;j++){
        const float *b=batches.data()+j*6;
        if(b[0]!=head || !(b[1]>0) || int(b[1])%3)throw runtime_error("Incomplete draw list");
        head+=int(b[1]);
    }
    if(head!=int(header[1]))throw runtime_error("Unaccounted scenery");
    vector<Vertex> block(3*8192);
    for(int i=0;i<int(header[1]);){
        int n=min(int(header[1])-i,int(block.size()));
        if(n%3)throw runtime_error("Incomplete faces");
        load(block.data(),n*sizeof(Vertex));
        for(int j=i?0:3;j<n;j+=3){
            while(range+1<batches.size()/6 && batches[6*(range+1)]<=i+j)range++;
            if(batches[6*range+5]==2)continue;
            triangle(block[j],block[j+1],block[j+2],batches[6*range+2],batches[6*range+3]);
        }
        i+=n;
    }
    load(mask.data(),mask.size()*4);
    if(gzgetc(f)!=-1 || !gzeof(f) || gzclose(f)!=Z_OK)throw runtime_error("Bad mesh");
}
float noise(unsigned x,unsigned y){
    unsigned n=0xe8723b17u*x^(y*0x1217cdadu);
    n=(n^(n>>15))*0x7feb352du;
    return (n>>8)/16777216.f;
}
float height(int x,int y){return world[clamp(y,0,H-1)*W+clamp(x,0,W-1)].h;}
// Both treatments consume the same visible fragment at the same
// sample centre. The ground lookup uses the gameplay UV transform
// and bilinear filtering of the actual 2048² RGBA survey texture.
array<float,4> pavement(int x,int y){
    float tx=(.5f*(x*2+1)/scale-144)*2+1023.5f;
    float ty=(.5f*(y*2+1)/scale-208)*2+1023.5f;
    int u=int(tx),v=int(ty);
    float dx=tx-u,dy=ty-v;
    int i=v*2048+u;
    array<float,4> value;
    for(int k=0;k<4;k++){
        float a=mask[i][k]*(1-dx)+mask[i+1][k]*dx;
        float b=mask[i+2048][k]*(1-dx)+mask[i+2049][k]*dx;
        float t=(a+(b-a)*dy)/255;
        if(k){
            t=clamp((t-.085f)/.845f,0.f,1.f);
            t=t*t*(3-2*t);
        }
        value[k]=t;
    }
    return value;
}
float tone(RGB c){return (.3f*c.r+.58f*c.g+.12f*c.b)/255;}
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
    readIndex();
    readMesh(argv[1]);
    audit();
    for(int j=0;j<W*H;++j)if(roofPixels[j])world[j].access=roofs[roofPixels[j]-1].access;
    print();
    for(bool paper:{false,true}){
        const std::string name=std::string(argv[3])+(paper?"-plan":"-air");
        const auto &plate=paper?plan:photo;
        save(plate,dir/(name+".webp"),0,0,4);
        for(int i=0;i<4;i++)for(int j=0;j<4;j++)
            save(plate,dir/(name+"-"+std::to_string(i)+std::to_string(j)+".webp"),i*W/4,j*H/4,1);
    }
}
